#include "App.h"

#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <errno.h>
#include <time.h>

namespace {
uint32_t traceUntil = 0;

// USB only. Never print request URLs, tokens, chat IDs or message contents.
void sampleHeap(const char* stage, int status = 0) {
  if (!traceUntil) return;
  if (int32_t(millis() - traceUntil) >= 0) { traceUntil = 0; return; }
  uint32_t freeBytes, largest;
  uint8_t frag;
  ESP.getHeapStats(&freeBytes, &largest, &frag);
  Serial.printf_P(PSTR("RAM %lu %s %d %u %u %u\n"), millis(), stage, status,
                  freeBytes, largest, unsigned(frag));
}

constexpr char kHost[] = "api.telegram.org";
constexpr uint32_t kPollMs = 1800;
constexpr uint32_t kInitialRetryMs = 3000;
constexpr uint32_t kMaxRetryMs = 60000;
constexpr size_t kCapacity = 10;

struct StatusResult {
  uint32_t id = 0;
  bool ready = false;
  bool online = false;
};

StatusResult results[kCapacity];
BearSSL::Session tlsSession;
bool synchronized = false;
int64_t offset = -1;
uint32_t menuEpoch = 0;
uint32_t nextPoll = 0;
uint32_t retryMs = kInitialRetryMs;

// Keep both translations in flash. ArduinoJson copies only the selected text.
#define TG_TEXT(english, vietnamese) (cfg.vi ? F(vietnamese) : F(english))

String decimal(int64_t value) {
  char text[24];
  char* tail = text + sizeof(text) - 1;
  *tail = '\0';
  const bool negative = value < 0;
  uint64_t magnitude = negative ? uint64_t(-(value + 1)) + 1 : uint64_t(value);
  do {
    *--tail = '0' + magnitude % 10;
    magnitude /= 10;
  } while (magnitude);
  if (negative) *--tail = '-';
  return tail;
}

bool sameUser(JsonVariantConst id) {
  return id.is<int64_t>() && id.as<int64_t>() > 0 && decimal(id.as<int64_t>()) == cfg.userId;
}

const Device* findDevice(uint32_t id) {
  for (uint8_t i = 0; i < cfg.count; ++i) {
    if (cfg.devices[i].id == id) return &cfg.devices[i];
  }
  return nullptr;
}

bool request(const char* method, const String* body, JsonDocument& reply, JsonDocument& filter,
             bool *oversized=nullptr) {
  BearSSL::WiFiClientSecure client;
  client.setCertStore(&certStore);
  client.setSSLVersion(BR_TLS12, BR_TLS12);
  client.setSession(&tlsSession);
  client.setTimeout(2200);
  HTTPClient http;
  http.useHTTP10();
  http.setTimeout(2200);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  {
    // HTTPClient owns a copy of the URI after begin(). Free ours before TLS.
    String path;
    if (!path.reserve(5 + cfg.token.length() + strlen(method)) ||
        !path.concat("/bot") || !path.concat(cfg.token) || !path.concat('/') ||
        !path.concat(method) || !http.begin(client, kHost, 443, path, true)) return false;
  }
  sampleHeap("beforeTLS");
  int status;
  if (body) {
    http.addHeader(F("Content-Type"), F("application/json"));
    status = http.POST(*body);
  } else {
    status = http.GET();
  }

  sampleHeap(body ? method : "poll", status);
  bool ok = false;
  if (status == HTTP_CODE_OK) {
    WiFiClient* stream = http.getStreamPtr();
    if (stream) {
      const auto error = deserializeJson(reply, *stream, DeserializationOption::Filter(filter));
      if (oversized) *oversized=error==DeserializationError::NoMemory;
      ok = !error && reply["ok"].as<bool>();
    }
  } else if (body && (status == HTTP_CODE_BAD_REQUEST || status == HTTP_CODE_FORBIDDEN)) {
    // Expired callbacks, unchanged edits and blocked chats do not need retries.
    // Treat them as completed delivery attempts so they cannot stall polling.
    ok = true;
  }
  http.end();
  return ok;
}

bool serializePayload(const JsonDocument& payload, String& body) {
  if (payload.overflowed()) return false;
  const size_t size = measureJson(payload);
  return body.reserve(size + 1) && serializeJson(payload, body) == size;
}

bool postBody(const char* method, const String& body) {
  StaticJsonDocument<80> reply;
  StaticJsonDocument<80> filter;
  filter["ok"] = true;
  return request(method, &body, reply, filter);
}

bool post(const char* method, const JsonDocument& payload) {
  String body;
  return serializePayload(payload, body) && postBody(method, body);
}

bool sendText(const String& message) {
  StaticJsonDocument<320> payload;
  payload["chat_id"] = cfg.userId;
  payload["text"] = message;
  return post("sendMessage", payload);
}

bool answer(const char* callbackId, const __FlashStringHelper* message = nullptr) {
  StaticJsonDocument<192> payload;
  payload["callback_query_id"] = callbackId;
  if (message) payload["text"] = message;
  return post("answerCallbackQuery", payload);
}

String callbackData(char action, uint32_t id = 0) {
  char data[26];
  snprintf(data, sizeof(data), "%08lx:%c:%lu",
           static_cast<unsigned long>(menuEpoch), action, static_cast<unsigned long>(id));
  return data;
}

void button(JsonArray row, const String& label, char action, uint32_t id = 0) {
  JsonObject value = row.createNestedObject();
  value["text"] = label;
  value["callback_data"] = callbackData(action, id);
}

enum class MenuView { Devices, Actions, Language };

String deviceLabel(const Device& device) {
  const char* icon = device.icon == 1 ? "🗄 " : device.icon == 2 ? "💻 " : "🖥 ";
  return String(icon) + device.name;
}

bool buildMenu(MenuView view, const Device* device, int32_t messageId, String& body) {
  // A list has only one button per machine with up to 48 bytes for its name.
  const bool list = view == MenuView::Devices || (view == MenuView::Actions && !device);
  DynamicJsonDocument payload(768 + (list ? 144 * cfg.count : 0));
  payload["chat_id"] = cfg.userId;
  if (messageId > 0) payload["message_id"] = messageId;
  JsonArray keys = payload.createNestedObject("reply_markup").createNestedArray("inline_keyboard");
  if (view == MenuView::Language) {
    payload["text"] = TG_TEXT("🌐 Choose your language.", "🌐 Chọn ngôn ngữ.");
    JsonArray row = keys.createNestedArray();
    button(row, "🇬🇧 English", 'e');
    button(row, "🇻🇳 Tiếng Việt", 'v');
    button(keys.createNestedArray(), TG_TEXT("⬅ Back to devices", "⬅ Về danh sách máy"), 'r');
  } else if (view == MenuView::Actions && device) {
    payload["text"] = deviceLabel(*device) + "\n" + device->ip;
    JsonArray row = keys.createNestedArray();
    button(row, TG_TEXT("🟢 Wake up", "🟢 Bật máy"), 'w', device->id);
    button(row, TG_TEXT("🔍 Check", "🔍 Kiểm tra"), 'c', device->id);
    button(keys.createNestedArray(), TG_TEXT("⬅ Back to devices", "⬅ Về danh sách máy"), 'r');
  } else {
    payload["text"] = cfg.count
        ? TG_TEXT("🖥 WakeLAN · Choose a device", "🖥 WakeLAN · Chọn máy tính")
        : TG_TEXT("🖥 No devices yet. Add one in the WakeLAN web interface.",
             "🖥 Chưa có máy tính. Hãy thêm máy trong giao diện web WakeLAN.");
    for (uint8_t i = 0; i < cfg.count; ++i) {
      const Device& item = cfg.devices[i];
      button(keys.createNestedArray(), deviceLabel(item), 's', item.id);
    }
    JsonArray row = keys.createNestedArray();
    button(row, TG_TEXT("🔄 Refresh", "🔄 Làm mới"), 'r');
    button(row, TG_TEXT("🌐 Language", "🌐 Ngôn ngữ"), 'l');
  }
  return serializePayload(payload, body);
}

bool sendMenu(MenuView view = MenuView::Devices, int32_t messageId = 0,
              const Device* device = nullptr) {
  String body;
  // The menu JSON pool is freed before BearSSL allocates its working buffers.
  return buildMenu(view, device, messageId, body) &&
      postBody(messageId > 0 ? "editMessageText" : "sendMessage", body);
}

bool sendResult(StatusResult& result) {
  const Device* device = findDevice(result.id);
  if (!device) {
    result = {};
    return true;
  }
  const String message = device->name + ": " +
      (result.online
        ? TG_TEXT("✅ Device responded to ping.", "✅ Máy đã phản hồi ping.")
        : TG_TEXT("⚪ No ping reply. Power state unknown.", "⚪ Chưa có phản hồi ping. Chưa xác nhận trạng thái."));
  if (!sendText(message)) return false;
  result = {};
  return true;
}

StatusResult* reserveResult(uint32_t id) {
  StatusResult* empty = nullptr;
  for (auto& result : results) {
    if (result.id == id) return nullptr;
    if (!empty && result.id == 0) empty = &result;
  }
  if (empty) empty->id = id;
  return empty;
}

bool handleCallback(const char* callbackId, const char* data, int32_t messageId) {
  // Only accept exact button values from the current connected session.
  const bool shaped = strlen(data) >= 12 && data[8] == ':' && data[10] == ':';
  const char action = shaped ? data[9] : '\0';
  errno = 0;
  const unsigned long idValue = shaped ? strtoul(data + 11, nullptr, 10) : 0;
  if (!shaped || errno == ERANGE || callbackData(action, idValue) != data) {
    return answer(callbackId, TG_TEXT("Menu expired. Send /devices.", "Menu đã hết hạn. Gửi /devices."));
  }
  const uint32_t id = static_cast<uint32_t>(idValue);
  if (action == 'r' || action == 'l') {
    const MenuView view = action == 'l' ? MenuView::Language : MenuView::Devices;
    return answer(callbackId) && sendMenu(view, messageId);
  }
  if (action == 'e' || action == 'v') {
    const bool previous = cfg.vi;
    cfg.vi = action == 'v';
    if (cfg.vi != previous && !saveConfig()) {
      cfg.vi = previous;
      return answer(callbackId, TG_TEXT("Could not save language.", "Không lưu được ngôn ngữ."));
    }
    return answer(callbackId) && sendMenu(MenuView::Devices, messageId);
  }
  if (action != 's' && action != 'w' && action != 'c') return answer(callbackId);
  const Device* device = findDevice(id);
  if (!device) {
    return answer(callbackId, TG_TEXT("Device removed. Send /devices.", "Máy đã bị xóa. Gửi /devices."));
  }
  if (action == 's') {
    return answer(callbackId) && sendMenu(MenuView::Actions, messageId, device);
  }
  const bool wake = action == 'w';
  StatusResult* result = reserveResult(id);
  if (!result || !startJob(id, wake, true)) {
    if (result) *result = {};
    return answer(callbackId, TG_TEXT("Busy or unavailable.", "Đang bận hoặc không thể thực hiện."));
  }
  return answer(callbackId, wake
      ? TG_TEXT("⏳ Wake packet sent. Waiting for response…", "⏳ Đã gửi gói đánh thức. Đang chờ phản hồi…")
      : TG_TEXT("⏳ Checking status…", "⏳ Đang kiểm tra trạng thái…"));
}

struct PendingUpdate {
  enum Kind { None, Menu, Language, Callback } kind = None;
  int32_t messageId = 0;
  char callbackId[80];
  char data[65];
};

void decodeUpdate(JsonObjectConst update, PendingUpdate& pending) {
  if (update.containsKey("callback_query")) {
    const JsonObjectConst callback = update["callback_query"].as<JsonObjectConst>();
    const JsonObjectConst chat = callback["message"]["chat"].as<JsonObjectConst>();
    if (!sameUser(callback["from"]["id"]) || !sameUser(chat["id"]) ||
        strcmp(chat["type"] | "", "private") != 0) return;
    const char* id = callback["id"] | "";
    const char* data = callback["data"] | "";
    const size_t idLength = strlen(id), dataLength = strlen(data);
    if (!idLength || idLength >= sizeof pending.callbackId || dataLength >= sizeof pending.data) return;
    memcpy(pending.callbackId, id, idLength + 1);
    memcpy(pending.data, data, dataLength + 1);
    pending.messageId = callback["message"]["message_id"] | int32_t(0);
    pending.kind = PendingUpdate::Callback;
    return;
  }
  const JsonObjectConst msg = update["message"].as<JsonObjectConst>();
  if (msg.isNull() || !sameUser(msg["from"]["id"]) || !sameUser(msg["chat"]["id"]) ||
      strcmp(msg["chat"]["type"] | "", "private") != 0) return;
  const char* command = msg["text"] | "";
  if (strcmp(command, "/language") == 0) pending.kind = PendingUpdate::Language;
  else if (strcmp(command, "/devices") == 0 || strcmp(command, "/start") == 0 ||
           strcmp(command, "/help") == 0) pending.kind = PendingUpdate::Menu;
}

bool readUpdate(PendingUpdate& pending) {
  DynamicJsonDocument filter(JSON_OBJECT_SIZE(22));
  filter["ok"] = true;
  JsonObject fields = filter.createNestedArray("result").createNestedObject();
  fields["update_id"] = true;
  if (synchronized) {
    JsonObject callback = fields.createNestedObject("callback_query");
    callback["id"] = true;
    callback["data"] = true;
    callback["from"]["id"] = true;
    callback["message"]["message_id"] = true;
    callback["message"]["chat"]["id"] = true;
    callback["message"]["chat"]["type"] = true;
    JsonObject message = fields.createNestedObject("message");
    message["text"] = true;
    message["from"]["id"] = true;
    message["chat"]["id"] = true;
    message["chat"]["type"] = true;
  }
  if (filter.overflowed()) return false;
  // One filtered update. Oversized chat text still uses the ID-only retry.
  DynamicJsonDocument reply(synchronized ? 1024 : 256);
  const String path = String(F("getUpdates?limit=1&timeout=0&allowed_updates=%5B%22message%22%2C%22callback_query%22%5D&offset=")) +
      decimal(offset);
  bool oversized=false;
  if (!request(path.c_str(), nullptr, reply, filter, &oversized)) {
    if (!oversized) return false;
    filter.clear();
    filter["ok"]=true;
    filter["result"][0]["update_id"]=true;
    if (!request(path.c_str(), nullptr, reply, filter)) return false;
  }
  if (!reply["result"].is<JsonArray>()) return false;
  const JsonArrayConst batch = reply["result"].as<JsonArrayConst>();
  if (batch.size() == 0) {
    if (!synchronized) {
      menuEpoch = ESP.random();
      synchronized = true;
    }
    // This request acknowledged all preceding IDs. Telegram can select a new
    // random ID after extended inactivity, so start from zero on an empty poll.
    offset = 0;
    return true;
  }
  const JsonObjectConst update = batch[0].as<JsonObjectConst>();
  const int64_t id = update["update_id"] | int64_t(0);
  if (id <= 0) return false;
  if (id < offset) return true;
  offset = id + 1;
  if (!oversized && synchronized) decodeUpdate(update, pending);
  return true;
}

bool poll() {
  PendingUpdate pending;
  // Release the getUpdates reply and filter before a command opens HTTPS again.
  if (!readUpdate(pending)) return false;
  switch (pending.kind) {
    case PendingUpdate::Menu: return sendMenu();
    case PendingUpdate::Language: return sendMenu(MenuView::Language);
    case PendingUpdate::Callback:
      return handleCallback(pending.callbackId, pending.data, pending.messageId);
    case PendingUpdate::None: return true;
  }
  return false;
}

void disconnected() {
  // A negative offset skips to the tail without downloading a long backlog.
  // The following positive offset acknowledges that last pending update.
  synchronized = false;
  offset = -1;
}
}

void telegramTrace(bool enable) {
  traceUntil = enable ? millis() + 300000UL : 0;
  sampleHeap("start");
}

void telegramReset() {
  disconnected();
  nextPoll = millis();
  retryMs = kInitialRetryMs;
  for (auto& result : results) result = {};
}

void telegramResult(uint32_t id, bool online) {
  for (auto& result : results) {
    if (result.id == id && id != 0) {
      result.online = online;
      result.ready = true;
      return;
    }
  }
}

void telegramLoop() {
  if (cfg.token.isEmpty() || cfg.userId.isEmpty() || !certReady ||
      WiFi.status() != WL_CONNECTED || time(nullptr) < 1700000000) {
    disconnected();
    return;
  }
  if (static_cast<int32_t>(millis() - nextPoll) < 0) return;
  bool ok = true;
  sampleHeap("idle");
  bool sentResult = false;
  if (synchronized) {
    for (auto& result : results) {
      if (!result.ready) continue;
      ok = sendResult(result);
      sentResult = true;
      break;
    }
  }
  if (!sentResult) ok = poll();
  sampleHeap("done", ok);
  if (!ok) {
    disconnected();
    nextPoll = millis() + retryMs;
    retryMs = retryMs < kMaxRetryMs / 2 ? retryMs * 2 : kMaxRetryMs;
    return;
  }
  retryMs = kInitialRetryMs;
  nextPoll = millis() + kPollMs;
}

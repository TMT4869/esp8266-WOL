#include "Internal.h"
#include <ESP8266WebServer.h>
#include "WebAssets.h"

ESP8266WebServer server(80);
String session;
static uint32_t expiry, blockedUntil;
static unsigned failures;

static void reply(int code,const char *reason) {
  server.send(code,"application/json",String("{\"result\":\"")+reason+"\"}");
}
static void json(JsonDocument &doc) {
  if (doc.overflowed()) return reply(503,"memory");
  String out;
  if (!out.reserve(measureJson(doc)+1)) return reply(503,"memory");
  serializeJson(doc,out);
  server.send(200,"application/json",out);
}
static bool authorized(const String &header) {
  return session.length()==32 && !due(expiry) && header=="Bearer "+session;
}

static void state() {
  // Borrow stable config strings until json() finishes. Only the local IP
  // is a temporary String and needs a copy in the document.
  DynamicJsonDocument doc(JSON_OBJECT_SIZE(12) + 16 + JSON_ARRAY_SIZE(cfg.count)
                          + cfg.count * JSON_OBJECT_SIZE(6));
  doc["hostname"]=cfg.hostname.c_str();
  doc["ip"]=WiFi.localIP().toString();
  doc["ssid"]=cfg.ssid.c_str();
  doc["wifi"]=wifiResult;
  doc["connected"]=WiFi.status()==WL_CONNECTED;
  doc["setup"]=apOpen;
  doc["mdns"]=mdnsReady;
  doc["telegramConfigured"]=cfg.token.length()!=0;
  doc["userId"]=cfg.userId.c_str();
  doc["language"]=cfg.vi?"vi":"en";
  doc["certReady"]=certReady;
  auto list=doc.createNestedArray("devices");
  for (int i=0;i<cfg.count;i++) {
    Device &d=cfg.devices[i];
    auto o=list.createNestedObject();
    o["name"]=d.name.c_str(); o["id"]=d.id; o["mac"]=d.mac.c_str(); o["ip"]=d.ip.c_str();
    o["icon"]=d.icon;
    o["status"]=jobState(d.id);
  }
  json(doc);
}

static bool validBot(const String &token,const String &uid) {
  if (!token.length() && !uid.length()) return true;
  if (!uid.length() || uid.length()>16 || uid[0]=='0' || token.length()>100) return false;
  for (char c:uid) if (!isDigit(c)) return false;
  int colon=token.indexOf(':');
  if (colon<1 || colon>16 || token.length()<size_t(colon+21)) return false;
  for (int i=0;i<colon;i++) if (!isDigit(token[i])) return false;
  for (unsigned i=colon+1;i<token.length();i++)
    if (!isalnum((unsigned char)token[i]) && token[i]!='_' && token[i]!='-') return false;
  return true;
}

static void device(JsonObject body, bool remove) {
  uint32_t id=body["id"]|0U;
  Device *d=findDevice(id);
  if (!d && (remove || body.containsKey("id"))) return reply(404,"device");
  if (id && hasJob(id)) return reply(409,"busy");
  if (!d && cfg.count>=10) return reply(409,"limit");
  if (remove) {
    Device old=*d;
    auto last=&cfg.devices[--cfg.count];
    *d=*last;
    *last=Device();
    if (!saveConfig()) {
      *last=*d; *d=old; ++cfg.count;
      return reply(500,"storage");
    }
    clearJob(id);
    return reply(200,"deleted");
  }
  String name=body["name"]|"", ip=body["ip"]|"", mac=body["mac"]|"";
  uint8_t icon=d?d->icon:0;
  if (body.containsKey("icon")) {
    if (!body["icon"].is<uint8_t>() || body["icon"].as<uint8_t>()>2)
      return reply(400,"device_fields");
    icon=body["icon"].as<uint8_t>();
  }
  name.trim();
  mac.toUpperCase();
  IPAddress addr;
  uint8_t packet[102];
  if (!name.length() || name.length()>48 || !magicPacket(mac.c_str(),packet) ||
      !addr.fromString(ip) || addr.toString()!=ip || !addr[0] || addr[0]>=224 ||
      addr[0]==127) return reply(400,"device_fields");
  for (char c:name) if ((unsigned char)c<32) return reply(400,"name");
  for (auto &other:cfg.devices) if (&other!=d && other.id && (other.mac==mac || other.ip==ip))
    return reply(409,"duplicate");
  bool create=!d;
  if (create) {
    do {id=ESP.random();} while (!id || findDevice(id));
    d=&cfg.devices[cfg.count++];
  }
  Device old=*d;
  *d={id,name,ip,mac,icon};
  if (!saveConfig()) {
    *d=old;
    if (create) --cfg.count;
    return reply(500,"storage");
  }
  clearJob(id);
  StaticJsonDocument<80> result;
  result["id"]=id;
  json(result);
}

static void api(const String &method, const String &path, const String &auth, const String &data) {
  server.sendHeader("Cache-Control","no-store");
  const bool login=path=="/api/login";
  if (!login && !authorized(auth)) return reply(401,"auth");
  if (path=="/api/state" && method=="GET") return state();
  if (method!="POST") return reply(404,"route");
  DynamicJsonDocument input(1536);
  if (deserializeJson(input,data) || !input.is<JsonObject>()) return reply(400,"json");
  JsonObject body=input.as<JsonObject>();
  if (login) {
    if (failures>=5 && !due(blockedUntil)) return reply(429,"retry_later");
    if (cfg.password!=(body["password"]|"")) {
      if (++failures>=5) blockedUntil=millis()+30000;
      return reply(401,"auth");
    }
    failures=0;
    session=randomText(32);
    expiry=millis()+1800000;
    StaticJsonDocument<128> out;
    out["session"]=session;
    json(out);
    return;
  }
  if (path=="/api/logout") { session=""; return reply(200,"ok"); }
  if (trial) return reply(409,"wifi_trial");
  if (path=="/api/device" || path=="/api/delete") return device(body,path=="/api/delete");
  if (path=="/api/wake" || path=="/api/check") {
    uint32_t id=body["id"]|0U;
    if (!findDevice(id)) return reply(404,"device");
    if (!startJob(id,path=="/api/wake",false)) return reply(409,"busy_or_unavailable");
    return reply(202,path=="/api/wake"?"sent":"checking");
  }
  if (path=="/api/wifi") {
    String ssid=body["ssid"]|"", key=body["password"]|"";
    if (!ssid.length() || ssid.length()>32 || !body["password"].is<const char*>() ||
        (key.length() && key.length()<8) || key.length()>63) return reply(400,"wifi_fields");
    reply(202,"checking");
    changeNetwork(ssid,key);
    return;
  }
  if (path=="/api/hostname") {
    String name=body["hostname"]|"";
    name.toLowerCase();
    if (!hostnameValid(name.c_str())) return reply(400,"hostname");
    String old=cfg.hostname;
    cfg.hostname=name;
    if (!saveConfig()) { cfg.hostname=old; return reply(500,"storage"); }
    return reply(200,"saved");
  }
  if (path=="/api/telegram") {
    String token=body["token"]|"", uid=body["userId"]|"", lang=body["language"]|"en";
    if (!body["token"].is<const char*>() || !body["userId"].is<const char*>() ||
        !validBot(token,uid) || (lang!="vi" && lang!="en")) return reply(400,"telegram_fields");
    String old=cfg.token, user=cfg.userId;
    bool vi=cfg.vi;
    cfg.token=token; cfg.userId=uid; cfg.vi=lang=="vi";
    if (!saveConfig()) {
      cfg.token=old; cfg.userId=user; cfg.vi=vi;
      return reply(500,"storage");
    }
    telegramReset();
    return reply(200,"saved");
  }
  if (path=="/api/password") {
    String pass=body["password"]|"";
    if (pass.length()<12 || pass.length()>63) return reply(400,"password_length");
    for (char c:pass) if (c<32 || c>126) return reply(400,"password_ascii");
    String old=cfg.password;
    cfg.password=pass;
    if (!saveConfig()) {cfg.password=old;return reply(500,"storage");}
    reply(200,"restarting");
    scheduleReboot();
    return;
  }
  reply(404,"route");
}

// ESP8266WebServer normally buffers POST data before invoking route callbacks.
// Read API headers and JSON with one total deadline and bounded allocations.
static void readApi(const String &method,const String &url,WiFiClient &client) {
  server.keepAlive(false);
  server.setContentLength(CONTENT_LENGTH_NOT_SET);
  if (method!="POST" && method!="GET") return reply(405,"method");
  uint32_t deadline=millis()+2000;
  String line,auth,body;
  unsigned len=0,total=0;
  bool lengthSeen=false,jsonType=false;
  while (!due(deadline) && (client.connected() || client.available())) {
    int ch=client.read();
    if (ch<0) {delay(1);continue;}
    if (++total>4096 || line.length()>1024) return reply(431,"headers");
    if (ch!='\n') {line+=char(ch); continue;}
    line.trim();
    if (line.isEmpty()) {
      if (method=="POST" && !jsonType) return reply(415,"json_required");
      if (!body.reserve(len+1)) return reply(503,"memory");
      while (body.length()<len) {
        if (due(deadline)) return reply(408,"timeout");
        int c=client.read();
        if (c<0) {delay(1);continue;}
        if (!c) return reply(400,"json");
        body+=char(c);
      }
      return api(method,url,auth,body);
    }
    int sep=line.indexOf(':');
    if (sep<=0) return reply(400,"header");
    String key=line.substring(0,sep),value=line.substring(sep+1);
    key.toLowerCase(); value.trim();
    if (key=="authorization") auth=value;
    if (key=="transfer-encoding") return reply(400,"encoding");
    if (key=="content-type") {
      value.toLowerCase();
      jsonType=value=="application/json" || value.startsWith("application/json;");
    }
    if (key=="content-length") {
      if (lengthSeen || !value.length()) return reply(400,"length");
      lengthSeen=true;
      for (char c:value) {
        if (!isDigit(c)) return reply(400,"length");
        len=len*10+c-'0';
        if (len>1024) return reply(413,"size");
      }
    }
    line="";
  }
  reply(408,"timeout");
}

struct WebEncoding {
  float gzip = -1;
  float identity = -1;
};

static WebEncoding webEncoding(const String &encodings) {
  WebEncoding result;
  float wildcard = -1;
  unsigned start = 0;
  while (start < encodings.length()) {
    int comma = encodings.indexOf(',', start);
    unsigned end = comma < 0 ? encodings.length() : unsigned(comma);
    String item = encodings.substring(start, end);
    item.toLowerCase();
    int semicolon = item.indexOf(';');
    String coding = semicolon < 0 ? item : item.substring(0, semicolon);
    coding.trim();
    float weight = 1;
    if (semicolon >= 0) {
      String quality = item.substring(semicolon + 1);
      quality.trim();
      weight = quality.startsWith("q=") ? quality.substring(2).toFloat() : 0;
      if (weight < 0 || weight > 1) weight = 0;
    }
    if (coding == "gzip") result.gzip = weight;
    if (coding == "identity") result.identity = weight;
    if (coding == "*") wildcard = weight;
    start = end + 1;
  }
  if (result.gzip < 0) result.gzip = wildcard < 0 ? 0 : wildcard;
  if (result.identity < 0) result.identity = wildcard == 0 ? 0 : 1;
  return result;
}

template<size_t PlainSize, size_t GzipSize>
static void sendWebAsset(PGM_P type, const uint8_t (&plain)[PlainSize],
                         const uint8_t (&compressed)[GzipSize]) {
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Vary", "Accept-Encoding");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("Content-Security-Policy",
    "default-src 'self'; img-src 'self' data:; object-src 'none'; "
    "base-uri 'none'; frame-ancestors 'none'; form-action 'self'");
  const auto encoding = webEncoding(server.header("Accept-Encoding"));
  if (encoding.gzip > 0 && encoding.gzip >= encoding.identity) {
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, type, reinterpret_cast<PGM_P>(compressed), GzipSize);
  } else if (encoding.identity > 0) {
    server.send_P(200, type, reinterpret_cast<PGM_P>(plain), PlainSize);
  } else {
    server.send(406, "text/plain", "No acceptable content encoding");
  }
}

void apiBegin() {
  server.collectHeaders("Accept-Encoding");
  server.addHook([](const String &method,const String &url,WiFiClient *client,auto) {
    if (!url.startsWith("/api/")) {
      // The core assigns _currentMethod after the hook. Restrict static routes
      // to GET so a preceding HEAD cannot suppress the next API response body.
      if (method=="GET") return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
      return ESP8266WebServer::CLIENT_MUST_STOP;
    }
    readApi(method,url,*client);
    return ESP8266WebServer::CLIENT_MUST_STOP;
  });
  auto index = [] {
    sendWebAsset(PSTR("text/html; charset=utf-8"), WebAssets::IndexHtml, WebAssets::IndexHtmlGzip);
  };
  server.on("/", index);
  server.on("/index.html", index);
  server.on("/styles.css", [] {
    sendWebAsset(PSTR("text/css; charset=utf-8"), WebAssets::StylesCss, WebAssets::StylesCssGzip);
  });
  server.on("/app.js", [] {
    sendWebAsset(PSTR("text/javascript; charset=utf-8"), WebAssets::AppJs, WebAssets::AppJsGzip);
  });
  server.begin();
}


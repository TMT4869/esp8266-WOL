#include "Internal.h"
#include <ESP8266mDNS.h>
#include <Ticker.h>

bool trial=false, apOpen=false, mdnsReady=false;
const char *wifiResult="idle";
static uint32_t apUntil, trialUntil, rebootAt;
static String candidate, candidateKey, advertised;
static IPAddress address;
static bool connected=false;
static WiFiEventHandler ipHandler;
static volatile bool freshAddress=false;

static constexpr uint32_t ledIntervalMs = 5000;
static constexpr uint32_t ledPulseMs = 150;
static Ticker ledInterval, ledPulse;
static bool ledOnline = false;

static void updateStatusLed(bool online) {
  if (online != ledOnline) {
    ledOnline = online;
    if (online) {
      // Telegram can block loop() while waiting for HTTPS. Use timers for both
      // edges so a short flash does not stay lit until the request finishes.
      digitalWrite(LED_BUILTIN, HIGH);
      ledInterval.attach_ms(ledIntervalMs, [] {
        digitalWrite(LED_BUILTIN, LOW);
        ledPulse.once_ms(ledPulseMs, [] { digitalWrite(LED_BUILTIN, HIGH); });
      });
    } else {
      ledInterval.detach();
      ledPulse.detach();
    }
  }
  if (!online) digitalWrite(LED_BUILTIN, (millis() / 500) % 2);
}

static void openAP() {
  WiFi.mode(WIFI_AP_STA);
  apOpen=WiFi.softAP("ESP-WOL-Setup",cfg.password.c_str());
  apUntil=millis()+600000;
}

void scheduleReboot() {
  session="";
  rebootAt=millis()+500;
}

static void connectTo(const String &ssid,const String &key) {
  WiFi.disconnect(false);
  WiFi.begin(ssid.c_str(),key.c_str());
}

void changeNetwork(const String &ssid,const String &key) {
  candidate=ssid;
  candidateKey=key;
  trial=true;
  wifiResult="checking";
  trialUntil=millis()+25000;
  freshAddress=false;
  connectTo(candidate,candidateKey);
}

void networkBegin() {
  ipHandler=WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP&){
    if (trial) freshAddress=true;
  });
  pinMode(0,INPUT_PULLUP);
  pinMode(LED_BUILTIN,OUTPUT);
  digitalWrite(LED_BUILTIN,HIGH);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(cfg.hostname);
  WiFi.setAutoReconnect(true);
  if (cfg.ssid.isEmpty()) openAP();
  else connectTo(cfg.ssid,cfg.wifiPass);
  configTime(0,0,"pool.ntp.org","time.google.com");
}

static void controls() {
  static String line;
  static uint32_t started, deadline;
  static bool armed=false, held=false, handled=false;
  if (armed && due(deadline)) armed=false;
  for (int i=0;i<64 && Serial.available();i++) {
    char c=Serial.read();
    if (c=='\n') {
      if (line=="RAM_ON" || line=="RAM_OFF") telegramTrace(line=="RAM_ON");
      if (line=="RESET_DEVICE_PASSWORD" && !held && digitalRead(0)) {
        armed=true;
        deadline=millis()+30000;
        Serial.println("Press FLASH within 30s");
      }
      line="";
    } else if (c!='\r' && line.length()<48) line+=c;
  }
  if (digitalRead(0)) {held=false; handled=false; return;}
  if (!held) {held=true; started=millis();}
  if (handled) return;
  if (armed && due(started+80)) {
    handled=true;
    armed=false;
    String old=cfg.password;
    cfg.password=randomText(16);
    if (saveConfig()) {
      Serial.printf("New device password: %s\nRelease FLASH to reboot.\n",cfg.password.c_str());
      scheduleReboot();
    } else cfg.password=old;
  } else if (!armed && due(started+5000)) {
    handled=true;
    openAP();
  }
}

void networkLoop() {
  if (rebootAt) {
    if (due(rebootAt) && digitalRead(0)) ESP.restart();
    return;
  }
  controls();
  bool online=WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0);
  if (trial) {
    if (freshAddress && online && WiFi.SSID()==candidate) {
      String old=cfg.ssid, key=cfg.wifiPass;
      cfg.ssid=candidate;
      cfg.wifiPass=candidateKey;
      if (saveConfig()) {
        wifiResult="saved";
        trial=false;
        apUntil=millis()+10000;
      } else {
        cfg.ssid=old;
        cfg.wifiPass=key;
        trialUntil=millis();
      }
    }
    if (trial && due(trialUntil)) {
      trial=false;
      wifiResult="failed";
      WiFi.disconnect(false);
      if (cfg.ssid.length()) connectTo(cfg.ssid,cfg.wifiPass);
      online=false;
    }
    if (!trial) { candidate=""; candidateKey=""; }
  }
  if (apOpen && cfg.ssid.length() && !trial && due(apUntil)) {
    WiFi.softAPdisconnect(true);
    apOpen=false;
  }
  updateStatusLed(online && !trial);
  if (!online || trial) {
    if (connected) {
      MDNS.close();
      mdnsReady=connected=false;
      telegramReset();
    }
    return;
  }
  if (!connected || advertised!=cfg.hostname || address!=WiFi.localIP()) {
    if (connected) MDNS.close();
    connected=true;
    advertised=cfg.hostname;
    address=WiFi.localIP();
    Serial.printf("LAN: http://%s/\n",address.toString().c_str());
    mdnsReady=MDNS.begin(advertised.c_str());
    if (mdnsReady) MDNS.addService("http","tcp",80);
  }
  if (mdnsReady) MDNS.update();
}


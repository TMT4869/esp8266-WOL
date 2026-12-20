#include "Internal.h"
#include <ESP8266WebServer.h>

extern ESP8266WebServer server;
static bool ready;
void setup() {
  Serial.begin(115200);
  Serial.println();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  ready=storageBegin();
  if (!ready) { Serial.println("Configuration unavailable"); return; }
  networkBegin();
  apiBegin();
}
void loop() {
  if (!ready) {delay(100);return;}
  networkLoop();
  server.handleClient();
  jobLoop();
  if (!trial && WiFi.status()==WL_CONNECTED && certReady && cfg.token.length()) telegramLoop();
  yield();
}


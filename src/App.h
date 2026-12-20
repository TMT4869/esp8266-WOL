#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <CertStoreBearSSL.h>
#include <ArduinoJson.h>

struct Device {
  uint32_t id = 0;
  String name, ip, mac;
  uint8_t icon = 0;
};
struct Config {
  String password, ssid, wifiPass, token, userId, hostname = "wakelan";
  bool vi = false;
  uint8_t count = 0;
  Device devices[10];
};
extern Config cfg;
extern BearSSL::CertStore certStore;
extern bool certReady;
bool saveConfig();
bool startJob(uint32_t id, bool wake, bool telegram);
void telegramLoop();
void telegramTrace(bool enable);
void telegramResult(uint32_t id, bool online);
void telegramReset();


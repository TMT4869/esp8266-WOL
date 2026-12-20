#pragma once
#include "App.h"
#include "Protocol.h"
#include <LittleFS.h>

inline bool due(uint32_t deadline) { return int32_t(millis()-deadline) >= 0; }
inline Device* findDevice(uint32_t id) {
  for (auto &d: cfg.devices) if (id && d.id == id) return &d;
  return nullptr;
}
bool storageBegin();
void networkBegin();
void networkLoop();
void apiBegin();
void jobLoop();
bool hasJob(uint32_t id);
const char* jobState(uint32_t id);
void clearJob(uint32_t id);
void changeNetwork(const String& ssid, const String& key);
void scheduleReboot();
extern bool trial, apOpen, mdnsReady;
extern const char *wifiResult;
extern String session;
String randomText(size_t length);


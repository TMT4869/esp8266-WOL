#include "Internal.h"
#include "roots.h"
#include <flash_hal.h>

Config cfg;
BearSSL::CertStore certStore;
bool certReady=false;

String randomText(size_t n) {
  const char chars[]="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_";
  String s;
  s.reserve(n);
  for(size_t i=0;i<n;i++) s+=chars[os_random()&63];
  return s;
}

bool saveConfig() {
  DynamicJsonDocument doc(4096);
  doc["version"]=1;
  doc["ssid"]=cfg.ssid;
  doc["wifiPass"]=cfg.wifiPass;
  doc["password"]=cfg.password;
  doc["hostname"]=cfg.hostname;
  doc["token"]=cfg.token;
  doc["userId"]=cfg.userId;
  doc["vi"]=cfg.vi;
  auto list=doc.createNestedArray("devices");
  for (int i=0;i<cfg.count;i++) {
    Device &d=cfg.devices[i];
    auto o=list.createNestedObject();
    o["id"]=d.id; o["name"]=d.name; o["ip"]=d.ip; o["mac"]=d.mac;
    if (d.icon) o["icon"]=d.icon;
  }
  if (doc.overflowed() || cfg.password.length()<12) return false;
  File file=LittleFS.open("/cfg.tmp","w");
  if (!file || serializeJson(doc,file)!=measureJson(doc)) return false;
  file.close();
  file=LittleFS.open("/cfg.tmp","r");
  if (!file || file.size()!=measureJson(doc) || deserializeJson(doc,file)) return false;
  file.close();
  return LittleFS.rename("/cfg.tmp","/cfg.json");
}

static bool loadConfig() {
  if (!LittleFS.exists("/cfg.json")) {
    cfg.password=randomText(16);
    if (!saveConfig()) return false;
    Serial.printf("Device password: %s\n",cfg.password.c_str());
    return true;
  }
  DynamicJsonDocument doc(4096);
  File f=LittleFS.open("/cfg.json","r");
  if (!f || deserializeJson(doc,f) || doc["version"]!=1 ||
      !doc["devices"].is<JsonArray>() || doc["devices"].size()>10) return false;
  cfg.password=doc["password"]|"";
  cfg.ssid=doc["ssid"]|"";
  cfg.wifiPass=doc["wifiPass"]|"";
  cfg.token=doc["token"]|"";
  cfg.userId=doc["userId"]|"";
  cfg.hostname=doc["hostname"]|"";
  cfg.vi=doc["vi"]|false;
  for (JsonObject o:doc["devices"].as<JsonArray>()) {
    Device &d=cfg.devices[cfg.count++];
    d.id=o["id"]|0U; d.name=o["name"]|""; d.ip=o["ip"]|""; d.mac=o["mac"]|"";
    uint8_t icon=o["icon"]|uint8_t(0);
    d.icon=icon<=2?icon:0;
    if (!d.id || !d.name.length()) return false;
  }
  return cfg.password.length()>=12 && cfg.password.length()<=63 && hostnameValid(cfg.hostname.c_str());
}

static bool installRoots() {
  File f=LittleFS.open(rootPath,"r");
  if (!f || f.size()!=sizeof roots) {
    f.close();
    Dir dir=LittleFS.openDir("/");
    while (dir.next()) {
      if (dir.fileName().endsWith(".ar")) LittleFS.remove("/"+dir.fileName());
    }
    f=LittleFS.open(rootPath,"w");
    if (!f) return false;
    uint8_t buf[512];
    for (size_t i=0;i<sizeof roots;i+=sizeof buf) {
      size_t n=std::min(sizeof buf,sizeof roots-i);
      memcpy_P(buf,roots+i,n);
      if (f.write(buf,n)!=n) return false;
      yield();
    }
  }
  f.close();
  return certStore.initCertStore(LittleFS,"/roots.idx",rootPath)>0;
}
static bool blankPartition() {
  uint32_t block[128];
  for (uint32_t i=0;i<FS_PHYS_SIZE;i+=sizeof block) {
    if (!ESP.flashRead(FS_PHYS_ADDR+i,block,sizeof block)) return false;
    for (auto word:block) if (word!=0xffffffffU) return false;
    yield();
  }
  return FS_PHYS_SIZE>0;
}
bool storageBegin() {
  LittleFS.setConfig(LittleFSConfig(false));
  if (!LittleFS.begin() && (!blankPartition() || !LittleFS.format() || !LittleFS.begin()))
    return false;
  if (!loadConfig()) return false;
  certReady=installRoots();
  if (!certReady) Serial.println("TLS roots unavailable. Telegram disabled.");
  return true;
}


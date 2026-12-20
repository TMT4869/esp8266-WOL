#pragma once
#include <stdint.h>
#include <string.h>

inline int hexDigit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

inline bool magicPacket(const char *mac, uint8_t (&packet)[102]) {
  if (strlen(mac) != 17) return false;
  memset(packet, 255, 6);
  bool any = false;
  for (int i = 0; i < 6; ++i) {
    int a = hexDigit(mac[3*i]), b = hexDigit(mac[3*i+1]);
    if (a < 0 || b < 0 || (i < 5 && mac[3*i+2] != ':')) return false;
    packet[6+i] = a*16+b;
    any |= packet[6+i] != 0;
  }
  if (!any || (packet[6] & 1)) return false;
  for (int i = 2; i <= 16; ++i) memcpy(packet+6*i, packet+6, 6);
  return true;
}

inline uint32_t broadcastOf(uint32_t ip, uint32_t mask) { return ip | ~mask; }

inline bool hostnameValid(const char *name) {
  size_t len = strlen(name);
  if (!len || len > 32 || *name == '-' || name[len-1] == '-') return false;
  for (; *name; ++name) {
    char c = *name;
    if (!(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9') && c != '-') return false;
  }
  return true;
}


#include "Protocol.h"
#include <cassert>
#include <cstdio>

int main() {
  uint8_t buf[102];
  assert(magicPacket("02:0a:10:Ce:FE:01",buf));
  uint8_t expected[]={2,10,16,206,254,1};
  for (unsigned i=0;i<6;i++) assert(buf[i]==0xff);
  for (unsigned i=1;i<=16;i++) assert(!memcmp(buf+i*6,expected,6));
  const char *bad[]={"","00:00:00:00:00:00","FF:FF:FF:FF:FF:FF",
    "00:11:22:33:44:5X","00:11:22:33:44","02-11-22-33-44-55","01:23:45:67:89:AB"};
  for (auto s:bad) assert(!magicPacket(s,buf));
  assert(broadcastOf(0xc0a80111,0xffffff00)==0xc0a801ff);
  assert(broadcastOf(0xac100811,0xfffffc00)==0xac100bff);
  assert(broadcastOf(0xc0a80111,0xffffffc0)==0xc0a8013f);
  assert(hostnameValid("wakelan") && hostnameValid("office-2"));
  const char *invalid[]={"","-start","end-","bad name","test.local","too_long","123456789012345678901234567890123"};
  for (auto s:invalid) assert(!hostnameValid(s));
  puts("PASS: 102-byte magic packet, MAC validation, /24 /22 /26 broadcasts, hostnames");
}


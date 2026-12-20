#include "Internal.h"
#include <WiFiUdp.h>
extern "C" {
#include <lwip/raw.h>
#include <lwip/icmp.h>
#include <lwip/inet_chksum.h>
}

// One outstanding ICMP request. The callback only marks a matching echo reply.
struct Job {
  uint32_t id, next, end;
  bool telegram, active, online;
};
static Job jobs[10];
static raw_pcb *pcb;
static Job *pending;
static uint32_t timeoutAt;
static uint16_t seq, cookie;
static volatile bool replied;

static u8_t receive(void*, raw_pcb*, pbuf *p, const ip_addr_t *addr) {
  if (!pending || !IP_IS_V4(addr)) return 0;
  Device *d = findDevice(pending->id);
  IPAddress target;
  if (!d || !target.fromString(d->ip) || uint32_t(target)!=ip4_addr_get_u32(ip_2_ip4(addr))) return 0;
  icmp_echo_hdr h;
  u16_t off = (pbuf_get_at(p,0)&15)*4;
  if (pbuf_copy_partial(p,&h,sizeof h,off)!=sizeof h || h.type!=ICMP_ER ||
      h.id!=cookie || h.seqno!=seq) return 0;
  replied=true;
  pbuf_free(p);
  return 1;
}

static bool probe(IPAddress ip) {
  if (!pcb) {
    pcb=raw_new(IP_PROTO_ICMP);
    if (!pcb) return false;
    raw_recv(pcb,receive,nullptr);
    cookie=os_random();
  }
  pbuf *p=pbuf_alloc(PBUF_IP,sizeof(icmp_echo_hdr),PBUF_RAM);
  if (!p) return false;
  auto *h=static_cast<icmp_echo_hdr*>(p->payload);
  *h={};
  h->type=ICMP_ECHO;
  h->id=cookie;
  h->seqno=++seq;
  h->chksum=inet_chksum(h,sizeof *h);
  ip_addr_t dst;
  ip_addr_set_ip4_u32(&dst,uint32_t(ip));
  bool ok=raw_sendto(pcb,p,&dst)==ERR_OK;
  pbuf_free(p);
  return ok;
}

static Job* lookup(uint32_t id) {
  for (auto &j:jobs) if (j.id==id) return &j;
  return nullptr;
}
bool hasJob(uint32_t id) { auto j=lookup(id); return j && j->active; }
const char *jobState(uint32_t id) {
  auto j=lookup(id);
  return !j?"unknown":j->active?"waiting":j->online?"online":"no_reply";
}
void clearJob(uint32_t id) { if (auto j=lookup(id)) *j={}; }

bool startJob(uint32_t id,bool wake,bool telegram) {
  auto d=findDevice(id);
  IPAddress ip;
  if (!d || hasJob(id) || WiFi.status()!=WL_CONNECTED || trial || !ip.fromString(d->ip)) return false;
  uint32_t mask=WiFi.subnetMask(), local=WiFi.localIP(), target=ip;
  if (!mask || ((target^local)&mask) || target==local || target==(local&mask) ||
      target==broadcastOf(local,mask)) return false;
  Job *j=lookup(id);
  if (!j) j=lookup(0);
  if (!j) return false;
  if (wake) {
    uint8_t packet[102];
    WiFiUDP udp;
    if (!magicPacket(d->mac.c_str(),packet) ||
        !udp.beginPacket(IPAddress(broadcastOf(local,mask)),9) ||
        udp.write(packet,sizeof packet)!=sizeof packet || !udp.endPacket()) return false;
  }
  uint32_t now=millis();
  *j={id,now+(wake?1500U:0U),now+(wake?90000U:15000U),telegram,true,false};
  return true;
}
static void finish(Job &j,bool ok) {
  j.active=false;
  j.online=ok;
  if (j.telegram) telegramResult(j.id,ok);
}
void jobLoop() {
  if (pending) {
    if (!replied && !due(timeoutAt)) return;
    Job &j=*pending;
    pending=nullptr;
    if (replied || due(j.end)) finish(j,replied);
  }
  static unsigned cursor;
  for (unsigned n=0;n<10;n++) {
    Job &j=jobs[cursor++%10];
    if (!j.active) continue;
    if (due(j.end)) { finish(j,false); continue; }
    if (!due(j.next)) continue;
    j.next=millis()+5000;
    Device *d=findDevice(j.id);
    IPAddress ip;
    if (!d || !ip.fromString(d->ip) || WiFi.status()!=WL_CONNECTED) continue;
    replied=false;
    pending=&j;
    timeoutAt=millis()+900;
    if (probe(ip)) return;
    pending=nullptr;
  }
}


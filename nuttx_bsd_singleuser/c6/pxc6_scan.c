/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * Portable adaptation of Tab5 R15 FIX4, not a qualified NuttX hardware driver. */
#include "pxc6_scan.h"
#include "hosted_v1.h"
#include <errno.h>
#include <string.h>
#define TRY(x) do { int rc_=(x); if(rc_<0)return rc_; } while(0)
#define FIFO_END 0x1f800u
#define R5_ERR 0xcb00u
static bool cancelled(struct pxc6_scan *s) {return s->ops->cancelled && s->ops->cancelled(s->ctx);}
static int cmd(struct pxc6_scan *s,unsigned n,uint32_t a,unsigned bits,bool crc,bool wr,void *data,size_t len,uint32_t *r,unsigned timeout){
 if(cancelled(s))return -ECANCELED;
 s->last_cmd=n;s->last_arg=a;s->last_response=0;
 uint32_t v=0;int rc=s->ops->command(s->ctx,n,a,bits,crc,wr,data,len,&v,timeout);
 s->last_response=v;
 if(rc<0)return rc;
 if((n==52||n==53)&&(v&R5_ERR))return -EIO;
 if(r)*r=v;
 return 0;
}
static int reg(struct pxc6_scan *s,unsigned fn,unsigned addr,bool wr,uint8_t *v){
 uint32_t r=0;TRY(cmd(s,52,(wr?1u<<31:0)|(fn<<28)|(addr<<9)|(wr?*v:0),48,true,wr,NULL,0,&r,300));
 if(!wr)*v=(uint8_t)r;
 return 0;
}
static int put(struct pxc6_scan *s,unsigned fn,unsigned addr,uint8_t val){return reg(s,fn,addr,true,&val);}
static int update(struct pxc6_scan *s,unsigned addr,uint8_t set,uint8_t clear){
 uint8_t v=0;TRY(reg(s,0,addr,false,&v));uint8_t target=(v&~clear)|set;
 if(target!=v)TRY(put(s,0,addr,target));
 /* R15: verify only the bits whose state is required. Other bits may
  * be card-owned/status bits. Preserve them in the RMW write. */
 uint8_t after=0,mask=set|clear;TRY(reg(s,0,addr,false,&after));
 return (after&mask)==(target&mask)?0:-EIO;
}
static int counter(struct pxc6_scan *s,unsigned addr,uint32_t *v){
 *v=0;for(unsigned i=0;i<4;i++){uint8_t b=0;TRY(reg(s,1,addr+i,false,&b));*v|=(uint32_t)b<<(8*i);}return 0;
}
static int rx(struct pxc6_scan *s,size_t *len,bool *counter_failed){
 uint32_t v=0;*len=0;*counter_failed=false;int rc=counter(s,0x60,&v);
 if(rc<0){*counter_failed=true;return rc;}
 unsigned n=(v-s->rx_count)&0xfffffu;if(!n)return -EAGAIN;
 if(n>sizeof(s->rx))return -EMSGSIZE;
 /* The existing shared host limits every DMA transaction to 3 blocks.
  * Consume the FIFO using END_ADDR - remaining, full blocks until the
  * final padded transfer. Never retry a partially consumed FIFO. */
 memset(s->rx,0,sizeof(s->rx));
 unsigned left=n,at=0;
 while(left){unsigned chunk=left>1536u?1536u:left;unsigned blocks=(chunk+511u)/512u;
  TRY(cmd(s,53,(1u<<28)|(1u<<27)|(1u<<26)|((FIFO_END-left)<<9)|blocks,48,true,false,s->rx+at,blocks*512u,NULL,1200));
  s->rx_count=(s->rx_count+chunk)&0xfffffu;left-=chunk;at+=chunk;
 }
 *len=n;return 0;
}
static int send_frame(struct pxc6_scan *s,unsigned iface,const uint8_t *payload,size_t len){
 struct tab5_hv1_frame f={.iface=iface,.payload=payload,.payload_len=(uint16_t)len,.seq=s->seq++};size_t n=0;
 memset(s->tx,0,sizeof(s->tx));if(tab5_hv1_encode(s->tx,sizeof(s->tx),&f,s->checksum,&n))return -EPROTO;
 uint64_t t=s->ops->now_ms(s->ctx);unsigned avail=0;
 do{uint32_t v=0;TRY(counter(s,0x44,&v));avail=((v>>16)-s->tx_count)&0xfffu;if(avail)break;s->ops->sleep_ms(s->ctx,20);}while(s->ops->now_ms(s->ctx)-t<2000);
 if(!avail)return -ETIMEDOUT;
 unsigned blocks=(n+511u)/512u;
 int rc=cmd(s,53,(1u<<31)|(1u<<28)|(1u<<27)|(1u<<26)|((FIFO_END-(unsigned)n)<<9)|blocks,48,true,true,s->tx,blocks*512u,NULL,1200);
 if(rc<0)return rc;
 s->tx_count=(s->tx_count+1)&0xfffu;return 0;
}
static int rpc(struct pxc6_scan *s,enum tab5_scan_action action,struct tab5_scan_list *out){
 static const char *const names[]={"RPC_INIT","RPC_RAM","RPC_STA","RPC_WIFI_START","RPC_SCAN_START","RPC_GET_NUM","RPC_GET_RECORDS"};
 s->phase=names[action];
 size_t n=0;uint32_t uid=++s->uid;
 if(action==TAB5_SCAN_INIT&&!s->nvs_enabled)TRY(tab5_scan_make_init_ram_request(uid,s->req,sizeof(s->req),&n));
 else TRY(tab5_scan_make_request(action,uid,s->req,sizeof(s->req),&n));
 TRY(send_frame(s,TAB5_HV1_SERIAL,s->req,n));uint64_t t=s->ops->now_ms(s->ctx);
 unsigned timeout=action==TAB5_SCAN_START?18000:5500;
 do{bool cf=false;int rc=rx(s,&n,&cf);
 if(rc==-EAGAIN||(cf&&rc==-ETIMEDOUT&&action==TAB5_SCAN_START)){s->ops->sleep_ms(s->ctx,20);continue;}
 if(rc<0)return rc;
 for(size_t at=0;at<n;){struct tab5_hv1_frame f;size_t used=0;
 if(tab5_hv1_decode(s->rx+at,n-at,s->checksum,&f,&used)||!used)return -EPROTO;
 at+=used;if(f.iface!=TAB5_HV1_SERIAL)continue;
 rc=tab5_scan_parse_response(action,uid,f.payload,f.payload_len,out);if(rc==-EAGAIN||rc==-ENOMSG)continue;return rc;
 }
 }while(s->ops->now_ms(s->ctx)-t<timeout);return -ETIMEDOUT;
}
static int start(struct pxc6_scan *s){
 s->phase="POWER";TRY(s->ops->power_on(s->ctx));
 s->phase="SLOT1";TRY(s->ops->slot1_prepare(s->ctx));
 s->phase="CMD0";uint32_t v=0;TRY(cmd(s,0,0,0,false,false,NULL,0,NULL,300));
 s->phase="CMD5_INQUIRY";TRY(cmd(s,5,0,48,false,false,NULL,0,&v,300));
 uint32_t ocr=v&0xff8000u;if(!ocr||!(v&0x70000000u))return -EPROTO;
 s->phase="CMD5_READY";
 for(unsigned i=0;i<20;i++){int rc=cmd(s,5,ocr,48,false,false,NULL,0,&v,300);
  if(rc<0&&rc!=-ETIMEDOUT)return rc;
  if(rc==0&&(v&0x80000000u))break;
  v=0;s->ops->sleep_ms(s->ctx,100);
 }
 if(!(v&0x80000000u)||!(v&0x70000000u))return -ETIMEDOUT;
 s->phase="CMD3";TRY(cmd(s,3,0,48,true,false,NULL,0,&v,300));if(!(v>>16)||(v&0xe000u))return -EPROTO;
 s->phase="CMD7";TRY(cmd(s,7,v&0xffff0000u,48,true,false,NULL,0,NULL,300));
 s->phase="CCCR";
 for(unsigned i=0;i<4;i++){uint8_t b;TRY(reg(s,0,i,false,&b));}
 /* R15 uses FN1 enable write followed by IO_READY polling, not an
  * extra whole-byte equality test on IO_ENABLE. */
 s->phase="FN1_ENABLE";uint8_t b=0;TRY(reg(s,0,2,false,&b));TRY(put(s,0,2,b|2));
 s->phase="FN1_READY";
 for(unsigned i=0;i<50;i++){TRY(reg(s,0,3,false,&b));if(b&2)break;s->ops->sleep_ms(s->ctx,20);}if(!(b&2))return -ETIMEDOUT;
 s->phase="BUS4";TRY(reg(s,0,8,false,&b));if((b&0x40)&&!(b&0x80))return -ENOTSUP;
 TRY(update(s,7,2,3));TRY(s->ops->slot1_width(s->ctx,4));
 s->phase="BLOCK512";TRY(put(s,0,0x110,0));TRY(put(s,0,0x111,2));TRY(reg(s,0,0x110,false,&b));if(b)return -EIO;TRY(reg(s,0,0x111,false,&b));if(b!=2)return -EIO;
 s->phase="IRQ_ENABLE";TRY(update(s,4,3,0));
 s->phase="OPEN_PATH";TRY(put(s,1,0x8c,1));
 s->phase="INIT_RX";
 size_t n=0;for(unsigned i=0;i<100;i++){bool cf;int rc=rx(s,&n,&cf);if(rc==0)break;if(rc!=-EAGAIN)return rc;s->ops->sleep_ms(s->ctx,40);}
 if(!n)return -ETIMEDOUT;
 struct tab5_hv1_frame f;struct tab5_hv1_init init;size_t used=0;
 if(tab5_hv1_decode(s->rx,n,0,&f,&used)||used!=n||tab5_hv1_parse_c6_init(&f,&init))return -EPROTO;
 s->checksum=!!(init.capabilities&TAB5_HV1_CAP_CHECKSUM);
 static const uint8_t caps[]={0x22,15,0x44,1,0,0x45,1,TAB5_HV1_C6_CHIP_ID,0x46,1,0,0x47,1,0,0x48,1,0};
 s->phase="HOST_CAPS";TRY(send_frame(s,TAB5_HV1_PRIV,caps,sizeof(caps)));struct tab5_scan_list tmp={0};
 for(unsigned i=0;i<TAB5_SCAN_START;i++)TRY(rpc(s,(enum tab5_scan_action)i,&tmp));
 return 0;
}
int pxc6_scan_init(struct pxc6_scan *s,const struct pxc6_ops *o,void *ctx){
 if(!s||!o||!o->power_on||!o->slot1_prepare||!o->slot1_width||!o->command||!o->now_ms||!o->sleep_ms)return -EINVAL;
 memset(s,0,sizeof(*s));s->ops=o;s->ctx=ctx;s->uid=0x150000u;s->nvs_enabled=false; /* R28: credentials stay in RAM. */
 int rc=start(s);
 s->ready=rc==0;s->poisoned=rc<0;return rc;
}
int pxc6_scan_run(struct pxc6_scan *s,struct tab5_scan_list *out){
 if(!s||!out)return -EINVAL;
 if(!s->ready||s->poisoned)return -ENOTCONN;
 if(s->associated)return -EBUSY;
 struct tab5_scan_list tmp={0};for(unsigned i=TAB5_SCAN_START;i<TAB5_SCAN_ACTION_COUNT;i++){
 int rc=rpc(s,(enum tab5_scan_action)i,&tmp);if(rc<0){s->poisoned=true;s->ready=false;return rc;}}
 *out=tmp;return 0;
}

static void secure_zero(void *p,size_t n){volatile uint8_t *v=p;while(n--)*v++=0;}
static int broken(struct pxc6_scan *s,int rc){s->ready=false;s->poisoned=true;s->associated=false;return rc;}
static int sta_rpc(struct pxc6_scan *s,enum tab5_sta_action a,const uint8_t *ssid,size_t sn,const uint8_t *pw,size_t pn,struct tab5_sta_result *out){
 size_t n=0;uint32_t uid=++s->uid;
 int rc=tab5_sta_make_request(a,uid,ssid,sn,pw,pn,s->req,sizeof(s->req),&n);
 if(rc<0)return rc;
 rc=send_frame(s,TAB5_HV1_SERIAL,s->req,n);
 secure_zero(s->req,sizeof(s->req));secure_zero(s->tx,sizeof(s->tx));
 if(rc<0)return broken(s,rc);
 uint64_t t=s->ops->now_ms(s->ctx);
 do{bool cf;rc=rx(s,&n,&cf);if(rc==-EAGAIN){s->ops->sleep_ms(s->ctx,20);continue;}if(rc<0)return broken(s,rc);
  for(size_t at=0;at<n;){struct tab5_hv1_frame f;size_t used=0;
   if(tab5_hv1_decode(s->rx+at,n-at,s->checksum,&f,&used)||!used)return broken(s,-EPROTO);
   at+=used;if(f.iface!=TAB5_HV1_SERIAL)continue;
   rc=tab5_sta_parse_response(a,uid,f.payload,f.payload_len,out);
   if(rc==-EAGAIN||rc==-ENOMSG)continue;
   if(rc<0){if(a==TAB5_STA_GET_CONFIG)secure_zero(s->rx,sizeof(s->rx));return broken(s,rc);}
   if(a==TAB5_STA_GET_CONFIG)secure_zero(s->rx,sizeof(s->rx));
   return 0;
  }
  if(a==TAB5_STA_GET_CONFIG)secure_zero(s->rx,sizeof(s->rx));
 }while(s->ops->now_ms(s->ctx)-t<5500);return broken(s,-ETIMEDOUT);
}
int pxc6_sta_connect(struct pxc6_scan *s,const uint8_t *ssid,size_t sn,const uint8_t *pw,size_t pn,uint8_t mac[6]){
 if(!s||!ssid||!sn||sn>32||!mac||memchr(ssid,0,sn)||pn>63||(pn&&(!pw||pn<8||memchr(pw,0,pn))))return -EINVAL;
 if(!s->ready||s->poisoned)return -ENOTCONN;
 if(s->associated)return -EBUSY;
 struct tab5_sta_result r={0};
 TRY(sta_rpc(s,TAB5_STA_MAC,NULL,0,NULL,0,&r));if(r.remote)return -EIO;
 memcpy(s->sta_mac,r.mac,6);
 TRY(sta_rpc(s,TAB5_STA_CONFIG,ssid,sn,pw,pn,&r));if(r.remote)return -EACCES;
 TRY(sta_rpc(s,TAB5_STA_CONNECT,NULL,0,NULL,0,&r));if(r.remote)return -EIO;
 uint64_t t=s->ops->now_ms(s->ctx);
 do{TRY(sta_rpc(s,TAB5_STA_AP_INFO,NULL,0,NULL,0,&r));
  if(!r.remote&&r.ap.ssid_len==sn&&!memcmp(r.ap.raw_ssid,ssid,sn)&&((pn&&r.ap.authmode>=3)||(!pn&&r.ap.authmode==0))){
   s->associated=true;memcpy(mac,s->sta_mac,6);return 0;
  }
  s->ops->sleep_ms(s->ctx,250);
 }while(s->ops->now_ms(s->ctx)-t<15000);
 /* Association not confirmed. Try orderly disconnect; never reset SDHOST. */
 int rc=sta_rpc(s,TAB5_STA_DISCONNECT,NULL,0,NULL,0,&r);if(rc<0)return rc;
 return -ETIMEDOUT;
}
int pxc6_sta_disconnect(struct pxc6_scan *s){
 if(!s||!s->ready||s->poisoned)return -ENOTCONN;
 s->associated=false;struct tab5_sta_result r;
 TRY(sta_rpc(s,TAB5_STA_DISCONNECT,NULL,0,NULL,0,&r));return r.remote?-EIO:0;
}
int pxc6_sta_send(struct pxc6_scan *s,const uint8_t *eth,size_t n){
 if(!s||!eth||n<14||n>1514)return -EINVAL;
 if(!s->ready||s->associated==false||s->poisoned)return -ENOTCONN;
 int rc=send_frame(s,TAB5_HV1_STA,eth,n);if(rc<0)return broken(s,rc);return 0;
}
int pxc6_sta_poll(struct pxc6_scan *s,void (*recv)(void *,const uint8_t *,size_t),void *arg){
 if(!s||!recv)return -EINVAL;
 if(!s->ready||!s->associated||s->poisoned)return -ENOTCONN;
 size_t n=0;bool cf;int rc=rx(s,&n,&cf);if(rc==-EAGAIN)return 0;if(rc<0)return broken(s,rc);
 int frames=0;
 for(size_t at=0;at<n;){struct tab5_hv1_frame f;size_t used=0;
  if(tab5_hv1_decode(s->rx+at,n-at,s->checksum,&f,&used)||!used)return broken(s,-EPROTO);
  at+=used;
  if(f.iface==TAB5_HV1_STA&&f.iface_num==0){if(f.payload_len<14||f.payload_len>1514)return broken(s,-EPROTO);recv(arg,f.payload,f.payload_len);frames++;}
  if(f.iface==TAB5_HV1_SERIAL){int ev=tab5_sta_event(f.payload,f.payload_len);if(ev<0)return broken(s,ev);if(ev==776){s->associated=false;return -ENOTCONN;}}
 }
 return frames;
}

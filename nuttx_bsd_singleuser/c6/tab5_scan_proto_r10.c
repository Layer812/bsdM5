/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#include "tab5_scan_proto_r10.h"
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define RPC_HDR 12u
#define RESP_SHIFT 256u
#define RQ_INIT 278u
#define RQ_SET_STORAGE 313u
#define RQ_STA_MODE 260u
#define RQ_START 280u
#define RQ_SCAN 286u
#define RQ_GET_NUM 288u
#define RQ_GET_RECORDS 289u
/* ESP-IDF Wi-Fi init; NVS is used only by the C6 Wi-Fi API. */
#define WIFI_INIT_MAGIC UINT32_C(0x1f2f3f4f)

struct cursor { const uint8_t *p; size_t len, pos; };
static int vget(struct cursor *c, uint64_t *v) {
  uint64_t x=0;
  for (unsigned i=0;i<10;i++) {
    uint8_t b;
    if (c->pos >= c->len) return -EPROTO;
    b=c->p[c->pos++];
    if(i==9 && b>1) return -EPROTO;
    x |= (uint64_t)(b & 0x7fu) << (7u*i);
    if(!(b&0x80u)) { *v=x; return 0; }
  }
  return -EPROTO;
}
static int keyget(struct cursor *c,unsigned *field,unsigned *wire) {
  uint64_t k;
  if(vget(c,&k) || (k>>3)==0 || (k>>3)>UINT32_MAX) return -EPROTO;
  *field=(unsigned)(k>>3);*wire=(unsigned)(k&7u);
  return 0;
}
static int bytesget(struct cursor *c,struct cursor *b) {
  uint64_t n;
  if(vget(c,&n) || n > c->len-c->pos) return -EPROTO;
  *b=(struct cursor){.p=c->p+c->pos,.len=(size_t)n,.pos=0};
  c->pos+=(size_t)n;return 0;
}
static int skip(struct cursor *c,unsigned w) {
  uint64_t n=0;
  if (w==0) return vget(c,&n);
  if (w==1) n=8;
  else if(w==5) n=4;
  else if(w==2) {if(vget(c,&n))return -EPROTO;}
  else return -EPROTO;
  if(n>c->len-c->pos)return -EPROTO;
  c->pos+=(size_t)n;return 0;
}
static int putv(uint8_t *p,size_t cap,size_t *at,uint64_t x) {
  do {
    uint8_t b=(uint8_t)(x&0x7fu); x>>=7;
    if(x)b|=0x80u;
    if(*at>=cap)return -ENOSPC;
    p[(*at)++]=b;
  }while(x);
  return 0;
}
static int fieldv(uint8_t *p,size_t cap,size_t *at,unsigned f,uint64_t x) {
  return putv(p,cap,at,(uint64_t)f<<3) || putv(p,cap,at,x) ? -ENOSPC : 0;
}
static int fieldb(uint8_t *p,size_t cap,size_t *at,unsigned f,
                  const uint8_t *bytes,size_t len) {
  if(putv(p,cap,at,((uint64_t)f<<3)|2u) || putv(p,cap,at,len))return -ENOSPC;
  if(len>cap-*at)return -ENOSPC;
  if(len)memcpy(p+*at,bytes,len);
  *at+=len;return 0;
}
unsigned tab5_scan_request_id(enum tab5_scan_action a) {
  switch(a) {
    case TAB5_SCAN_INIT:return RQ_INIT;
    case TAB5_SCAN_RAM_STORAGE:return RQ_SET_STORAGE;
    case TAB5_SCAN_STA_MODE:return RQ_STA_MODE;
    case TAB5_SCAN_WIFI_START:return RQ_START;
    case TAB5_SCAN_START:return RQ_SCAN;
    case TAB5_SCAN_GET_NUM:return RQ_GET_NUM;
    case TAB5_SCAN_GET_RECORDS:return RQ_GET_RECORDS;
    default:return 0;
  }
}
static int make_scan_request(enum tab5_scan_action a,uint32_t uid,
                           uint8_t *out,size_t cap,size_t *used,bool nvs) {
  static const uint8_t hdr[RPC_HDR]={1,6,0,'R','P','C','R','s','p',2,0,0};
  uint8_t b[128]={0},cfg[112]={0};size_t n=0,k=0,cfgn=0;
  unsigned id=tab5_scan_request_id(a);
  if(!out||!used||!uid||!id)return -EINVAL;
  *used=0;
  if(cap<RPC_HDR)return -ENOSPC;
  /* Only the Wi-Fi NVS flag changes; storage remains RAM during authentication. */
  if(a==TAB5_SCAN_INIT) {
    struct { unsigned key,value; } values[]={
      {1,10},{2,32},{3,1},{5,32},{6,32},{8,1},{9,1},
      {11,nvs?1:0},{13,6},{14,0},{15,752},{16,32},{20,WIFI_INIT_MAGIC}
    };
    for(size_t i=0;i<sizeof(values)/sizeof(values[0]);++i)
      if(fieldv(cfg,sizeof(cfg),&cfgn,values[i].key,values[i].value))return -ENOSPC;
    if(fieldb(b,sizeof(b),&k,1,cfg,cfgn))return -ENOSPC;
  } else if(a==TAB5_SCAN_RAM_STORAGE) {
    if(fieldv(b,sizeof(b),&k,1,1))return -ENOSPC; /* WIFI_STORAGE_RAM */
  } else if(a==TAB5_SCAN_STA_MODE) {
    if(fieldv(b,sizeof(b),&k,1,1))return -ENOSPC; /* WIFI_MODE_STA */
  } else if(a==TAB5_SCAN_START) {
    /* Default scan: config=NULL, block=true, config_set=0.  In proto3,
     * omitted config/config_set mean NULL/0.  Keep FIX2 startup and SDIO
     * logic byte-for-byte unchanged; only correct the malformed RPC. */
    if(fieldv(b,sizeof(b),&k,2,1))return -ENOSPC;
  } else if(a==TAB5_SCAN_GET_RECORDS) {
    if(fieldv(b,sizeof(b),&k,1,TAB5_SCAN_MAX_AP))return -ENOSPC;
  }
  memcpy(out,hdr,RPC_HDR);n=RPC_HDR;
  if(fieldv(out,cap,&n,1,1) || fieldv(out,cap,&n,2,id) ||
     fieldv(out,cap,&n,3,uid) || fieldb(out,cap,&n,id,b,k))return -ENOSPC;
  if(n-RPC_HDR>UINT16_MAX)return -ENOSPC;
  out[10]=(uint8_t)(n-RPC_HDR);out[11]=(uint8_t)((n-RPC_HDR)>>8);
  *used=n;return 0;
}
int tab5_scan_make_request(enum tab5_scan_action a,uint32_t uid,uint8_t *out,size_t cap,size_t *used){
 return make_scan_request(a,uid,out,cap,used,true);
}
int tab5_scan_make_init_ram_request(uint32_t uid,uint8_t *out,size_t cap,size_t *used){
 return make_scan_request(TAB5_SCAN_INIT,uid,out,cap,used,false);
}
static int ap_decode(struct cursor *c,struct tab5_scan_ap *ap) {
  uint32_t mask=0; memset(ap,0,sizeof(*ap));
  while(c->pos<c->len) {
    unsigned f,w;uint64_t x;struct cursor b;
    if(keyget(c,&f,&w))return -EPROTO;
    if(f==2) {
      size_t n;
      if(w!=2 || mask&1 || bytesget(c,&b))return -EPROTO;
      mask|=1; n=b.len;
      if(n>33)return -EPROTO;
      if(n>0 && b.p[n-1]==0)n--; /* C API optional NUL terminator */
      for(size_t i=0;i<n;i++){
        unsigned char ch=b.p[i];
        ap->ssid[i]=(char)((ch<32 || ch==127)?'_':ch);
      }
      if(n>32)return -EPROTO;
      ap->ssid_len=(unsigned)n;memcpy(ap->raw_ssid,b.p,n);
      if(n==0)memcpy(ap->ssid,"(hidden)",9);
    }else if(f==3 || f==5 || f==6){
      if(w!=0 || vget(c,&x))return -EPROTO;
      if(f==3){if(x>196)return -EPROTO;ap->channel=(unsigned)x;}
      else if(f==5) {ap->rssi=(int32_t)(uint32_t)x;}
      else {if(x>UINT32_MAX)return -EPROTO;ap->authmode=(unsigned)x;}
    }else if(skip(c,w))return -EPROTO;
  }
  if(!(mask&1))memcpy(ap->ssid,"(hidden)",9); /* proto3 empty SSID omitted */
  return 0;
}
int tab5_scan_parse_response(enum tab5_scan_action a,uint32_t uid,
                             const uint8_t *data,size_t size,
                             struct tab5_scan_list *out) {
  struct cursor c={0},body={0};
  uint64_t v;unsigned type=0,id=0,got_uid=0,mask=0,inner_mask=0;
  int remote=0;unsigned count=0,total=0;
  struct tab5_scan_list next={0};
  unsigned want=tab5_scan_request_id(a)+RESP_SHIFT;
  if(!out||!data||!uid||!want)return -EINVAL;
  if(size<RPC_HDR || size>RPC_HDR+TAB5_SCAN_MAX_RPC)return -EMSGSIZE;
  if(data[0]!=1 || data[1]!=6 || data[2]!=0 || data[9]!=2 ||
     ((size_t)data[10] | ((size_t)data[11]<<8))!=size-RPC_HDR)return -EPROTO;
  if(memcmp(data+3,"RPCEvt",6)==0)return -EAGAIN;
  if(memcmp(data+3,"RPCRsp",6)!=0)return -EPROTO;
  c=(struct cursor){.p=data+RPC_HDR,.len=size-RPC_HDR,.pos=0};
  while(c.pos<c.len) {
    unsigned f,w;
    if(keyget(&c,&f,&w))return -EPROTO;
    if(f>=1 && f<=3) {
      if(w!=0 || mask&(1u<<f) || vget(&c,&v) || v>UINT32_MAX)return -EPROTO;
      mask|=1u<<f;
      if(f==1)type=(unsigned)v;
      else if(f==2)id=(unsigned)v;
      else got_uid=(unsigned)v;
    }else if(f==want) {
      if(w!=2 || mask&16u || bytesget(&c,&body))return -EPROTO;
      mask|=16;
      while(body.pos<body.len) {
        unsigned bf,bw;struct cursor ap;
        if(keyget(&body,&bf,&bw))return -EPROTO;
        if(bf==1) {
          if(bw!=0 || inner_mask&1 || vget(&body,&v))return -EPROTO;
          remote=(int32_t)(uint32_t)v;inner_mask|=1;
        } else if(bf==2 && (a==TAB5_SCAN_GET_NUM || a==TAB5_SCAN_GET_RECORDS)) {
          if(bw!=0 || inner_mask&2 || vget(&body,&v) || v>UINT32_MAX)return -EPROTO;
          inner_mask|=2;total=(unsigned)v;
        }else if(bf==3 && a==TAB5_SCAN_GET_RECORDS) {
          if(bw!=2 || count>=TAB5_SCAN_MAX_AP || bytesget(&body,&ap))return -EPROTO;
          if(ap_decode(&ap,&next.ap[count]))return -EPROTO;
          ++count;
        }else if(skip(&body,bw))return -EPROTO;
      }
    }else if(skip(&c,w))return -EPROTO;
  }
  if(got_uid!=uid)return -ENOMSG;
  /* Proto3 omits scalar default values, notably resp=0 (success).
   * If resp is not transmitted, its correct decoded value is zero. */
  if(mask!=30u || type!=2 || id!=want)return -EPROTO;
  if(remote!=0)return -EIO; /* EREMOTEIO is not defined by ESP-IDF/Newlib. */
  if(a==TAB5_SCAN_GET_NUM){out->total=total;}
  if(a==TAB5_SCAN_GET_RECORDS){
    if(count>total && (inner_mask&2))return -EPROTO;
    if(!(inner_mask&2) && count>0)return -EPROTO;
    /* Previous GET_NUM reports the total available; GET_RECORDS has the
     * number actually returned. Leave the previous total intact. */
    next.total=out->total;next.returned=count;*out=next;
  }
  return 0;
}

/* Schema: Espressif esp_hosted 1.4.6, d42311b2cb06101f95d470699887f2f32ef09f8c.
 * GetMacAddress response is exceptional: MAC field 1, status field 2. */
static unsigned sta_id(enum tab5_sta_action a){
 switch(a){case TAB5_STA_MAC:case TAB5_STA_CONNECT:case TAB5_STA_DISCONNECT:
 case TAB5_STA_CONFIG:case TAB5_STA_GET_CONFIG:case TAB5_STA_AP_INFO:case TAB5_STA_STORAGE_FLASH:return (unsigned)a;
 case TAB5_STA_STORAGE_RAM:return 313;
 case TAB5_STA_CLEAR_CONFIG:return 284;
 default:return 0;}
}
static void erase(void *p,size_t n){volatile uint8_t *v=p;while(n--)*v++=0;}
int tab5_sta_make_request(enum tab5_sta_action a,uint32_t uid,
 const uint8_t *ssid,size_t sn,const uint8_t *pw,size_t pn,
 uint8_t *out,size_t cap,size_t *used){
 static const uint8_t hdr[RPC_HDR]={1,6,0,'R','P','C','R','s','p',2,0,0};
 uint8_t sta[160]={0},cfg[170]={0},body[180]={0};size_t st=0,ct=0,bt=0,n=RPC_HDR;
 int rc=-ENOSPC;
 if(!used)return -EINVAL;
 *used=0;
 unsigned id=sta_id(a);if(!out||!uid||!id)return -EINVAL;
 if(cap<RPC_HDR)return -ENOSPC;
 if(a==TAB5_STA_CONFIG||a==TAB5_STA_CLEAR_CONFIG){
  if(a==TAB5_STA_CLEAR_CONFIG){ssid=NULL;pw=NULL;sn=pn=0;}
  else if(!ssid||!sn||sn>32||memchr(ssid,0,sn)||pn>63||(pn&&(!pw||pn<8||memchr(pw,0,pn))))return -EINVAL;
  /* Explicit WPA2-or-better threshold for protected networks. Open is explicit.
   * Fixed-size C arrays are reconstructed by the C6 from these byte fields. */
  uint8_t th[24];size_t thn=0;
  if(fieldv(th,sizeof(th),&thn,1,(uint64_t)(int64_t)-127)||fieldv(th,sizeof(th),&thn,2,pn?3:0))goto done;
  if(fieldb(sta,sizeof(sta),&st,1,ssid,sn)||fieldb(sta,sizeof(sta),&st,2,pw,pn)||
     fieldb(sta,sizeof(sta),&st,9,th,thn)||fieldb(sta,sizeof(sta),&st,10,(const uint8_t[]){8,1},2)||fieldb(cfg,sizeof(cfg),&ct,2,sta,st)||
     fieldv(body,sizeof(body),&bt,1,0)||fieldb(body,sizeof(body),&bt,2,cfg,ct))goto done;
 }else if(a==TAB5_STA_MAC||a==TAB5_STA_GET_CONFIG){if(fieldv(body,sizeof(body),&bt,1,0))goto done; /* WIFI_IF_STA */}
 else if(a==TAB5_STA_STORAGE_FLASH||a==TAB5_STA_STORAGE_RAM){if(fieldv(body,sizeof(body),&bt,1,a==TAB5_STA_STORAGE_RAM?1:0))goto done;}
 memcpy(out,hdr,RPC_HDR);
 if(fieldv(out,cap,&n,1,1)||fieldv(out,cap,&n,2,id)||fieldv(out,cap,&n,3,uid)||fieldb(out,cap,&n,id,body,bt))goto done;
 out[10]=(uint8_t)(n-RPC_HDR);out[11]=(uint8_t)((n-RPC_HDR)>>8);*used=n;rc=0;
 done:erase(sta,sizeof(sta));erase(cfg,sizeof(cfg));erase(body,sizeof(body));if(rc)erase(out,cap);return rc;
}
/* Hosted 1.4.6 GetConfig response: field3 WifiConfig -> field2 STA ->
 * fields1/2 SSID/password. C6 may include the trailing C NUL. */
static int credential_bytes(struct cursor *c,uint8_t *dest,size_t cap,size_t *len){
 struct cursor b;if(bytesget(c,&b))return -EPROTO;
 size_t n=b.len;if(n&&b.p[n-1]==0)n--;
 if(n>cap||(n&&memchr(b.p,0,n)))return -EPROTO;
 if(n)memcpy(dest,b.p,n);
 *len=n;return 0;
}
static int credential_decode(struct cursor *cfg,struct tab5_wifi_credentials *out){
 struct cursor sta={0};unsigned found=0;
 while(cfg->pos<cfg->len){unsigned f,w;if(keyget(cfg,&f,&w))return -EPROTO;
  if(f==2){if(w!=2||found||bytesget(cfg,&sta))return -EPROTO;found=1;}
  else if(f==1)return -EPROTO;
  else if(skip(cfg,w))return -EPROTO;
 }
 if(!found)return -EPROTO;
 unsigned seen=0;
 while(sta.pos<sta.len){unsigned f,w;if(keyget(&sta,&f,&w))return -EPROTO;
  if(f==1||f==2){if(w!=2||seen&(1u<<f))return -EPROTO;seen|=1u<<f;
   int rc=f==1?credential_bytes(&sta,out->ssid,sizeof(out->ssid),&out->sn):credential_bytes(&sta,out->password,sizeof(out->password),&out->pn);
   if(rc<0)return rc;
  }else if(skip(&sta,w))return -EPROTO;
 }
 if((!out->sn&&out->pn)||(out->pn&&out->pn<8))return -EPROTO;
 for(size_t i=0;i<out->pn;i++)if(out->password[i]<32||out->password[i]>126)return -EPROTO;
 return 0;
}
int tab5_sta_parse_response(enum tab5_sta_action a,uint32_t uid,const uint8_t *data,size_t size,struct tab5_sta_result *out){
 if(!data||!out||!uid||!sta_id(a))return -EINVAL;
 if(size<RPC_HDR||size>RPC_HDR+TAB5_SCAN_MAX_RPC||data[0]!=1||data[1]!=6||data[2]||data[9]!=2||((size_t)data[10]|(size_t)data[11]<<8)!=size-RPC_HDR)return -EPROTO;
 if(!memcmp(data+3,"RPCEvt",6))return -EAGAIN;
 if(memcmp(data+3,"RPCRsp",6))return -EPROTO;
 struct cursor c={data+RPC_HDR,size-RPC_HDR,0},body={0};uint64_t v;unsigned mask=0,vals[4]={0},want=sta_id(a)+256;
 while(c.pos<c.len){unsigned f,w;if(keyget(&c,&f,&w))return -EPROTO;
  if(f<=3){if(w||mask&(1u<<f)||vget(&c,&v)||v>UINT32_MAX)return -EPROTO;mask|=1u<<f;vals[f]=(unsigned)v;}
  else if(f==want){if(w!=2||mask&16||bytesget(&c,&body))return -EPROTO;mask|=16;}
  else if(skip(&c,w))return -EPROTO;
 }
 if(vals[3]!=uid)return -ENOMSG;
 if(mask!=30||vals[1]!=2||vals[2]!=want)return -EPROTO;
 struct tab5_sta_result r={0};unsigned seen=0,remote_field=a==TAB5_STA_MAC?2:1;
 while(body.pos<body.len){unsigned f,w;struct cursor b;if(keyget(&body,&f,&w))return -EPROTO;
  if(f==remote_field){if(w||seen&1||vget(&body,&v))return -EPROTO;seen|=1;r.remote=(int32_t)(uint32_t)v;}
  else if(a==TAB5_STA_MAC&&f==1){if(w!=2||seen&2||bytesget(&body,&b)||b.len!=6)return -EPROTO;seen|=2;memcpy(r.mac,b.p,6);}
  else if(a==TAB5_STA_AP_INFO&&f==2){if(w!=2||seen&2||bytesget(&body,&b)||ap_decode(&b,&r.ap))return -EPROTO;seen|=2;}
  else if(a==TAB5_STA_GET_CONFIG&&f==2){if(w||seen&4||vget(&body,&v)||v!=0)return -EPROTO;seen|=4;}
  else if(a==TAB5_STA_GET_CONFIG&&f==3){if(w!=2||seen&2||bytesget(&body,&b)||credential_decode(&b,&r.credentials)){erase(&r,sizeof(r));return -EPROTO;}seen|=2;}
  else if(skip(&body,w))return -EPROTO;
 }
 if(!r.remote&&(a==TAB5_STA_MAC||a==TAB5_STA_AP_INFO||a==TAB5_STA_GET_CONFIG)&&!(seen&2))return -EPROTO;
 if(!r.remote&&a==TAB5_STA_MAC){unsigned nonzero=0;for(unsigned i=0;i<6;i++)nonzero|=r.mac[i];if(!nonzero||(r.mac[0]&1))return -EPROTO;}
 *out=r;erase(&r,sizeof(r));return 0;
}

int tab5_sta_event(const uint8_t *d,size_t n){
 if(!d||n<RPC_HDR)return -EPROTO;
 if(memcmp(d+3,"RPCEvt",6))return 0;
 if(d[0]!=1||d[1]!=6||d[2]||d[9]!=2||((size_t)d[10]|(size_t)d[11]<<8)!=n-RPC_HDR)return -EPROTO;
 struct cursor c={d+RPC_HDR,n-RPC_HDR,0};uint64_t v;unsigned id=0,type=0,seen=0,body_id=0;
 while(c.pos<c.len){unsigned f,w;if(keyget(&c,&f,&w))return -EPROTO;
  if(f==1||f==2){if(w||seen&(1u<<f)||vget(&c,&v)||v>UINT32_MAX)return -EPROTO;seen|=1u<<f;if(f==1)type=(unsigned)v;else id=(unsigned)v;}
  else if(f==775||f==776){struct cursor b;if(w!=2||body_id||bytesget(&c,&b))return -EPROTO;body_id=f;}
  else if(skip(&c,w))return -EPROTO;
 }
 if(seen!=6||type!=3)return -EPROTO;
 if(id==775||id==776)return body_id==id?(int)id:-EPROTO;
 return 0;
}

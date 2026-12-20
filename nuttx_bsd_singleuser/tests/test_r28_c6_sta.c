/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#include "pxc6_scan.h"
#include "hosted_v1.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
struct mock {uint64_t time;uint8_t reg[0x112],buf[6144];unsigned pending,rx_total,tx,action,scans,width,power,prep,reads,sta_step;bool cancel,fail_fifo,sta,wrong_ssid;};
static const uint8_t init[]={5,0,14,0,12,0,0,0,0,0,0,0x33,0x22,0x0c,0x12,1,0x0d,0x11,1,0x0d,0x13,1,0,0x14,1,0x14};
static int power(void *p){((struct mock*)p)->power++;return 0;}
static int prep(void *p){((struct mock*)p)->prep++;return 0;}
static int width(void *p,unsigned w){struct mock*m=p;assert((m->reg[7]&3)==2&&w==4);m->width=w;return 0;}
static uint64_t now(void*p){return ((struct mock*)p)->time;}
static void sleep_ms(void*p,unsigned t){((struct mock*)p)->time+=t;}
static bool cancel(void*p){return ((struct mock*)p)->cancel;}
static void enqueue(struct mock*m,const uint8_t*b,size_t n){assert(!m->pending);memcpy(m->buf,b,n);m->pending=n;m->rx_total+=n;}
static void var(uint8_t *b,size_t *n,unsigned v){while(v>=128){b[(*n)++]=(v&127)|128;v>>=7;}b[(*n)++]=v;}
static void response(struct mock*m,unsigned action,unsigned uid){
 uint8_t p[256]={1,6,0,'R','P','C','R','s','p',2};size_t n=12;unsigned id=tab5_scan_request_id(action)+256;
 var(p,&n,8);var(p,&n,2);var(p,&n,16);var(p,&n,id);var(p,&n,24);var(p,&n,uid);var(p,&n,(id<<3)|2);
 uint8_t body[32];size_t k=0;
 if(action==TAB5_SCAN_GET_NUM||action==TAB5_SCAN_GET_RECORDS){body[k++]=16;body[k++]=1;}
 if(action==TAB5_SCAN_GET_RECORDS){const uint8_t ap[]={18,4,'T','E','S','T',24,6,40,42};body[k++]=26;body[k++]=sizeof(ap);memcpy(body+k,ap,sizeof(ap));k+=sizeof(ap);}
 var(p,&n,k);memcpy(p+n,body,k);n+=k;p[10]=(n-12)&255;p[11]=(n-12)>>8;
 uint8_t frame[512];size_t fsize=0;struct tab5_hv1_frame f={.iface=TAB5_HV1_SERIAL,.payload_len=n,.payload=p};
 assert(!tab5_hv1_encode(frame,sizeof(frame),&f,0,&fsize));enqueue(m,frame,fsize);
}
static void sta_resp(struct mock*m,unsigned id,unsigned uid,const uint8_t *body,size_t k){
 uint8_t p[256]={1,6,0,'R','P','C','R','s','p',2};size_t n=12;id+=256;
 var(p,&n,8);var(p,&n,2);var(p,&n,16);var(p,&n,id);var(p,&n,24);var(p,&n,uid);var(p,&n,(id<<3)|2);
 var(p,&n,k);if(k)memcpy(p+n,body,k);n+=k;p[10]=n-12;p[11]=(n-12)>>8;
 uint8_t frame[512];size_t fsize;struct tab5_hv1_frame f={.iface=TAB5_HV1_SERIAL,.payload_len=n,.payload=p};
 assert(!tab5_hv1_encode(frame,sizeof(frame),&f,0,&fsize));enqueue(m,frame,fsize);
}
static void sta_tx(struct mock*m,const struct tab5_hv1_frame*f,unsigned uid){
 const unsigned order[]={257,284,282,294};unsigned step=m->sta_step++;
 unsigned id=step<4?order[step]:294;
 if(f->iface==TAB5_HV1_STA){assert(f->payload_len==1514&&f->payload[1513]==0xab);return;}
 if(step==0){const uint8_t mac[]={10,6,2,1,2,3,4,5};sta_resp(m,id,uid,mac,sizeof(mac));}
 else if(step==3&&!m->wrong_ssid){const uint8_t ap[]={18,10,18,4,'T','E','S','T',24,6,48,3};sta_resp(m,id,uid,ap,sizeof(ap));}
 else if(step>=3&&m->wrong_ssid){
  /* Locate disconnect request ID in the known request envelope. */
  if(f->payload[15]==0x9b){sta_resp(m,283,uid,NULL,0);return;}
  const uint8_t ap[]={18,10,18,4,'E','V','I','L',24,6,48,3};sta_resp(m,id,uid,ap,sizeof(ap));
 }else if(step>3){sta_resp(m,283,uid,NULL,0);}
 else sta_resp(m,id,uid,NULL,0);
}
static int command(void*p,unsigned op,uint32_t a,unsigned bits,bool crc,bool wr,void *data,size_t size,uint32_t*r,unsigned timeout){
 struct mock*m=p;assert(timeout>0);*r=0;
 if(op==0){assert(!bits&&!crc);return 0;}
 if(op==5){assert(bits==48&&!crc);*r=0x10ff8000u|(a?0x80000000u:0);return 0;}
 if(op==3){*r=0x12340000;return 0;}
 if(op==7){assert(a==0x12340000);return 0;}
 unsigned fn=(a>>28)&7,addr=(a>>9)&0x1ffff;assert(crc&&bits==48);
 if(op==52){assert(!size&&!data&&wr==!!(a>>31));
 if(fn==0){assert(addr<sizeof(m->reg));if(wr){m->reg[addr]=a&255;if(addr==2)m->reg[3]=2;}*r=m->reg[addr];}
 else{assert(fn==1);if(wr){assert(addr==0x8c&&(a&255)==1&&m->width==4);enqueue(m,init,sizeof(init));}
 else if(addr>=0x60&&addr<=0x63)*r=(m->rx_total>>(8*(addr-0x60)))&255;
 else if(addr>=0x44&&addr<=0x47)*r=(((m->tx+1)<<16)>>(8*(addr-0x44)))&255;
 else assert(0);}
 return 0;}
 assert(op==53&&fn==1&&(a&(1u<<27))&&(a&(1u<<26))&&m->width==4&&size==(a&511)*512);
 if(!wr){m->reads++;assert(m->pending&&addr==0x1f800-m->pending);if(m->fail_fifo)return -ETIMEDOUT;size_t chunk=m->pending<size?m->pending:size;memcpy(data,m->buf,chunk);memmove(m->buf,m->buf+chunk,m->pending-chunk);m->pending-=chunk;return 0;}
 struct tab5_hv1_frame f;size_t used=0;assert(!tab5_hv1_decode(data,size,0,&f,&used));assert(addr==0x1f800-used);
 if(m->tx++==0){assert(f.iface==TAB5_HV1_PRIV&&f.payload[0]==0x22);return 0;}
 unsigned act=m->action;unsigned uid=0x150000+m->tx-1;
 if(m->sta){sta_tx(m,&f,uid);return 0;}
 uint8_t req[256];size_t n;assert(!(act==TAB5_SCAN_INIT?tab5_scan_make_init_ram_request(uid,req,sizeof(req),&n):tab5_scan_make_request(act,uid,req,sizeof(req),&n)));assert(f.iface==TAB5_HV1_SERIAL&&f.payload_len==n&&!memcmp(req,f.payload,n));
 response(m,act,uid);m->action++;if(m->action==TAB5_SCAN_ACTION_COUNT){m->action=TAB5_SCAN_START;m->scans++;}return 0;
}
static const struct pxc6_ops ops={power,prep,width,command,now,sleep_ms,cancel};
static void receive(void *p,const uint8_t *b,size_t n){assert(n==1514&&b[1513]==0xab);(*(unsigned*)p)++;}
int main(void){struct mock m={0};struct pxc6_scan s;struct tab5_scan_list out;
 assert(!pxc6_scan_init(&s,&ops,&m));assert(!pxc6_scan_run(&s,&out));assert(out.ap[0].ssid_len==4&&!memcmp(out.ap[0].raw_ssid,"TEST",4));m.sta=true;
 uint8_t mac[6],eth[1514]={0};eth[1513]=0xab;
 assert(pxc6_sta_send(&s,eth,sizeof(eth))==-ENOTCONN);
 assert(pxc6_sta_connect(&s,(const uint8_t*)"TEST",4,(const uint8_t*)"password",8,mac)==0);
 assert(s.associated&&mac[0]==2&&mac[5]==5&&m.sta_step==4);
 for(size_t i=0;i<sizeof(s.req);i++)assert(!s.req[i]);
 for(size_t i=0;i<sizeof(s.tx);i++)assert(!s.tx[i]);
 puts("PASS STA config + MAC + association confirmation + request scrub");
 assert(!pxc6_sta_send(&s,eth,sizeof(eth)));assert(pxc6_sta_send(&s,eth,1515)==-EINVAL);
 uint8_t frame[1536];size_t used;struct tab5_hv1_frame f={.iface=TAB5_HV1_STA,.payload_len=sizeof(eth),.payload=eth};
 assert(!tab5_hv1_encode(frame,sizeof(frame),&f,0,&used));enqueue(&m,frame,used);unsigned count=0;
 assert(pxc6_sta_poll(&s,receive,&count)==1&&count==1);assert(!pxc6_sta_poll(&s,receive,&count));
 puts("PASS 1514-byte TX/RX, 3 blocks, bounded frames, empty poll");
 uint8_t agg[6144];size_t all=0;for(unsigned i=0;i<4;i++){size_t z;assert(!tab5_hv1_encode(agg+all,sizeof(agg)-all,&f,0,&z));all+=z;}
 unsigned before=m.reads;enqueue(&m,agg,all);assert(pxc6_sta_poll(&s,receive,&count)==4&&count==5&&m.reads-before==4);assert(!m.pending);
 puts("PASS aggregate RX four frames, four shared 3-block transfers");
 /* Disconnect event: independent known protobuf field IDs/type. */
 uint8_t e[64]={1,6,0,'R','P','C','E','v','t',2};size_t n=12;
 var(e,&n,8);var(e,&n,3);var(e,&n,16);var(e,&n,776);var(e,&n,(776<<3)|2);var(e,&n,0);e[10]=n-12;
 f.iface=TAB5_HV1_SERIAL;f.payload=e;f.payload_len=n;assert(!tab5_hv1_encode(frame,sizeof(frame),&f,0,&used));enqueue(&m,frame,used);
 assert(pxc6_sta_poll(&s,receive,&count)==-ENOTCONN&&!s.associated);assert(pxc6_sta_send(&s,eth,sizeof(eth))==-ENOTCONN);
 puts("PASS disconnect event disables TX");
 size_t z=0;assert(tab5_sta_make_request(TAB5_STA_CONFIG,1,(const uint8_t*)"TEST",4,(const uint8_t*)"short",5,frame,sizeof(frame),&z)==-EINVAL);
 assert(!tab5_sta_make_request(TAB5_STA_CONFIG,1,(const uint8_t*)"TEST",4,NULL,0,frame,sizeof(frame),&z));
 /* Nested PMF field must exist: C6 handler dereferences it unconditionally. */
 const uint8_t pmf[]={0x52,2,8,1};bool found=false;for(size_t i=0;i+sizeof(pmf)<=z;i++)if(!memcmp(frame+i,pmf,sizeof(pmf)))found=true;assert(found);
 puts("PASS open configuration, reject short password, required PMF submessage");
 struct mock bad={.wrong_ssid=true};assert(!pxc6_scan_init(&s,&ops,&bad));assert(!pxc6_scan_run(&s,&out));bad.sta=true;
 assert(pxc6_sta_connect(&s,(const uint8_t*)"TEST",4,(const uint8_t*)"password",8,mac)==-ETIMEDOUT);
 assert(!s.associated&&bad.time>=15000);assert(pxc6_sta_send(&s,eth,sizeof(eth))==-ENOTCONN);
 puts("PASS wrong AP does not become associated, disconnect on timeout");
 return 0;}

/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#include "pxc6_scan.h"
#include "hosted_v1.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
struct mock {uint64_t time;uint8_t reg[0x112],buf[1536];unsigned pending,rx_total,tx,action,scans,width,power,prep,reads;bool cancel,fail_fifo,changing_status,bad_width;unsigned cmd5_timeout;};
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
static int command(void*p,unsigned op,uint32_t a,unsigned bits,bool crc,bool wr,void *data,size_t size,uint32_t*r,unsigned timeout){
 struct mock*m=p;assert(timeout>0);*r=0;
 if(op==0){assert(!bits&&!crc);return 0;}
 if(op==5){assert(bits==48&&!crc);if(a&&m->cmd5_timeout){m->cmd5_timeout--;return -ETIMEDOUT;}*r=0x10ff8000u|(a?0x80000000u:0);return 0;}
 if(op==3){*r=0x12340000;return 0;}
 if(op==7){assert(a==0x12340000);return 0;}
 unsigned fn=(a>>28)&7,addr=(a>>9)&0x1ffff;assert(crc&&bits==48);
 if(op==52){assert(!size&&!data&&wr==!!(a>>31));
 if(fn==0){assert(addr<sizeof(m->reg));if(wr){m->reg[addr]=a&255;if(addr==2)m->reg[3]=2;}*r=m->reg[addr];if(!wr&&m->changing_status&&(addr==4||addr==7)&&m->reg[addr])*r|=0x80u;if(!wr&&m->bad_width&&addr==7&&m->reg[addr])*r&=~3u;}
 else{assert(fn==1);if(wr){assert(addr==0x8c&&(a&255)==1&&m->width==4);enqueue(m,init,sizeof(init));}
 else if(addr>=0x60&&addr<=0x63)*r=(m->rx_total>>(8*(addr-0x60)))&255;
 else if(addr>=0x44&&addr<=0x47)*r=(((m->tx+1)<<16)>>(8*(addr-0x44)))&255;
 else assert(0);}
 return 0;}
 assert(op==53&&fn==1&&(a&(1u<<27))&&(a&(1u<<26))&&m->width==4&&size==(a&511)*512);
 if(!wr){m->reads++;assert(m->pending&&addr==0x1f800-m->pending);if(m->fail_fifo)return -ETIMEDOUT;memcpy(data,m->buf,m->pending);m->pending=0;return 0;}
 struct tab5_hv1_frame f;size_t used=0;assert(size==512&&!tab5_hv1_decode(data,size,0,&f,&used));assert(addr==0x1f800-used);
 if(m->tx++==0){assert(f.iface==TAB5_HV1_PRIV&&f.payload[0]==0x22);return 0;}
 unsigned act=m->action;unsigned uid=0x150000+m->tx-1;
 uint8_t req[256];size_t n;assert(!(act==TAB5_SCAN_INIT?tab5_scan_make_init_ram_request(uid,req,sizeof(req),&n):tab5_scan_make_request(act,uid,req,sizeof(req),&n)));assert(f.iface==TAB5_HV1_SERIAL&&f.payload_len==n&&!memcmp(req,f.payload,n));
 response(m,act,uid);m->action++;if(m->action==TAB5_SCAN_ACTION_COUNT){m->action=TAB5_SCAN_START;m->scans++;}return 0;
}
static const struct pxc6_ops ops={power,prep,width,command,now,sleep_ms,cancel};
int main(void){struct mock m={0};struct pxc6_scan s;struct tab5_scan_list out;
 assert(!pxc6_scan_init(&s,&ops,&m));assert(!s.nvs_enabled&&s.ready&&m.power==1&&m.prep==1&&m.tx==5);
 assert(!pxc6_scan_run(&s,&out));assert(out.total==1&&out.returned==1&&!strcmp(out.ap[0].ssid,"TEST")&&m.scans==1);
 assert(!pxc6_scan_run(&s,&out));assert(m.scans==2&&m.power==1&&m.prep==1);puts("PASS INIT + 7 RPC + repeat scan (mock transport)");
 unsigned prev=m.reads;m.fail_fifo=true;assert(pxc6_scan_run(&s,&out)==-ETIMEDOUT);assert(m.reads==prev+1&&s.poisoned&&!s.ready);assert(pxc6_scan_run(&s,&out)==-ENOTCONN);puts("PASS CMD53 failure never retries, session poisoned");
 struct mock c={0};assert(!pxc6_scan_init(&s,&ops,&c));c.cancel=true;assert(pxc6_scan_run(&s,&out)==-ECANCELED);assert(s.poisoned);puts("PASS cancellation fails closed");
 struct mock f={.fail_fifo=true};assert(pxc6_scan_init(&s,&ops,&f)==-ETIMEDOUT);assert(f.reads==1&&!s.ready);puts("PASS first FIFO failure never retries");
 struct mock d={.changing_status=true,.cmd5_timeout=1};assert(!pxc6_scan_init(&s,&ops,&d));assert(d.cmd5_timeout==0&&d.width==4);assert(!pxc6_scan_run(&s,&out));puts("PASS FIX8 CMD5 transient and CCCR unrelated status bits");
 struct mock w={.bad_width=true};assert(pxc6_scan_init(&s,&ops,&w)==-EIO);assert(!strcmp(s.phase,"BUS4")&&s.last_cmd==52&&w.width==0&&w.tx==0);puts("PASS FIX8 wrong required CCCR bits fail with exact phase");return 0;}

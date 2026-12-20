/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
/* Host simulation of the actual R37 UI state machine, no target claims. */
#include <assert.h>
#include <stdatomic.h>
#include "bsd_c6_ui.c"
static atomic_bool linkup;
static int key_input=-1;
static bool rendered_connected;
static char rendered[28][81];
static int stop_count,scan_count,connect_count;
int bsd_a164_getc(void){int c=key_input;key_input=-1;return c;}
void bsd_lcd_terminal_putc(unsigned char c){(void)c;}
void bsd_lcd_terminal_panel(const char (*l)[81],unsigned n,bool connected){rendered_connected=connected;memset(rendered,0,sizeof(rendered));if(l&&n<=28)memcpy(rendered,l,n*81);}
void bsd_c6_wifi_initial_info(struct bsd_c6_ipv4 *o){memset(o,0,sizeof(*o));}
void bsd_c6_wifi_stop(void){atomic_store(&linkup,false);stop_count++;}
bool pxnet_link(void){return atomic_load(&linkup);}
int pxnet_scan(struct tab5_scan_list *a){scan_count++;memset(a,0,sizeof(*a));a->returned=2;a->total=2;memcpy(a->ap[0].raw_ssid,"rawAP",5);a->ap[0].ssid_len=5;strcpy(a->ap[0].ssid,"display");a->ap[0].rssi=-40;a->ap[0].authmode=3;return 0;}
int bsd_c6_wifi_connect(const uint8_t *s,size_t n,const uint8_t *p,size_t m,struct bsd_c6_ipv4 *o){connect_count++;assert(n==5&&!memcmp(s,"rawAP",5));assert(m==8&&!memcmp(p,"testpass",8));o->ready=true;o->nat_ready=true;strcpy(o->address,"192.168.1.9");strcpy(o->gateway,"192.168.1.1");strcpy(o->dns,"192.168.1.1");atomic_store(&linkup,true);return 0;}
static void wait_result(void){for(int i=0;i<2000&&busy!=NONE;i++){uint8_t k;bsd_c6_ui_poll(&k);usleep(1000);}assert(busy==NONE);}
static void feed(const char *s){while(*s)bsd_c6_ui_observe((unsigned char)*s++);}
int main(void){
 uint8_t k=0;bsd_c6_ui_start(true);assert(started&&page==CLOSED);assert(!scan_count&&!connect_count&&!stop_count);
 tap(1200,10);assert(page==MENU);action('s');wait_result();assert(page==AP_LIST&&aps.returned==2&&scan_count==1);
 tap(100,48+7*24);assert(page==SSID);action(3);assert(page==MENU);page=AP_LIST;action('1');assert(page==PASSWORD&&sn==5&&!memcmp(ssid,"rawAP",5));
 const char *p="testpass";while(*p)action(*p++);show();assert(strstr(rendered[8],"********")&&!strstr(rendered[8],"testpass"));action('\r');assert(sn==0&&pn==0);for(unsigned i=0;i<sizeof(pass);i++)assert(!pass[i]);wait_result();assert(ip.ready&&rendered_connected&&connect_count==1);assert(strstr(rendered[5],"192.168.1.9"));
 unsigned x,y;touch_xy(10,79,&x,&y);assert(x==1200&&y==10);touch_xy(10,259,&x,&y);assert(x==1020&&y==10);
 tap(x,y);assert(page==MACRO);action('\r');assert(macro_running&&macro_count==14&&page==CLOSED);
 for(unsigned i=0;i<14;i++){char sent[192]={0},ack[64];unsigned n=0;
 while(!macro_wait){assert(macro_poll(&k)==2);assert(n<191);sent[n++]=(char)k;}
 assert(strstr(sent,marker));
 assert(!strstr(sent,"inetd")&&!strstr(sent,"telnetd")&&!strstr(sent,"2323"));
 if(i==2){assert(strstr(sent,"export PATH"));assert(strstr(sent,"TERM=vt100"));}
 if(i==3)assert(strstr(sent,"/etc/mount /usr"));
 if(i==5){assert(strstr(sent,"route add default 10.88.0.1 1; netstat -rn | grep"));assert(strstr(sent,"10[.]88[.]0[.]1 "));}
 if(i==4)assert(strstr(sent,"echo nameserver 192.168.1.1 > /etc/resolv.conf"));
 if(i==8)assert(strstr(sent,"netstat -rn"));
 if(i==9)assert(strstr(sent,"ping 127.0.0.1 56 3"));
 if(i==10)assert(strstr(sent,"ping 10.88.0.1 56 3"));
 if(i==11)assert(strstr(sent,"ping 8.8.8.8 56 3"));
 if(i==12)assert(strstr(sent,"ping google.com 56 3"));
 feed(sent);feed("\n");assert(!macro_ack);
 snprintf(ack,sizeof(ack),"%s %u 0\r\n",marker,i+2);feed(ack);assert(!macro_ack);
 if(i==10)feed("3 packets transmitted, 3 packets received, 0% packet loss\r\n");
 if(i==5){feed("# ");}if(i==6){for(int j=0;j<100;j++)feed("x");feed("# ");}
 snprintf(ack,sizeof(ack),"%s %u 0%s\r\n",marker,i+1,i==5?"# ":"");feed(ack);assert(macro_ack);
 if(i<13){assert(macro_poll(&k)==2);assert(k==(uint8_t)macro_lines[i+1][0]);macro_pos=0;}else assert(macro_poll(&k)==1);}
 tap(1020,10);action('\r');while(!macro_wait)assert(macro_poll(&k)==2);feed("__SIMHBSD_MACRO_LINE__ 1 1\r\n");assert(macro_poll(&k)==1&&!macro_running);
 tap(1020,10);action('\r');while(!macro_wait)assert(macro_poll(&k)==2);
 key_input='\r';assert(macro_poll(&k)==1&&macro_running);key_input='x';assert(macro_poll(&k)==2&&k=='x'&&!macro_running);
 tap(1020,10);action('\r');while(!macro_wait)assert(macro_poll(&k)==2);
 macro_deadline=0;assert(macro_poll(&k)==0&&!macro_running);
 tap(1020,10);action('\r');assert(macro_poll(&k)==2);key_input='x';
 assert(macro_poll(&k)==2&&k==3&&!macro_running);
 assert(!macro_running);
 macro_index=10;macro_gateway_ok=true;
 macro_note_gateway("3 packets transmitted, 0 packets received, 100% packet loss");assert(!macro_gateway_ok);
 macro_index=12;macro_gate_dns();assert(strstr(macro_lines[12],"DNS skipped")&&!strstr(macro_lines[12],"ping google.com"));
 ip.nat_ready=false;tap(1020,10);action('\r');assert(macro_running&&macro_count==10);
 for(unsigned i=0;i<macro_count;i++)assert(!strstr(macro_lines[i],"route add")&&!strstr(macro_lines[i],"resolv.conf"));
 macro_cancel=true;assert(macro_poll(&k)==2&&k==3&&!macro_running);
 ip.nat_ready=true;tap(1200,10);action('d');wait_result();assert(!ip.ready&&!rendered_connected&&stop_count==1);
 tap(1200,10);tap(1020,10);action('\r');assert(macro_running&&macro_count==10);
 for(unsigned i=0;i<macro_count;i++){assert(!strstr(macro_lines[i],"route add"));assert(!strstr(macro_lines[i],"resolv.conf"));assert(!strstr(macro_lines[i],"8.8.8.8"));}
 macro_cancel=true;assert(macro_poll(&k)==2&&k==3);
 bsd_c6_ui_stop();assert(!started);puts("PASS lazy radio, shared touch targets, raw SSID, masked password, async scan/connect, host IPv4, exact macro line ACK, disconnect");return 0;
}

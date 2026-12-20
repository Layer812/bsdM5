/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * R37 reconstruction: R28 C6 backend, R33 numbered AP selection, R34 IPv4,
 * R36 single touch owner and explicit BSD-local macro. No radio on boot.
 * Only VAX console owner renders or consumes physical input; worker does
 * potentially blocking SDIO/Hosted/DHCP operations, never LCD/guest I/O.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <nuttx/input/touchscreen.h>
#include "bsd_c6_ui.h"
#include "bsd_c6_wifi.h"
#include "bsd_lcd_terminal.h"
#include "bsd_a164_keyboard.h"
#ifdef SIMHP4_USB_HOST
#include "bsd_usb_keyboard.h"
#endif
#include "pxnet_netdev.h"
#include "pxc6_board_api.h"

enum page { CLOSED, MENU, AP_LIST, SSID, PASSWORD, MACRO };
enum operation { NONE, SCAN, CONNECT, DISCONNECT };
struct request { enum operation op; uint8_t ssid[32],pass[63]; size_t sn,pn; };
struct result { enum operation op; int rc; struct tab5_scan_list aps; struct bsd_c6_ipv4 ip; };
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake=PTHREAD_COND_INITIALIZER;
static pthread_t thread;
static struct request request;
static struct result result;
static bool stopping,working,result_ready,started,tap_ok,initial_touched;
static enum page page;
static enum operation busy;
static struct bsd_c6_ipv4 ip;
static struct tab5_scan_list aps;
static uint8_t ssid[32],pass[63];
static size_t sn,pn;
static bool dirty;
static int touchfd=-1;
static uint64_t next_touch;
static unsigned esc;
static char notice[81];
static char panel[28][81];
/* The original R36 marker is deliberately matched as an entire output
 * line, not as a substring of the echoed shell command. */
static const char marker[]="__SIMHBSD_MACRO_LINE__";
static char macro_lines[18][192], observed[64];
static unsigned macro_status;
static bool macro_gateway_ok;
static unsigned macro_count, macro_index, macro_pos, observed_len;
static bool macro_running, macro_wait, observed_overflow, macro_ack, macro_cancel;
static uint64_t macro_deadline;

static void wipe(void *p,size_t n){volatile uint8_t *q=p;while(n--)*q++=0;}
static uint64_t now_ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t)<0)return 0;return (uint64_t)t.tv_sec*1000u+(uint64_t)t.tv_nsec/1000000u;}
static void say(const char *s){snprintf(notice,sizeof(notice),"%s",s);dirty=true;}
static void clear_credentials(void){wipe(ssid,sizeof(ssid));wipe(pass,sizeof(pass));sn=pn=0;esc=0;}
static int physical_key(void){
#ifdef SIMHP4_USB_HOST
  int c=bsd_usb_keyboard_getc();if(c>=0)return c;
#endif
  return bsd_a164_getc();
}
static void *worker(void *unused){
  (void)unused;bool touched=initial_touched;
  for(;;){
    pthread_mutex_lock(&lock);
    while(!stopping&&!working)pthread_cond_wait(&wake,&lock);
    if(stopping){wipe(&request,sizeof(request));pthread_mutex_unlock(&lock);break;}
    struct request job=request;wipe(&request,sizeof(request));
    pthread_mutex_unlock(&lock);
    struct result r={.op=job.op};touched=true;
    if(job.op==SCAN){r.rc=pxnet_scan(&r.aps);if(r.rc<0)bsd_c6_wifi_stop();}
    else if(job.op==CONNECT)r.rc=bsd_c6_wifi_connect(job.ssid,job.sn,job.pass,job.pn,&r.ip);
    else if(job.op==DISCONNECT){bsd_c6_wifi_stop();r.rc=0;}
    wipe(&job,sizeof(job));
    pthread_mutex_lock(&lock);result=r;result_ready=true;working=false;pthread_mutex_unlock(&lock);
  }
  if(touched)bsd_c6_wifi_stop();
  return NULL;
}
static bool submit(enum operation op){
  /* The worker releases lock before doing any radio I/O. Wait for its
   * short mailbox critical section rather than dropping a user action. */
  if(busy!=NONE||pthread_mutex_lock(&lock)!=0)return false;
  if(working||result_ready||stopping){pthread_mutex_unlock(&lock);return false;}
  request.op=op;
  if(op==CONNECT){memcpy(request.ssid,ssid,sn);memcpy(request.pass,pass,pn);request.sn=sn;request.pn=pn;}
  working=true;busy=op;pthread_cond_signal(&wake);pthread_mutex_unlock(&lock);
  if(op==CONNECT)clear_credentials();
  return true;
}
static void collect(void){
  if(busy==NONE||pthread_mutex_trylock(&lock)!=0)return;
  if(!result_ready){pthread_mutex_unlock(&lock);return;}
  struct result r=result;result_ready=false;pthread_mutex_unlock(&lock);busy=NONE;
  if(r.op==SCAN){
    printf("SIMHBSD_WIFI_SCAN rc=%d returned=%u\n",r.rc,r.aps.returned);
    if(r.rc==0&&r.aps.returned<=TAB5_SCAN_MAX_AP){aps=r.aps;if(page!=CLOSED)page=AP_LIST;say(aps.returned?"Select a number or tap the network row.":"No networks found. M: enter SSID.");}
    else{memset(&aps,0,sizeof(aps));if(page!=CLOSED)page=MENU;say("Scan failed. S: retry, M: enter SSID.");}
  }else if(r.op==CONNECT){
    printf("SIMHBSD_WIFI_CONNECT rc=%d\n",r.rc);ip=r.ip;
    if(page!=CLOSED)page=MENU;
    if(!r.rc&&ip.ready)say(ip.nat_ready?"Connected. Run MACRO for BSD routing and DNS.":"Wi-Fi connected. NAT not ready; local BSD only.");
    else if(ip.phase==4)say("Wi-Fi subnet overlaps the BSD link.");
    else if(ip.phase==2)say("Wi-Fi joined, but DHCP did not assign an address.");
    else if(ip.phase==3)say("DHCP reply received, but IPv4 setup failed.");
    else say("Could not join Wi-Fi. Check network and password.");
  }else{memset(&ip,0,sizeof(ip));if(page!=CLOSED&&page!=MACRO)page=MENU;say("Wi-Fi disconnected.");}
  fflush(stdout);dirty=true;
}
static void show(void){
  if(!dirty)return;
  dirty=false;
  const bool connected=ip.ready&&pxnet_link();
  if(page==CLOSED){bsd_lcd_terminal_panel(NULL,0,connected);return;}
  memset(panel,0,sizeof(panel));
#define L(n,...) snprintf(panel[n],sizeof(panel[n]),__VA_ARGS__)
  if(page==MACRO){
    L(1,"MACRO / BSD Network Setup");L(3,"Run only at a BSD root shell (#). This changes the guest COW session.");
    L(5,"Mount /usr, set qe0, default route and DHCP DNS, then test.");
    L(6,"Gateway: 10.88.0.1    DNS: %s",ip.ready&&ip.dns[0]?ip.dns:"not available");
    L(7,"DNS changes in guest RAM-COW only. No fsck or swap.");
    L(9,"%s",ip.ready&&ip.nat_ready?"IPv4 NAT via Wi-Fi. No inbound port forwarding.":"Local TAP only until Wi-Fi and NAT are ready.");
    L(11,"[ ENTER: RUN ]    [ Q: CLOSE ]");
  }else{
    L(1,"Wi-Fi / Tab5 NuttX host");
    L(3,"[ S: SCAN ]       [ M: ENTER SSID ]       [ Q: CLOSE ]");
    if(ip.ready&&connected){L(5,"Tab5 Wi-Fi IPv4 (DHCP): %s",ip.address);L(6,"Gateway: %s    DNS: %s",ip.gateway,ip.dns[0]?ip.dns:"-");L(8,"[ D: DISCONNECT ]");L(10,"BSD is separate: qe0 10.88.0.2/24, Tab5 TAP 10.88.0.1.");}
    else if(page==AP_LIST){for(unsigned i=0;i<aps.returned&&i<TAB5_SCAN_MAX_AP;i++){
      const struct tab5_scan_ap *ap=&aps.ap[i];char name[35];size_t n=0;
      for(;n<sizeof(name)-1&&ap->ssid[n];n++){unsigned char c=(unsigned char)ap->ssid[n];name[n]=(c>=32&&c<=126)?(char)c:'?';}name[n]=0;
      L(5+2*i,"%u  %-34s %4d dBm  CH %2u  %s",i+1,n?name:"(hidden: enter SSID)",ap->rssi,ap->channel,ap->authmode?"secure":"open");}}
    else if(page==SSID){char v[33]={0};memcpy(v,ssid,sn);L(6,"Network name / physical keyboard");L(8,"SSID: %s_",v);L(10,"Enter to continue. Ctrl+C cancels.");}
    else if(page==PASSWORD){char masked[64];memset(masked,'*',pn);masked[pn]=0;L(6,"Wi-Fi password / physical keyboard");L(8,"%s_",masked);L(10,"Enter to connect (empty for open AP). Ctrl+C cancels.");wipe(masked,sizeof(masked));}
    else L(5,"Press S to find Wi-Fi networks. M enters an SSID manually.");
    if(busy!=NONE)L(23,"%s... BSD continues running.",busy==SCAN?"Scanning":busy==CONNECT?"Connecting / DHCP":"Disconnecting");
  }
  L(25,"%s",notice);
#undef L
  bsd_lcd_terminal_panel(panel,28,connected);
}
static void open_page(enum page p){
  if(page==p){page=CLOSED;clear_credentials();}else{clear_credentials();page=p;}
  dirty=true;
}
static void select_ap(unsigned i){
  if(i>=aps.returned||i>=TAB5_SCAN_MAX_AP)return;
  clear_credentials();const struct tab5_scan_ap *a=&aps.ap[i];
  if(a->ssid_len==0||a->ssid_len>32){page=SSID;say("Hidden network: enter SSID manually.");return;}
  sn=a->ssid_len;memcpy(ssid,a->raw_ssid,sn);page=PASSWORD;say("Enter password, or leave empty for an open network.");
}
static void start_macro(void){
  if(!tap_ok){say("BSD TAP unavailable. Macro not sent.");return;}
  if(busy!=NONE){say("Wait for Wi-Fi operation before running the macro.");return;}
  static const char *const cmds[]={
    "ifconfig lo0 inet 127.0.0.1 up",
    "ifconfig qe0 inet 10.88.0.2 netmask 255.255.255.0 up",
    "PATH=/etc:/bin:/usr/bin:/usr/ucb; export PATH; TERM=vt100; export TERM",
    "[ -f /usr/ucb/netstat ] || [ -f /usr/bin/netstat ] || /etc/mount /usr"};
  bool online=ip.ready&&ip.nat_ready&&pxnet_link();
  struct in_addr dnsaddr;
  bool dns=online&&inet_pton(AF_INET,ip.dns,&dnsaddr)==1&&dnsaddr.s_addr!=0;
  macro_count=0;macro_index=macro_pos=0;
  macro_wait=macro_ack=macro_cancel=false;macro_status=0;macro_gateway_ok=false;
  observed_len=0;observed_overflow=false;
#define CMD(...) do { \
    char cmd[144]; \
    int len=snprintf(cmd,sizeof(cmd),__VA_ARGS__); \
    if(len<0||(size_t)len>=sizeof(cmd)||macro_count>=sizeof(macro_lines)/sizeof(macro_lines[0])){say("Macro too long.");return;} \
    len=snprintf(macro_lines[macro_count],sizeof(macro_lines[0]),"%s; echo %s %u $?\r",cmd,marker,macro_count+1); \
    if(len<0||(size_t)len>=sizeof(macro_lines[0])){say("Macro too long.");return;} \
    ++macro_count; \
  } while(0)
  for(unsigned i=0;i<sizeof(cmds)/sizeof(cmds[0]);i++)CMD("%s",cmds[i]);
  if(online){
    if(dns)CMD("echo nameserver %s > /etc/resolv.conf",ip.dns);
    CMD("route add default 10.88.0.1 1; netstat -rn | grep '^default ' | grep '10[.]88[.]0[.]1 '");
  }
  CMD("mount");
  CMD("ifconfig qe0");
  CMD("netstat -rn");
  CMD("ping 127.0.0.1 56 3");
  CMD("ping 10.88.0.1 56 3");
  if(online){
    CMD("ping 8.8.8.8 56 3");
    if(dns)CMD("ping google.com 56 3");
  }
  CMD("netstat -in");
#undef CMD
  macro_running=true;macro_deadline=now_ms()+120000;page=CLOSED;dirty=true;
  puts("SIMHBSD_R42_MACRO_BEGIN route DNS NAT44");
}
/* Parse guest terminal bytes directly; never depend on target sscanf's
 * EOF behavior or an interleaved shell prompt. Only complete numeric ACKs
 * matching this command are accepted; literal "$?" is rejected. */
static bool macro_parse_ack(const char *p,unsigned *status)
{
  const char *m=strstr(p,marker);
  if(!m)return false;
  p=m+sizeof(marker)-1;
  if(*p!=' ')return false;
  while(*p==' ')++p;
  unsigned step=0,n=0;
  while(*p>='0'&&*p<='9'&&n<3){step=step*10u+(unsigned)(*p++-'0');++n;}
  if(!n||step!=macro_index+1||*p!=' ')return false;
  while(*p==' ')++p;
  unsigned rc=0;n=0;
  while(*p>='0'&&*p<='9'&&n<3){rc=rc*10u+(unsigned)(*p++-'0');++n;}
  if(!n||rc>255)return false;
  while(*p==' '||*p=='\t')++p;
  /* An immediately adjacent shell prompt is also a valid boundary. */
  if(*p=='#'){++p;while(*p==' ')++p;}
  if(*p)return false;
  *status=rc;return true;
}

/* Historical ping returns zero even for 100% loss. Use the actual summary
 * from the gateway probe; do not attempt DNS when that link did not reply. */
static void macro_note_gateway(const char *line)
{
  if(!strstr(macro_lines[macro_index],"ping 10.88.0.1 "))return;
  const char *p=strstr(line,", ");
  if(!p||!strstr(line," packets transmitted,"))return;
  p+=2;
  unsigned received=0,n=0;
  while(*p>='0'&&*p<='9'&&n<3){received=received*10u+(unsigned)(*p++-'0');++n;}
  if(n&&strncmp(p," packets received",17)==0)macro_gateway_ok=received>0;
}
static void macro_gate_dns(void)
{
  if(!macro_gateway_ok&&strstr(macro_lines[macro_index],"ping google.com "))
    snprintf(macro_lines[macro_index],sizeof(macro_lines[0]),
             "echo DNS skipped: gateway did not reply; echo %s %u $?\r",marker,macro_index+1);
}

void bsd_c6_ui_observe(unsigned char ch){
  if(!macro_running||!macro_wait||macro_ack)return;
  if(ch=='\r'||ch=='\n'){
    observed[observed_len]=0;
    macro_note_gateway(observed);
    unsigned status;
    if(macro_parse_ack(observed,&status)){macro_status=status;macro_ack=true;}
    observed_len=0;observed_overflow=false;return;
  }
  if(ch==0)return;
  if(observed_len==sizeof(observed)-1){
    memmove(observed,observed+1,sizeof(observed)-2);observed_len--;
  }
  observed[observed_len++]=(char)ch;
}
static int macro_poll(uint8_t *out){
  int c=physical_key();
  /* A lingering Enter from the RUN action must not silently abort the job.
   * Ctrl-C, ESC, touch cancel, or an ordinary typed command still releases it. */
  if(c=='\r'||c=='\n')c=-1;
  /* Never trap a user in an ACK wait. Any physical key cancels the macro.
   * If a command is still being injected, discard its partial shell line. */
  if(c>=0||macro_cancel||now_ms()>=macro_deadline){
    bool partial=!macro_wait&&macro_pos!=0;
    bool dns_timeout=c<0&&!macro_cancel&&macro_wait&&
      strstr(macro_lines[macro_index],"ping google.com ")!=NULL;
    bool interrupt=macro_cancel||partial||dns_timeout;
    macro_running=false;macro_wait=false;macro_ack=false;
    printf("SIMHBSD_MACRO_RELEASE step=%u reason=%s%c",macro_index+1,
           c>=0?"keyboard":macro_cancel?"touch":"timeout",10);
    fflush(stdout);
    if(interrupt){*out=3;return 2;}
    if(c>=0){*out=(uint8_t)c;return 2;}
    return 0;
  }
  if(macro_wait){if(!macro_ack)return 1;macro_wait=macro_ack=false;macro_pos=0;
    printf("SIMHBSD_NET_STEP %u shell_rc=%u\n",macro_index+1,macro_status);fflush(stdout);
    if(macro_status){macro_running=false;puts("SIMHBSD_MACRO_STOP command failed");return 1;}
    if(++macro_index==macro_count){macro_running=false;puts("SIMHBSD_MACRO_COMPLETE shell status only; inspect ping results");return 1;}
    macro_deadline=now_ms()+120000;
  }
  if(!macro_pos)macro_gate_dns();
  *out=(uint8_t)macro_lines[macro_index][macro_pos++];
  if(*out=='\r'){macro_wait=true;observed_len=0;observed_overflow=false;
    if(strstr(macro_lines[macro_index],"ping google.com "))macro_deadline=now_ms()+30000;
  }
  return 2;
}
static void action(int c){
  if(c<0)return;
  if(esc==1){esc=c=='['?2:0;return;}
  if(esc==2){if(c>=0x40&&c<=0x7e)esc=0;return;}
  if(c==27){esc=1;return;}
  if(c==3){clear_credentials();page=MENU;say("Cancelled.");return;}
  if(page==SSID||page==PASSWORD){
    uint8_t *b=page==SSID?ssid:pass;size_t *n=page==SSID?&sn:&pn;size_t cap=page==SSID?sizeof(ssid):sizeof(pass);
    if(c=='\r'||c=='\n'){
      if(page==SSID){if(!sn){say("SSID must be 1-32 bytes.");return;}page=PASSWORD;say("Enter password.");}
      else{if(pn&&pn<8){say("Password must be empty or 8-63 characters.");return;}
        if(submit(CONNECT)){page=MENU;say("Connecting; credentials are not saved.");}else say("Wi-Fi busy. Try again.");}
    }else if(c==8||c==127){if(*n)b[--*n]=0;dirty=true;}
    else if(c>=32&&c<=126&&*n<cap){b[(*n)++]=(uint8_t)c;dirty=true;}
    return;
  }
  if(c=='q'||c=='Q'){open_page(page);return;}
  if(page==MACRO){if(c=='\r'||c=='\n')start_macro();return;}
  if(busy!=NONE)return;
  if(c=='d'||c=='D'){if(ip.ready&&submit(DISCONNECT))say("Disconnecting.");return;}
  if(ip.ready)return;
  if(c=='s'||c=='S'){if(submit(SCAN)){page=MENU;say("Scanning.");}return;}
  if(c=='m'||c=='M'){clear_credentials();page=SSID;say("Type the SSID, then Enter.");return;}
  if(page==AP_LIST&&c>='1'&&c<='8')select_ap((unsigned)(c-'1'));
}
/* Native ST7123 coordinates are portrait. Inverse of R22 framebuffer
 * keyboard-mounted orientation: invert both logical axes vs R37. */
static void touch_xy(unsigned nx,unsigned ny,unsigned *x,unsigned *y){*x=1279u-ny;*y=nx;}
static void tap(unsigned x,unsigned y){
  if(macro_running){if(x>=960&&x<1120&&y<48)macro_cancel=true;return;}
  if(y<48){if(x>=1120)open_page(MENU);else if(x>=960)open_page(MACRO);return;}
  if(page==CLOSED)return;
  const unsigned row=(y-48)/24;
  if(page==MACRO){if(row==11){if(x<272)action('\r');else if(x>=272&&x<600)action('q');}return;}
  if(page==SSID||page==PASSWORD)return;
  if(row==3){if(x<288)action('s');else if(x<688)action('m');else action('q');return;}
  if(ip.ready&&row==8){action('d');return;}
  if(page==AP_LIST&&row>=5&&row<5+2*aps.returned&&busy==NONE)select_ap((row-5)/2);
}
static void touch_poll(void){
  uint64_t t=now_ms();if(t<next_touch||touchfd<0)return;next_touch=t+30;
  uint8_t buf[offsetof(struct touch_sample_s,point)+5*sizeof(struct touch_point_s)];
  for(unsigned j=0;j<4;j++){
    ssize_t n=read(touchfd,buf,sizeof(buf));if(n<0){if(errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR){close(touchfd);touchfd=-1;}return;}
    size_t base=offsetof(struct touch_sample_s,point);if(n<=0||(size_t)n<base)return;
    int count;memcpy(&count,buf,sizeof(count));if(count<1||count>5||(size_t)count>((size_t)n-base)/sizeof(struct touch_point_s))continue;
    for(int i=0;i<count;i++){struct touch_point_s p;memcpy(&p,buf+base+(size_t)i*sizeof(p),sizeof(p));
      if((p.flags&TOUCH_DOWN)&&(p.flags&TOUCH_POS_VALID)&&p.x>=0&&p.x<720&&p.y>=0&&p.y<1280){unsigned x,y;touch_xy((unsigned)p.x,(unsigned)p.y,&x,&y);tap(x,y);break;}}
  }
}
void bsd_c6_ui_start(bool tap_ready){
  tap_ok=tap_ready;page=CLOSED;busy=NONE;clear_credentials();
  bsd_c6_wifi_initial_info(&ip);initial_touched=ip.ready;stopping=working=result_ready=false;
  pthread_attr_t attr;if(pthread_attr_init(&attr)!=0)return;
  size_t stack=8192;
#ifdef PTHREAD_STACK_MIN
  if(stack<(size_t)PTHREAD_STACK_MIN)stack=(size_t)PTHREAD_STACK_MIN;
#endif
  int rc=pthread_attr_setstacksize(&attr,stack);if(!rc)rc=pthread_create(&thread,&attr,worker,NULL);pthread_attr_destroy(&attr);
  if(rc){printf("SIMHBSD_WIFI_WORKER_UNAVAILABLE rc=%d\n",rc);return;}
  started=true;touchfd=open("/dev/input0",O_RDONLY|O_NONBLOCK);next_touch=0;
  if(touchfd<0)puts("SIMHBSD_WIFI_TOUCH_UNAVAILABLE (NSH --wifi remains available)");
  else puts("SIMHBSD_R42_SHARED_TOUCH keyboard orientation native=720 x 1280");
  say("Wi-Fi starts only on user request.");show();
}
void bsd_c6_ui_stop(void){
  if(!started)return;
  clear_credentials();macro_running=false;
  if(touchfd>=0){close(touchfd);touchfd=-1;}
  pthread_mutex_lock(&lock);stopping=true;pthread_cond_signal(&wake);pthread_mutex_unlock(&lock);
  pthread_join(thread,NULL);started=false;page=CLOSED;bsd_lcd_terminal_panel(NULL,0,false);
}
int bsd_c6_ui_poll(uint8_t *out){
  if(!started)return 0;
  collect();
  if(ip.ready&&!pxnet_link()&&busy==NONE&&submit(DISCONNECT)){memset(&ip,0,sizeof(ip));say("Wi-Fi link lost.");}
  bool was_open=page!=CLOSED;
  touch_poll();
  if(macro_running){show();return macro_poll(out);}
  if(page!=CLOSED)action(physical_key());
  show();return was_open||page!=CLOSED?1:0;
}

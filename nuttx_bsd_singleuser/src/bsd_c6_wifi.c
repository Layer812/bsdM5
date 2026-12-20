/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * Explicit physical-keyboard setup, before the guest takes keyboard ownership.
 * This application never prints a passphrase or stores credentials.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <net/if.h>
#include <netutils/dhcpc.h>
#include <netutils/netlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "bsd_a164_keyboard.h"
#include "bsd_lcd_terminal.h"
#ifdef SIMHP4_USB_HOST
#include "bsd_usb_keyboard.h"
#endif
#include "pxc6_board_api.h"
#include "pxnet_netdev.h"
#include "bsd_c6_wifi.h"
static struct bsd_c6_ipv4 initial_info;

static char wifi_if[IFNAMSIZ];
extern int pxnet_nat_set(bool enabled);
/* Pinned native NuttX flat-build API, net/route/route.h. */
extern int net_addroute_ipv4(in_addr_t target,in_addr_t netmask,in_addr_t router);
extern int net_delroute_ipv4(in_addr_t target,in_addr_t netmask);
static bool sta_default_owned;

/* An assigned per-interface gateway alone does NOT select that interface.
 * Own a real 0/0 RAM route while this application owns the DHCP lease. */
static int sta_default_install(in_addr_t router)
{
  if(!router)return -EINVAL;
  if(sta_default_owned){
    int rc=net_delroute_ipv4(0,0);
    if(rc<0&&rc!=-ENOENT)return rc;
    sta_default_owned=false;
  }
  int rc=net_addroute_ipv4(0,0,router);
  if(rc==0)sta_default_owned=true;
  return rc;
}
static void sta_default_remove(void)
{
  if(sta_default_owned){
    int rc=net_delroute_ipv4(0,0);
    if(rc==0||rc==-ENOENT)sta_default_owned=false;
  }
}
static struct in_addr dns_addr[CONFIG_NETDB_DNSSERVER_NAMESERVERS];
static unsigned dns_count;

static void wipe(void *buf,size_t n)
{
  volatile uint8_t *p=buf;
  while(n--) *p++=0;
}
static void output(const char *p)
{
  fputs(p,stdout);
  fflush(stdout);
  for (;*p;++p) {
    if (*p=='\n') bsd_lcd_terminal_putc('\r');
    bsd_lcd_terminal_putc((unsigned char)*p);
  }
}
static int key(void)
{
#ifdef SIMHP4_USB_HOST
  int c=bsd_usb_keyboard_getc();
  if (c>=0) return c;
#endif
  return bsd_a164_getc();
}
/* Use neither stdin nor argv. Physical keys belong to the setup while it
 * is open. Ignore the whole ANSI CSI sequence produced by arrow keys. */
static int line(uint8_t *buf,size_t cap,bool hidden)
{
  struct timespec t0,tn;
  if (clock_gettime(CLOCK_MONOTONIC,&t0)<0) return -EIO;
  size_t n=0;
  unsigned escape=0;
  for (;;) {
    if (clock_gettime(CLOCK_MONOTONIC,&tn)<0) return -EIO;
    if (tn.tv_sec-t0.tv_sec>=75) return -ETIMEDOUT;
    int c=key();
    if (c<0) {usleep(10000);continue;}
    if (c==3) return -ECANCELED;
    if (escape==1) {escape=c=='['?2u:0u;continue;}
    if (escape==2) {if(c>=0x40&&c<=0x7e)escape=0;continue;}
    if (c==27) {escape=1;continue;}
    if (c=='\r'||c=='\n') {output("\n");return (int)n;}
    if (c==8||c==127) {
      if(n){buf[--n]=0;output("\b \b");}
      continue;
    }
    if(c>=0x20&&c<=0x7e&&n<cap) {
      buf[n++]=(uint8_t)c;
      char masked[2]={hidden?'*':(char)c,0};
      output(masked);
    }
  }
}
void bsd_c6_wifi_stop(void)
{
  memset(&initial_info,0,sizeof(initial_info));
  if (wifi_if[0]) {
    (void)pxnet_nat_set(false);
    sta_default_remove();
    const struct in_addr zero={0};
    (void)netlib_ifdown(wifi_if);
    (void)netlib_set_ipv4addr(wifi_if,&zero);
    (void)netlib_set_ipv4netmask(wifi_if,&zero);
    (void)netlib_set_dripv4addr(wifi_if,&zero);
    wifi_if[0]=0;
  }
  while(dns_count) (void)netlib_del_ipv4dnsaddr(&dns_addr[--dns_count]);
  (void)pxnet_disassociate();
  (void)tab5_c6_radio_quiet();
}
void bsd_c6_wifi_initial_info(struct bsd_c6_ipv4 *out)
{
  if(out) *out=initial_info;
}
int bsd_c6_wifi_connect(const uint8_t *ssid,size_t sn,const uint8_t *pass,
                        size_t pn,struct bsd_c6_ipv4 *info)
{
  uint8_t mac[6];
  struct dhcpc_state lease={0};
  int rc=-EINVAL;
  if(!info) return -EINVAL;
  memset(info,0,sizeof(*info));
  if(!ssid||!sn||sn>32||pn>63||(pn&&(!pass||pn<8))) return -EINVAL;
  info->phase=1;
  rc=pxnet_associate(ssid,(size_t)sn,pass,(size_t)pn,mac,
                     wifi_if,sizeof(wifi_if));
  if(rc<0)goto done;
  info->phase=2;
  if(netlib_ifup(wifi_if)<0||pxnet_carrier_enable()<0)
    {rc=-ENETDOWN;goto done;}
  void *dhcp=dhcpc_open(wifi_if,mac,sizeof(mac));
  if(!dhcp) {rc=-EIO;goto done;}
  rc=dhcpc_request(dhcp,&lease);
  dhcpc_close(dhcp);
  if(rc<0||!pxnet_link()||!lease.ipaddr.s_addr||
     !lease.netmask.s_addr||!lease.default_router.s_addr||!lease.lease_time)
    {rc=-ENETUNREACH;goto done;}
  /* No ambiguous routes if the AP uses the guest's private subnet. */
  const uint32_t ip=ntohl(lease.ipaddr.s_addr), mask=ntohl(lease.netmask.s_addr);
  if ((ip & mask & UINT32_C(0xffffff00)) ==
      (UINT32_C(0x0a580000) & mask & UINT32_C(0xffffff00)))
    {info->phase=4;rc=-EADDRINUSE;goto done;}
  info->phase=3;
  if(netlib_set_ipv4addr(wifi_if,&lease.ipaddr)<0||
     netlib_set_ipv4netmask(wifi_if,&lease.netmask)<0||
     netlib_set_dripv4addr(wifi_if,&lease.default_router)<0)
    {rc=-EIO;goto done;}
  if(lease.num_dnsaddr>CONFIG_NETDB_DNSSERVER_NAMESERVERS)
    {rc=-EOVERFLOW;goto done;}
  for(unsigned j=0;j<lease.num_dnsaddr;++j) {
    if(!lease.dnsaddr[j].s_addr) continue;
    if(netlib_set_ipv4dnsaddr(&lease.dnsaddr[j])<0)
      {rc=-EIO;goto done;}
    dns_addr[dns_count++]=lease.dnsaddr[j];
  }
  if(!inet_ntop(AF_INET,&lease.ipaddr,info->address,sizeof(info->address))||
     !inet_ntop(AF_INET,&lease.default_router,info->gateway,sizeof(info->gateway)))
    {rc=-EIO;goto done;}
  if(dns_count && !inet_ntop(AF_INET,&dns_addr[0],info->dns,sizeof(info->dns)))
    {rc=-EIO;goto done;}
  info->ready=true;
  const int route_rc=sta_default_install(lease.default_router.s_addr);
  const int nat_rc=route_rc<0?route_rc:pxnet_nat_set(true);
  printf("SIMHBSD_R40_FIX5_HOST_DEFAULT via=%s rc=%d%c",info->gateway,route_rc,10);
  info->nat_ready=(nat_rc==0);
  printf("SIMHBSD_R40_FIX1_NAT44 rc=%d ready=%u%c",nat_rc,(unsigned)info->nat_ready,10);
  info->phase=0;
  printf("SIMHBSD_C6_STA_DHCP_READY NuttX IPv4: %s\n",info->address);
  fflush(stdout);
  return 0;
done:
  bsd_c6_wifi_stop();
  printf("SIMHBSD_C6_IPV4_FAILED phase=%u rc=%d\n",info->phase,rc);
  fflush(stdout);
  return rc;
}
int bsd_c6_wifi_start(void)
{
  uint8_t ssid[32]={0}, pass[63]={0};
  struct bsd_c6_ipv4 info={0};
  int rc=-EINVAL;
  output("\nWi-Fi setup: physical A164/USB keyboard only. Ctrl+C skips.\nSSID: ");
  int sn=line(ssid,sizeof(ssid),false);
  if(sn<=0) {rc=sn<0?sn:-EINVAL;goto done;}
  output("Password (empty for open network): ");
  int pn=line(pass,sizeof(pass),true);
  if(pn<0||(pn>0&&pn<8)) {rc=pn<0?pn:-EINVAL;goto done;}
  output("Connecting to Wi-Fi...\n");
  rc=bsd_c6_wifi_connect(ssid,(size_t)sn,pass,(size_t)pn,&info);
  initial_info=info;
  if(!rc) {output("NuttX host IPv4: ");output(info.address);output("\n");}
done:
  wipe(pass,sizeof(pass));
  wipe(ssid,sizeof(ssid));
  return rc;
}

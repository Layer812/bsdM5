/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * Private IPv4 Ethernet link between XQ and NuttX. No forwarding or Wi-Fi.
 * The SIMH executor owns this descriptor; callbacks neither wait for packets
 * nor allocate buffers. A complete Ethernet frame is one TAP operation.
 */
#include "bsd_nuttx_guestnet_tap.h"
#include "r71_guestnet.h"

#include <errno.h>
#include <fcntl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <nuttx/net/tun.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#define ETHER_HEADER_SIZE 14u

static int tap = -1;
static bool xq_started;
static const uint8_t gateway_mac[] = {0x02, 0x88, 0, 0, 0, 1};

static int addr_ioctl(int ctl, int op, struct ifreq *ifr, uint32_t addr)
{
  struct sockaddr_in in = {0};
  in.sin_family = AF_INET;
  in.sin_addr.s_addr = htonl(addr);
  if (op == SIOCSIFNETMASK)
    memcpy(&ifr->ifr_netmask, &in, sizeof(in));
  else
    memcpy(&ifr->ifr_addr, &in, sizeof(in));
  return ioctl(ctl, op, (unsigned long)ifr);
}

int bsd_guest_tap_open(void)
{
  struct ifreq ifr = {0};
  int ctl = -1;
  int err;
  int fd;

  if (tap >= 0)
    return -EBUSY;

  fd = open("/dev/tun", O_RDWR | O_NONBLOCK);
  if (fd < 0)
    return -errno;
  /* NuttX returns the allocated interface name. Use that name for all
   * address/flag changes; never operate on the real Wi-Fi interface. */
  ifr.ifr_flags = IFF_TAP | IFF_NO_PI;
  if (ioctl(fd, TUNSETIFF, (unsigned long)&ifr) < 0)
    goto fail;
  ctl = socket(AF_INET, SOCK_DGRAM, 0);
  if (ctl < 0)
    goto fail;
  /* The pinned driver initializes the TAP MAC to zero. Set a local
   * unicast MAC so guest ARP never learns an all-zero gateway address. */
  memset(&ifr.ifr_hwaddr, 0, sizeof(ifr.ifr_hwaddr));
  memcpy(ifr.ifr_hwaddr.sa_data, gateway_mac, sizeof(gateway_mac));
  if (ioctl(ctl, SIOCSIFHWADDR, (unsigned long)&ifr) < 0)
    goto fail;
  if (addr_ioctl(ctl, SIOCSIFNETMASK, &ifr, UINT32_C(0xffffff00)) < 0 ||
      addr_ioctl(ctl, SIOCSIFADDR, &ifr, UINT32_C(0x0a580001)) < 0 ||
      ioctl(ctl, SIOCGIFFLAGS, (unsigned long)&ifr) < 0)
    goto fail;
  ifr.ifr_flags |= IFF_UP;
  if (ioctl(ctl, SIOCSIFFLAGS, (unsigned long)&ifr) < 0)
    goto fail;
  close(ctl);
  xq_started = false;
  tap = fd;
  return 0;

fail:
  err = errno;
  if (ctl >= 0)
    close(ctl);
  close(fd);
  return -err;
}

bool bsd_guest_tap_ready(void)
{
  return tap >= 0;
}

bool bsd_guest_tap_claim_xq_init(void)
{
  if (tap < 0 || xq_started)
    return false;
  xq_started = true;
  return true;
}

void bsd_guest_tap_close(void)
{
  if (tap >= 0)
    {
      close(tap);
      tap = -1;
    }
}

bool r71_guestnet_write(const uint8_t *ethernet, size_t length)
{
  if (tap < 0 || !ethernet || length < ETHER_HEADER_SIZE ||
      length > R71_ETH_MTU_FRAME)
    return false;
  return write(tap, ethernet, length) == (ssize_t)length;
}

size_t r71_guestnet_read(uint8_t *dst, size_t capacity)
{
  ssize_t got;
  /* Do not request a partial frame from the character driver. */
  if (tap < 0 || !dst || capacity < R71_ETH_MTU_FRAME)
    return 0;
  got = read(tap, dst, R71_ETH_MTU_FRAME);
  return got >= (ssize_t)ETHER_HEADER_SIZE && got <= (ssize_t)R71_ETH_MTU_FRAME ? (size_t)got : 0;
}

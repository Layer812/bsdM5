/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef BSD_C6_WIFI_H
#define BSD_C6_WIFI_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
struct bsd_c6_ipv4 {
  bool ready;
  bool nat_ready;
  unsigned phase; /* 1 association, 2 DHCP, 3 address/routes/DNS, 4 overlap */
  char address[16], gateway[16], dns[16];
};
int bsd_c6_wifi_start(void);
void bsd_c6_wifi_stop(void);
int bsd_c6_wifi_connect(const uint8_t *,size_t,const uint8_t *,size_t,
                        struct bsd_c6_ipv4 *);
void bsd_c6_wifi_initial_info(struct bsd_c6_ipv4 *);
#endif

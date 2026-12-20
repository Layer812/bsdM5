/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef PXNET_NETDEV_H
#define PXNET_NETDEV_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "tab5_scan_proto_r10.h"
/* Serialized calls by the application; status is nonblocking. */
int pxnet_scan(struct tab5_scan_list *out);
int pxnet_associate(const uint8_t *ssid,size_t sn,const uint8_t *pw,size_t pn,
                    uint8_t mac[6],char *ifname,size_t cap);
int pxnet_disassociate(void);
int pxnet_carrier_enable(void);
bool pxnet_link(void);
#endif

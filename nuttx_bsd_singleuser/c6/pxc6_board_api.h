/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef PXC6_BOARD_API_H
#define PXC6_BOARD_API_H
#include "tab5_scan_proto_r10.h"
int tab5_c6_scan(struct tab5_scan_list *out);
int tab5_c6_sta_connect(const uint8_t *ssid,size_t sn,const uint8_t *pw,size_t pn,uint8_t mac[6]);
int tab5_c6_sta_disconnect(void);
/* Stop radio on fault by holding the existing C6-only reset line low. */
int tab5_c6_radio_quiet(void);
int tab5_c6_sta_send(const uint8_t *data,size_t n);
/* Must only copy to caller-owned queue, no transport reentry or net_lock. */
int tab5_c6_sta_poll(void (*receive)(void *,const uint8_t *,size_t),void *arg);
#endif

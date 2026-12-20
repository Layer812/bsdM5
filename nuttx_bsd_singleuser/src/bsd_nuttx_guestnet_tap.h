/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef BSD_NUTTX_GUESTNET_TAP_H
#define BSD_NUTTX_GUESTNET_TAP_H
#include <stdbool.h>
/* SIMH owner only, before BOOT CPU and after run_cmd returns. */
int bsd_guest_tap_open(void);
bool bsd_guest_tap_ready(void);
bool bsd_guest_tap_claim_xq_init(void);
void bsd_guest_tap_close(void);
#endif

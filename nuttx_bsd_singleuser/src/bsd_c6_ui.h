/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef BSD_C6_UI_H
#define BSD_C6_UI_H
#include <stdbool.h>
#include <stdint.h>
/* All UI/render/guest-output calls are on the single VAX console owner. */
void bsd_c6_ui_start(bool tap_ready);
void bsd_c6_ui_stop(void);
/* 0: normal guest input, 1: host consumed, 2: inject *out into guest. */
int bsd_c6_ui_poll(uint8_t *out);
void bsd_c6_ui_observe(unsigned char ch);
#endif

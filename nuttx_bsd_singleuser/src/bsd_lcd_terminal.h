/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef BSD_LCD_TERMINAL_H
#define BSD_LCD_TERMINAL_H
void bsd_lcd_terminal_init(void);
void bsd_lcd_terminal_putc(unsigned char c);
void bsd_lcd_terminal_finish(void);
#ifdef SIMHP4_NUTTX_C6
#include <stdbool.h>
void bsd_lcd_terminal_panel(const char (*lines)[81],unsigned count,bool connected);
#endif
#endif

#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Layer812 and contributors
"""Run original R41 VT100 tests against direct production R42 source."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[2]
src=(root/'src/bsd_lcd_terminal.c').read_text()
start=src.index("/* Single owner: guest terminal parser")
end=src.index("static int fd = -1;",start)
engine=src[start:end]
test=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
enum {ROWS=28,COLS=80};
'''+engine+r'''
static void feed(const char *s){while(*s)vt_feed((unsigned char)*s++);}
int main(void){
 vt_reset();feed("boot\r\n# ");assert(cells[0][0].ch=='b'&&cells[1][0].ch=='#');
 feed("\033[2J\033[HSTAR WARS");assert(cells[0][0].ch=='S'&&cells[1][0].ch==' ');
 feed("\033[12;40H@\033[1;31;44mX");assert(cells[11][39].ch=='@');
 assert(cells[11][40].fg==1&&cells[11][40].bg==4&&(cells[11][40].attr&VTBOLD));
 feed("\033[0m\033[7mR\033[0m");assert(cells[11][41].attr&VTREV);
 feed("\033[1;1H\0337\033[10;10H\0338!");assert(cells[0][0].ch=='!');
 feed("\033[2;4r\033[4;1Hbottom\n");assert(cells[2][0].ch=='b'&&cells[0][0].ch=='!');
 feed("\033[r\033[3;3H\033(0lqk\033(B");assert(cells[2][2].attr&VTDEC);
 feed("\033[5;1Habc\bX");assert(cells[4][2].ch=='X');
 feed("\033[5;2H\033[K");assert(cells[4][0].ch=='a'&&cells[4][1].ch==' ');
 feed("\033[6;80HAZ");assert(cells[5][79].ch=='A'&&cells[6][0].ch=='Z');
 feed("\033[?7l\033[6;80HBC");assert(cells[5][79].ch=='C'&&row==5);
 feed("\033[?7h\033[2J\033[Habc\033[H\033[@X");assert(cells[0][0].ch=='X'&&cells[0][1].ch=='a');
 feed("\033[H\033[P");assert(cells[0][0].ch=='a');
 feed("\033]0;ignored title\007\033[8;8HZ");assert(cells[7][7].ch=='Z');
 feed("\033[2;4r\033[?6h\033[1;1HY");assert(cells[1][0].ch=='Y');
 feed("\033[?6l\033[r\033[?25l");assert(!cursor_visible);
 feed("\033c");assert(row==0&&col==0&&top==0&&bottom==27&&cursor_visible);
 for(unsigned i=0;i<100000;i++){vt_feed((unsigned char)(i*37u));assert(row<ROWS&&col<COLS&&top<=bottom&&bottom<ROWS);}
 puts("R41_VT100_ANSI_PARSER_PASS");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 d=Path(d);(d/'vt.c').write_text(test)
 subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=undefined,bounds',str(d/'vt.c'),'-o',str(d/'vt')],check=True)
 subprocess.run([str(d/'vt')],check=True)

#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Layer812 and contributors
"""Compile actual SIMH POSIX output function with instrumented host callbacks."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / "simh/native/sim_console_nuttx.c").read_text()
start = src.rindex("static t_stat sim_os_putchar (int32 out)")
end = src.index("\n#endif\n\n/* Decode a string.", start)
function = src[start:end]
fixture = r'''
#include <assert.h>
typedef int t_stat;
typedef int int32;
#define SCPE_OK 0
static int lcd, ui, tx;
static void bsd_lcd_terminal_putc(unsigned char c) { assert(c == 'X'); lcd++; }
static void bsd_c6_ui_observe(unsigned char c) { assert(c == 'X'); ui++; }
int simulated_write(int fd, const char *buf, int n) {
    assert(fd == 1 && *buf == 'X' && n == 1); tx++; return n;
}
#define write simulated_write
'''
check = r'''
int main(void) {
    assert(sim_os_putchar('X') == SCPE_OK);
    assert(lcd == 1 && ui == 1);
#ifdef CONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG
    assert(tx == 1);
#else
    assert(tx == 0);
#endif
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "probe.c"
    source.write_text(fixture + function + check)
    for debug in (False, True):
        exe = Path(tmp) / ("debug" if debug else "standalone")
        flags = ["-DCONFIG_SIMHP4_NUTTX_VAX=1", "-DSIMHP4_NUTTX_C6=1"]
        if debug:
            flags.append("-DCONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG=1")
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                        *flags, str(source), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
print("PASS SIMH POSIX output: LCD/C6 retained, serial explicit opt-in")

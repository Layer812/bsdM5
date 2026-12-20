/*
 * simhP4 V12 probe-only MicroVAX II system list.
 *
 * V11C proved that a CPU-only list removes unrelated peripheral roots.
 * V12 adds only the primary RQ/MSCP controller for a READ-ONLY media probe.
 *
 * This is not yet the final 4.3BSD machine list.
 */

#include "vax_defs.h"

char sim_name[] = "MicroVAX II (KA630)";

void vax_init(void)
{
    sim_savename = "MicroVAX II (KA630)";
}

extern DEVICE cpu_dev;
extern DEVICE rq_dev;


/* SIMHP4 V13 added device declarations */
extern DEVICE tlb_dev;
extern DEVICE rom_dev;
extern DEVICE nvr_dev;
extern DEVICE wtc_dev;
extern DEVICE sysd_dev;
extern DEVICE qba_dev;
extern DEVICE xq_dev; /* R79 enabled only after V12 PASS */
extern DEVICE clk_dev;
extern DEVICE tti_dev;
extern DEVICE tto_dev;

/* SIMHP4_V13_STAGED_DEVICE_CLOSURE
 * Preserve the accepted V12 runtime contract during media validation:
 *   sim_devices[0] = CPU
 *   sim_devices[1] = RQ
 *   sim_devices[2] = NULL
 *
 * Only after V12 RESULT=PASS does v13_main.cpp call
 * simhp4_v13_activate_boot_devices(), replacing the visible table with the
 * minimal KA630 boot closure.  This keeps the V12 guard unchanged.
 */
/* NuttX/Core0: the complete KA630 minimal boot list is installed at
 * initial SIMH device enumeration. RQ0 alone uses immutable SD+RAM-COW.
 * XQ/C6 deliberately excluded until the first real BSD shell succeeds. */
DEVICE *sim_devices[13] = {
    &cpu_dev, &tlb_dev, &rom_dev, &nvr_dev, &wtc_dev, &sysd_dev,
    &qba_dev, &clk_dev, &tti_dev, &tto_dev, &rq_dev, NULL
};

#ifdef SIMHP4_NUTTX_TAP
extern void bsd_guest_tap_expose_xq(int enabled);
void bsd_guest_tap_expose_xq(int enabled)
{
    /* Keep the existing NULL sentinel in slot 12 of the allocated array. */
    sim_devices[11] = enabled ? &xq_dev : NULL;
}
#endif

t_stat sim_load (FILE *fileref, CONST char *cptr, CONST char *fnam, int flag)
{
t_stat r;
int32 i;
uint32 origin, limit, step = 1;

if (flag)
    return sim_messagef (SCPE_NOFNC, "Command Not Implemented\n");
if (sim_switches & SWMASK ('R')) {
    origin = ROMBASE;
    limit = ROMBASE + ROMSIZE;
    }
else if (sim_switches & SWMASK ('N')) {
    origin = NVRBASE;
    limit = NVRBASE + NVRASIZE;
    step = 2;
    }
else {
    origin = 0;
    limit = (uint32) cpu_unit.capac;
    if (sim_switches & SWMASK ('O')) {
        origin = (int32) get_uint (cptr, 16, 0xFFFFFFFF, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        }
    }
while ((i = Fgetc (fileref)) != EOF) {
    if (origin >= limit)
        return SCPE_NXM;
    if (sim_switches & SWMASK ('R'))
        rom_wr_B (origin, i);
    else
        WriteB (origin, i);
    origin = origin + step;
    }
return SCPE_OK;
}

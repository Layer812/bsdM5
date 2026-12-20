/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * MicroVAX II 4.3BSD single-user NuttX entry. No SD/flash write API.
 * Requires a board PSRAM hook proving every byte is in external RAM.
 */
#include <nuttx/config.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "vax_defs.h"
#include "sim_timer.h"
#include "bsd_guest_session.h"
#include "bsd_guest_boot_worker.h"
#include "bsd_vax_guest_ram.h"
#include "bsd_board_psram.h"
#include "bsd_vax_keyboard_nuttx.h"
#include "bsd_lcd_terminal.h"
#include "bsd_a164_keyboard.h"
#include "bsd_local_console.h"
#ifdef SIMHP4_USB_HOST
#include "bsd_usb_keyboard.h"
#endif

#ifdef SIMHP4_NUTTX_TAP
#include "bsd_nuttx_guestnet_tap.h"
extern void bsd_guest_tap_expose_xq(int enabled);
extern DEVICE xq_dev;
#endif

#ifdef SIMHP4_NUTTX_C6
#include "bsd_c6_wifi.h"
#include "bsd_c6_ui.h"
#endif

/* Strong board override mandatory to boot. Weak fallback is fail-closed:
 * no implicit libc malloc, no claim that the NuttX heap is PSRAM. */
#if !defined(CONFIG_SIMHP4_NUTTX_VAX)
/* Host fixture only; native link requires the real strong board hook. */
__attribute__((weak)) int simhp4_board_psram(struct simhp4_board_psram *out)
{ (void)out; return -ENOSYS; }
#endif

static void *external_cow_alloc(void *ctx, size_t bytes, size_t align)
{
  struct simhp4_board_psram *p = ctx;
  void *mem = p->alloc(p->context, bytes, align);
  if (mem && !p->external(p->context, mem, bytes)) {
    p->release(p->context, mem);
    return NULL;  /* absolutely no fallback to internal RAM */
  }
  return mem;
}
static void external_cow_free(void *ctx, void *mem)
{
  struct simhp4_board_psram *p = ctx;
  p->release(p->context, mem);
}

extern int32 sim_finit(void);
extern t_stat run_cmd(int32 flag, CONST char *cptr);
extern DEVICE nvr_dev;
extern uint8 *nvr;
extern uint8 nvr_empty_valid[NVRSIZE];
extern t_bool ka_hltenab;
extern uint32 *M; /* owned solely by single Core0 executor once run_cmd returned */
extern t_stat nvr_reset(DEVICE *dptr);
extern void wtc_set_valid(void);

int main(int argc, char **argv)
{
#ifndef CONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG
  /* Dedicated app task group: detach all inherited standard streams before
   * any SIMH/worker diagnostics. The LCD and physical input stay independent. */
  if (bsd_local_console_detach() < 0)
    return 9; /* no fallback to a possibly blocking serial device */
#endif
#ifdef SIMHP4_NUTTX_TAP
#ifdef SIMHP4_NUTTX_C6
  const bool use_wifi = argc == 2 && strcmp(argv[1], "--wifi") == 0;
  const bool use_offline = argc == 2 && strcmp(argv[1], "--offline") == 0;
#else
  const bool use_wifi = false;
#endif
#ifdef SIMHP4_NUTTX_C6
  /* R37: expose private TAP by default, but keep RF lazy. Explicit --offline
   * preserves the prior no-TAP path. TAP failure still permits BSD boot. */
  const bool use_tap = argc == 1 || use_wifi || (argc == 2 && strcmp(argv[1], "--tap") == 0);
  if (argc != 1 && !use_tap && !use_offline) {
#else
  const bool use_tap = use_wifi || (argc == 2 && strcmp(argv[1], "--tap") == 0);
  if (argc != 1 && !use_tap) {
#endif
#else
  (void)argv;
  if (argc != 1) {
#endif
    fprintf(stderr,"simhbsd: single-user only; extra arguments forbidden\n");
    return 2;
  }
  struct simhp4_board_psram ps = {0};
  const int board = simhp4_board_psram(&ps);
  if (board || !ps.alloc || !ps.release || !ps.external) {
    fprintf(stderr,"simhbsd: external PSRAM board hook missing; refusing boot\n");
    return 3;
  }
  printf("R16_BOARD_PSRAM_HOOK_PASS\n");
  fflush(stdout);
  int bound = bsd_vax_guest_ram_bind(ps.context, ps.alloc,
                                     ps.release, ps.external);
  if (bound) {
    fprintf(stderr,"simhbsd: guest RAM PSRAM binding failed %d\n",bound);
    return 4;
  }

  int vax_halted = 0;
  bsd_guest_session session = {0};
  bsd_guest_boot_worker worker = {0};
  const bsd_rq0_runtime_config cfg = {
    .context = &ps,
    .external_alloc = external_cow_alloc,
    .external_free = external_cow_free,
    .max_dirty = 0,
    .buckets = 0
  };
  int rc = bsd_guest_prepare(&session, &cfg);
  if (rc) {
    fprintf(stderr,"simhbsd: readonly disk/PSRAM preflight failed %d\n",rc);
    goto finished;
  }
  printf("R16_READONLY_DISK_COW_PREPARED\n");
  fflush(stdout);
  if (sim_finit() != 1) { rc = -EIO; goto cleanup; }
  if (sim_timer_init()) { rc = -EIO; goto cleanup; }
  if (sim_ttinit() != SCPE_OK) { rc = -EIO; goto cleanup; }
  t_stat status = nvr_reset(&nvr_dev);
  if (status != SCPE_OK || nvr == NULL) {
    rc = -EIO;
    goto console_cleanup;
  }
  memcpy(nvr,nvr_empty_valid,NVRSIZE); /* NVR only in RAM; never SD/NVS */
  wtc_set_valid();
  ka_hltenab = TRUE; /* preserved historical KA630 ROM console entry */
  if (!simhp4_vax_keyboard_init()) { rc = -ENOMEM; goto console_cleanup; }
  rc = bsd_guest_attach_rq0(&session);
  if (rc) goto console_cleanup;
  printf("R16_RQ0_ATTACHED\n");
  fflush(stdout);
  rc = bsd_guest_arm_singleuser(&session);
  if (rc) goto console_cleanup;

#ifdef SIMHP4_NUTTX_C6
  if (use_wifi) {
    bsd_lcd_terminal_init();
    bsd_a164_start();
#ifdef SIMHP4_USB_HOST
    bsd_usb_keyboard_start();
#endif
    int wifi_rc=bsd_c6_wifi_start();
    if (wifi_rc<0)
      fprintf(stderr,"simhbsd: C6 setup failed (%d); BSD continues\n",wifi_rc);
  }
#endif
  rc = bsd_guest_boot_worker_start(&worker, &session);
  if (rc) {
#ifdef SIMHP4_NUTTX_C6
    if(use_wifi) {
      bsd_c6_wifi_stop();
      (void)bsd_a164_stop();
#ifdef SIMHP4_USB_HOST
      (void)bsd_usb_keyboard_stop();
#endif
      bsd_lcd_terminal_finish();
    }
#endif
    goto console_cleanup;
  }

  /* A blocking real VAX CPU executor on Core0; the POSIX worker consumes
   * ROM BDR status independently. */
  printf("R16_KA630_BOOT_BEGIN\n");
  fflush(stdout);
#ifdef SIMHP4_NUTTX_C6
  if(!use_wifi)
#endif
  {
    bsd_lcd_terminal_init();
    bsd_a164_start();
#ifdef SIMHP4_USB_HOST
    bsd_usb_keyboard_start();
#endif
  }
#ifdef SIMHP4_NUTTX_TAP
  if (use_tap) {
    const int tap_rc = bsd_guest_tap_open();
    bsd_guest_tap_expose_xq(tap_rc == 0);
    if (tap_rc < 0)
      fprintf(stderr, "simhbsd: TAP unavailable (%d); booting offline\n", tap_rc);
    else
      printf("SIMHBSD_QE_TAP_READY host=10.88.0.1/24 (local only)\n");
    fflush(stdout);
  }
#endif
#ifdef SIMHP4_NUTTX_C6
  if(use_tap) bsd_c6_ui_start(bsd_guest_tap_ready());
#endif
  status = run_cmd(RU_BOOT,"CPU");
#ifdef SIMHP4_NUTTX_C6
  if(use_tap) bsd_c6_ui_stop();
#endif
#ifdef SIMHP4_NUTTX_TAP
  if (bsd_guest_tap_ready()) {
    if (xq_dev.numunits && (xq_dev.units[0].flags & UNIT_ATT))
      (void)xq_dev.detach(&xq_dev.units[0]);
    bsd_guest_tap_expose_xq(0);
    bsd_guest_tap_close();
  }
#endif
#ifdef SIMHP4_NUTTX_C6
  if(use_wifi) bsd_c6_wifi_stop();
#endif
  int keyboard_stop = bsd_a164_stop();
#ifdef SIMHP4_USB_HOST
  if (bsd_usb_keyboard_stop()) keyboard_stop = 1;
#endif
  bsd_lcd_terminal_finish();
  /* A real kernel HALT is a normal SIMH stop, not an emulator error.
   * It proves the CPU stopped, not that guest filesystems were synced.
   * Never power off automatically on a generic HALT/panic. */
  vax_halted = (SCPE_BARE_STATUS(status) == STOP_HALT);
  rc = (status == SCPE_OK || vax_halted) && !keyboard_stop ? 0 : -EIO;
  printf("R21_VAX_EXECUTOR_RETURN status=%d halt=%d\n", (int)status, vax_halted);
  fflush(stdout);
  const int boot_result = bsd_guest_boot_worker_status(&worker);
  if (boot_result < 0) rc = boot_result;
  if (boot_result == 0) rc = -EIO; /* not accepted as booted */
  if (bsd_guest_boot_worker_stop_join(&worker)) {
    /* Fail-closed: worker could still reference the session or FIFO.
     * Do not release PSRAM while its ownership is uncertain. */
    fprintf(stderr,"simhbsd: boot worker join failed; RAM deliberately retained\n");
    return 5;
  }

console_cleanup:
  /* sim_ttclose is called only after confirmed sim_ttinit success. */
  if (sim_ttclose() != SCPE_OK) {
    fprintf(stderr,"R21_CONSOLE_CLOSE_FAILED\n");
    rc = -EIO;
  }
cleanup:
  /* run_cmd has returned or was not started: no in-flight VAX execution.
   * A failed detach retains PSRAM and must block unbinding. */
  if (session.state != BSD_GUEST_EMPTY && session.state != BSD_GUEST_STOPPED) {
    if (bsd_guest_shutdown(&session,1)) {
      fprintf(stderr,"simhbsd: RQ0 detach failed; PSRAM retained\n");
      return 6;
    }
  }
finished:
  if (M) {
    if (bsd_vax_guest_ram_free(M)) return 7;
    M = NULL;
  }
  if (bsd_vax_guest_ram_unbind()) return 8;
  if (vax_halted && !rc) {
    printf("R21_VAX_HALTED_HOST_RESOURCES_RELEASED\n");
    printf("Host stopped. Volatile disk changes discarded; verify guest sync before power off.\n");
    fflush(stdout);
  }
  return rc ? 1 : 0;
}

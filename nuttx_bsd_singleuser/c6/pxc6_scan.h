/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#ifndef PXC6_SCAN_H
#define PXC6_SCAN_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "tab5_scan_proto_r10.h"
/* OS adapter contract: callbacks return 0 or negative errno. Every command
 * must acquire the SAME controller lock as SD slot 0, select slot 1 and
 * preserve/restore slot 0 clocks, width, DMA, interrupts and controller state.
 * No global reset while SD is mounted. DMA buffers must be bounced by adapter
 * into proven coherent internal SRAM; no DMA directly into this struct.
 * An adapter is NOT provided by the portable protocol implementation. */
struct pxc6_ops {
 int (*power_on)(void *ctx); /* proven 0x44 bit0 RMW + GPIO15 LOW->HIGH */
 int (*slot1_prepare)(void *ctx); /* GPIO12,13,11,10,9,8; 1bit 400kHz */
 int (*slot1_width)(void *ctx, unsigned width);
 int (*command)(void *ctx,unsigned op,uint32_t arg,unsigned response_bits,
                bool crc,bool write,void *data,size_t size,uint32_t *response,
                unsigned timeout_ms);
 uint64_t (*now_ms)(void *ctx);
 void (*sleep_ms)(void *ctx,unsigned ms);
 bool (*cancelled)(void *ctx); /* optional; worker generation cancellation */
};
struct pxc6_scan {
 const struct pxc6_ops *ops; void *ctx;
 uint32_t rx_count,tx_count,uid; uint16_t seq;
 bool checksum,ready,poisoned;
 uint8_t rx[6144],tx[1536],req[256];
 bool associated,nvs_enabled,nvs_loaded;
 struct tab5_wifi_credentials nvs_cache;
 uint8_t sta_mac[6];
 /* Last protocol stage/command, session-local (no boot-time buffers). */
 const char *phase; unsigned last_cmd; uint32_t last_arg,last_response;
};
/* One caller/worker only. After a failed or cancelled session no reinit
 * without an explicit, safe board reset of C6 (never reset shared SDHOST). */
int pxc6_scan_init(struct pxc6_scan *s,const struct pxc6_ops *ops,void *ctx);
int pxc6_scan_run(struct pxc6_scan *s,struct tab5_scan_list *out);
/* Single owner only, association is not IP connectivity. */
int pxc6_sta_connect(struct pxc6_scan *s,const uint8_t *ssid,size_t sn,
 const uint8_t *pw,size_t pn,uint8_t mac[6]);
int pxc6_sta_disconnect(struct pxc6_scan *s);
int pxc6_sta_send(struct pxc6_scan *s,const uint8_t *ethernet,size_t len);
/* Callback must copy immediately and must not reenter the transport. */
int pxc6_sta_poll(struct pxc6_scan *s,void (*receive)(void *,const uint8_t *,size_t),void *arg);
#endif

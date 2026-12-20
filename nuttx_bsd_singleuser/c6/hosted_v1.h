/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * Portable, original implementation of ESP-Hosted-MCU v1.4.6 wire-frame
 * handling.  No ESP-IDF, RTOS, NuttX, or hardware dependency.
 * This does NOT provide an SDMMC host controller or RPC transport.
 */
#ifndef TAB5_HOSTED_V1_H
#define TAB5_HOSTED_V1_H
#include <stddef.h>
#include <stdint.h>

#define TAB5_HV1_HEADER_LEN 12u
#define TAB5_HV1_SDIO_PACKET_MAX 1536u
#define TAB5_HV1_PAYLOAD_MAX (TAB5_HV1_SDIO_PACKET_MAX-TAB5_HV1_HEADER_LEN)
#define TAB5_HV1_PRIV_EVENT 0x33u
#define TAB5_HV1_PRIV_INIT 0x22u
#define TAB5_HV1_C6_CHIP_ID 0x0du
#define TAB5_HV1_CAP_SDIO 0x01u
#define TAB5_HV1_CAP_CHECKSUM 0x80u

enum tab5_hv1_iface {
  TAB5_HV1_STA=1, TAB5_HV1_AP=2, TAB5_HV1_SERIAL=3,
  TAB5_HV1_HCI=4, TAB5_HV1_PRIV=5, TAB5_HV1_TEST=6,
  TAB5_HV1_ETH=7
};
enum tab5_hv1_status {
  TAB5_HV1_OK=0, TAB5_HV1_BAD_ARG=-1, TAB5_HV1_TRUNCATED=-2,
  TAB5_HV1_INVALID=-3, TAB5_HV1_CHECKSUM=-4,
  TAB5_HV1_UNSUPPORTED_PEER=-5
};
struct tab5_hv1_frame {
  uint8_t iface, iface_num, flags, throttle, pkt_type;
  uint16_t seq, payload_len;
  const uint8_t *payload; /* borrowed pointer into caller's RX buffer */
};
struct tab5_hv1_init {
  uint8_t chip_id, capabilities, rx_queue, tx_queue;
  uint32_t ext_capabilities;
  int has_chip, has_caps, has_rx_queue, has_tx_queue, has_ext_caps;
};

/* The checksum flag must be selected from the peer's actual config.
 * For first-frame INIT discovery, checksum may be unavailable yet; callers
 * must not claim integrity unless check_checksum was explicitly true.
 */
int tab5_hv1_decode(const uint8_t *wire, size_t bytes_available,
                    int check_checksum, struct tab5_hv1_frame *out,
                    size_t *bytes_consumed);
int tab5_hv1_encode(uint8_t *wire, size_t capacity,
                    const struct tab5_hv1_frame *in,
                    int add_checksum, size_t *bytes_written);

/* Validates the v1.4.6 C6-specific private INIT event and bounded TLVs.
 * This is only *parsing*: no C6 reset, OTA, Wi-Fi, RPC or SDIO I/O.
 */
int tab5_hv1_parse_c6_init(const struct tab5_hv1_frame *frame,
                           struct tab5_hv1_init *out);
#endif

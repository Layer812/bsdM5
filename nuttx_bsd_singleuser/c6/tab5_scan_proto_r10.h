/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * Tab5 ESP-Hosted-MCU v1.4.x Wi-Fi scan RPC. Protocol encoding only;
 * credential RPC uses the C6 Wi-Fi API, never raw Flash access.
 */
#ifndef TAB5_SCAN_PROTO_R10_H
#define TAB5_SCAN_PROTO_R10_H
#include <stddef.h>
#include <stdint.h>

#define TAB5_SCAN_MAX_AP 8u
#define TAB5_SCAN_MAX_RPC 1500u

enum tab5_scan_action {
  TAB5_SCAN_INIT=0,
  TAB5_SCAN_RAM_STORAGE,
  TAB5_SCAN_STA_MODE,
  TAB5_SCAN_WIFI_START,
  TAB5_SCAN_START,
  TAB5_SCAN_GET_NUM,
  TAB5_SCAN_GET_RECORDS,
  TAB5_SCAN_ACTION_COUNT
};
struct tab5_scan_ap {
  char ssid[34]; /* sanitized UTF-8 bytes, ASCII controls replaced */
  uint8_t raw_ssid[32];
  unsigned ssid_len, authmode; /* raw bytes, never use display SSID for association */
  int rssi;
  unsigned channel;
};
struct tab5_scan_list {
  unsigned total;
  unsigned returned;
  struct tab5_scan_ap ap[TAB5_SCAN_MAX_AP];
};
/* Payloads are complete ESP-Hosted SERIAL RPC TLVs, not SDIO packets. */
int tab5_scan_make_request(enum tab5_scan_action action, uint32_t uid,
                           uint8_t *out, size_t cap, size_t *used);
/* -EAGAIN for asynchronous events, -ENOMSG for nonmatching UID; -EPROTO
 * for invalid packets; -EIO for coprocessor error response (portable ESP-IDF/Newlib).
 * GET_RECORDS fills out->ap only on complete, validated response.
 */
int tab5_scan_parse_response(enum tab5_scan_action action, uint32_t uid,
                             const uint8_t *data, size_t size,
                             struct tab5_scan_list *out);
unsigned tab5_scan_request_id(enum tab5_scan_action action);
int tab5_scan_make_init_ram_request(uint32_t uid,uint8_t *out,size_t cap,size_t *used);
/* ESP-Hosted 1.4.6 STA control RPC, same SERIAL envelope as scan. */
enum tab5_sta_action { TAB5_STA_MAC=257, TAB5_STA_CONNECT=282,
 TAB5_STA_DISCONNECT=283, TAB5_STA_CONFIG=284, TAB5_STA_GET_CONFIG=285,
 TAB5_STA_AP_INFO=294, TAB5_STA_STORAGE_FLASH=313,
 TAB5_STA_STORAGE_RAM=0x10000, TAB5_STA_CLEAR_CONFIG=0x10001 };
struct tab5_wifi_credentials { uint8_t ssid[32], password[63]; size_t sn,pn; };
struct tab5_sta_result { int remote; uint8_t mac[6]; struct tab5_scan_ap ap; struct tab5_wifi_credentials credentials; };
int tab5_sta_make_request(enum tab5_sta_action a,uint32_t uid,
 const uint8_t *ssid,size_t sn,const uint8_t *password,size_t pn,
 uint8_t *out,size_t cap,size_t *used);
/* Returns 775/776 for validated STA events, zero for other packets, negative on malformed event. */
int tab5_sta_event(const uint8_t *data,size_t size);
int tab5_sta_parse_response(enum tab5_sta_action a,uint32_t uid,
 const uint8_t *data,size_t size,struct tab5_sta_result *out);
#endif

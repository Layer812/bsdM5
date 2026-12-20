/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 */
#include "hosted_v1.h"
#include <string.h>

static uint16_t rd16(const uint8_t *p)
{
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static void wr16(uint8_t *p, uint16_t value)
{
  p[0]=(uint8_t)value;
  p[1]=(uint8_t)(value >> 8);
}
/* ESP-Hosted 1.4.6: byte-wise unsigned sum with the 2 checksum bytes
 * omitted/zeroed; values wrap to uint16_t. */
static uint16_t sum_without_checksum(const uint8_t *p, size_t n)
{
  uint32_t sum=0;
  size_t i;
  for(i=0;i<n;i++)
    if(i!=6 && i!=7) sum+=p[i];
  return (uint16_t)sum;
}
int tab5_hv1_decode(const uint8_t *wire, size_t available, int verify,
                    struct tab5_hv1_frame *out, size_t *consumed)
{
  uint16_t len, offset;
  unsigned iface;
  size_t total;
  if(!wire || !out || !consumed) return TAB5_HV1_BAD_ARG;
  *consumed=0;
  memset(out,0,sizeof(*out));
  if(available < TAB5_HV1_HEADER_LEN) return TAB5_HV1_TRUNCATED;
  iface=wire[0]&0x0fu;
  len=rd16(wire+2);
  offset=rd16(wire+4);
  if(iface < TAB5_HV1_STA || iface > TAB5_HV1_ETH ||
     offset!=TAB5_HV1_HEADER_LEN || !len ||
     len > TAB5_HV1_PAYLOAD_MAX)
    return TAB5_HV1_INVALID;
  total=(size_t)offset+len;
  if(total>available) return TAB5_HV1_TRUNCATED;
  if(verify && rd16(wire+6)!=sum_without_checksum(wire,total))
    return TAB5_HV1_CHECKSUM;
  out->iface=(uint8_t)iface;
  out->iface_num=(uint8_t)(wire[0]>>4);
  out->flags=wire[1];
  out->payload_len=len;
  out->seq=rd16(wire+8);
  out->throttle=wire[10]&3u;
  out->pkt_type=wire[11];
  out->payload=wire+offset;
  *consumed=total;
  return TAB5_HV1_OK;
}
int tab5_hv1_encode(uint8_t *wire, size_t capacity,
                    const struct tab5_hv1_frame *in, int checksum,
                    size_t *written)
{
  size_t total;
  if(!wire || !in || !written) return TAB5_HV1_BAD_ARG;
  *written=0;
  if(in->iface < TAB5_HV1_STA || in->iface > TAB5_HV1_ETH ||
     in->iface_num > 15 || in->throttle > 3 || !in->payload ||
     !in->payload_len || in->payload_len > TAB5_HV1_PAYLOAD_MAX)
    return TAB5_HV1_INVALID;
  total=TAB5_HV1_HEADER_LEN+in->payload_len;
  if(total>capacity) return TAB5_HV1_TRUNCATED;
  /* Move the payload first: input may overlap the wire output buffer. */
  memmove(wire+TAB5_HV1_HEADER_LEN,in->payload,in->payload_len);
  memset(wire,0,TAB5_HV1_HEADER_LEN);
  wire[0]=(uint8_t)(in->iface | (in->iface_num<<4));
  wire[1]=in->flags;
  wr16(wire+2,in->payload_len);
  wr16(wire+4,TAB5_HV1_HEADER_LEN);
  wr16(wire+8,in->seq);
  wire[10]=in->throttle;
  wire[11]=in->pkt_type;
  if(checksum) wr16(wire+6,sum_without_checksum(wire,total));
  *written=total;
  return TAB5_HV1_OK;
}
int tab5_hv1_parse_c6_init(const struct tab5_hv1_frame *frame,
                           struct tab5_hv1_init *out)
{
  const uint8_t *p;
  size_t n, at;
  if(!frame || !out) return TAB5_HV1_BAD_ARG;
  memset(out,0,sizeof(*out));
  if(frame->iface != TAB5_HV1_PRIV || frame->pkt_type!=TAB5_HV1_PRIV_EVENT ||
     !frame->payload || frame->payload_len<2)
    return TAB5_HV1_INVALID;
  p=frame->payload;
  n=frame->payload_len;
  if(p[0]!=TAB5_HV1_PRIV_INIT || p[1]!=n-2 || n>66)
    return TAB5_HV1_INVALID;
  at=2;
  while(at<n)
  {
    uint8_t tag, size;
    if(n-at<2) return TAB5_HV1_TRUNCATED;
    tag=p[at];size=p[at+1];at+=2;
    if((size_t)size>n-at) return TAB5_HV1_TRUNCATED;
    switch(tag)
    {
    case 0x11: /* ESP_PRIV_CAPABILITY */
      if(size!=1 || out->has_caps) return TAB5_HV1_INVALID;
      out->capabilities=p[at];out->has_caps=1;break;
    case 0x12: /* ESP_PRIV_FIRMWARE_CHIP_ID */
      if(size!=1 || out->has_chip) return TAB5_HV1_INVALID;
      out->chip_id=p[at];out->has_chip=1;break;
    case 0x14: /* ESP_PRIV_RX_Q_SIZE */
      if(size!=1 || out->has_rx_queue) return TAB5_HV1_INVALID;
      out->rx_queue=p[at];out->has_rx_queue=1;break;
    case 0x15: /* ESP_PRIV_TX_Q_SIZE */
      if(size!=1 || out->has_tx_queue) return TAB5_HV1_INVALID;
      out->tx_queue=p[at];out->has_tx_queue=1;break;
    case 0x16: /* ESP_PRIV_CAP_EXT */
      if(size!=4 || out->has_ext_caps) return TAB5_HV1_INVALID;
      out->ext_capabilities=(uint32_t)p[at] |
        ((uint32_t)p[at+1]<<8) | ((uint32_t)p[at+2]<<16) |
        ((uint32_t)p[at+3]<<24);
      out->has_ext_caps=1;break;
    default:
      /* Unknown TLV: bounded and safely skipped. */
      break;
    }
    at+=size;
  }
  if(!out->has_chip || out->chip_id!=TAB5_HV1_C6_CHIP_ID ||
     !out->has_caps || !(out->capabilities&TAB5_HV1_CAP_SDIO))
    return TAB5_HV1_UNSUPPORTED_PEER;
  return TAB5_HV1_OK;
}

/*
 * Copyright (c) 2026, Professor Menachem Moshelion,
 * Field4D Research Framework, The Hebrew University of Jerusalem, Israel
 * All rights reserved. Same licence as ber.c (see LICENSE).
 */
/**
 * \file
 *         Decoder for the packed IMF4D SP-v2 payload (packing A).
 *         See ber-packed.h and README.md for the wire format.
 */
#include "ber-packed.h"

#include <stdio.h>
#include <string.h>

/*---------------------------------------------------------------------------*/
static uint32_t
rd_u16(const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}
static int32_t
rd_s16(const uint8_t *p)
{
  return (int32_t)(int16_t)(uint16_t)rd_u16(p);
}
static uint32_t
rd_u24(const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}
static int32_t
rd_s24(const uint8_t *p)
{
  uint32_t v = rd_u24(p);
  if(v & 0x800000UL) {
    v |= 0xFF000000UL;
  }
  return (int32_t)v;
}
/*---------------------------------------------------------------------------*/
int
ber_packed_base_len(uint8_t layout)
{
  switch(layout) {
  case BER_PACKED_LAYOUT_SET1:
    return BER_PACKED_SET1_BASE_LEN;
  case BER_PACKED_LAYOUT_SET2:
  case BER_PACKED_LAYOUT_SET2_NOACCEL:
    return BER_PACKED_SET2_BASE_LEN;
  default:
    return 0;
  }
}
/*---------------------------------------------------------------------------*/
int32_t
ber_packed_opt_centilux(uint16_t word)
{
  return (int32_t)((uint32_t)(word & 0x0FFFu) << (word >> 12));
}
/*---------------------------------------------------------------------------*/
int
ber_packed_decode(const uint8_t *buf, uint16_t len, struct ber_packed_rec *out)
{
  uint8_t header, layout;
  int tail, base_len, i;
  const uint8_t *p;

  memset(out, 0, sizeof(*out));
  if(buf == NULL || len < 1) {
    return BER_PACKED_E_LENGTH;
  }
  header = buf[0];
  layout = (uint8_t)(header >> 4);
  tail = (header & BER_PACKED_HDR_TAIL) ? 1 : 0;

  /* 1. the layout, 2. the length it implies, 3. the flags */
  base_len = ber_packed_base_len(layout);
  if(base_len == 0) {
    return BER_PACKED_E_LAYOUT;
  }
  if(len != (uint16_t)(base_len + BER_PACKED_TAIL_LEN * tail)) {
    return BER_PACKED_E_LENGTH;
  }
  if(!tail && (header & BER_PACKED_HDR_FAIL_MASK)) {
    return BER_PACKED_E_FLAGS;
  }

  p = buf + 1;
  /* 0-3: BMP390 U18 pressure (uint24), temperature (int16), U19 the same */
  out->base[0] = (int)rd_u24(p);
  p += 3;
  out->base[1] = (int)rd_s16(p);
  p += 2;
  out->base[2] = (int)rd_u24(p);
  p += 3;
  out->base[3] = (int)rd_s16(p);
  p += 2;
  /* 4-9: HDC2010 U13, U16, U17 temperature and humidity (int16 each) */
  for(i = 4; i <= 9; i++) {
    out->base[i] = (int)rd_s16(p);
    p += 2;
  }
  /* 10-14: OPT3001 U1 to U5, the 16-bit exponent and mantissa word */
  for(i = 10; i <= 14; i++) {
    out->base[i] = (int)ber_packed_opt_centilux((uint16_t)rd_u16(p));
    p += 2;
  }
  /* 15-16: ZTP-315 ambient, object (int24 each) */
  out->base[15] = (int)rd_s24(p);
  p += 3;
  out->base[16] = (int)rd_s24(p);
  p += 3;
  /* 17: batmon mV (int16), 18: package_number (uint24) */
  out->base[17] = (int)rd_s16(p);
  p += 2;
  out->base[18] = (int)rd_u24(p);
  p += 3;
  /* here p == buf + 44 */

  if(layout == BER_PACKED_LAYOUT_SET2 || layout == BER_PACKED_LAYOUT_SET2_NOACCEL) {
    if(layout == BER_PACKED_LAYOUT_SET2) {
      out->has_accel = 1;
      for(i = 0; i < BER_PACKED_ACCEL_AXES; i++) {
        out->accel[i] = (int)rd_s16(p + 2 * i);
      }
    }
    p += 2 * BER_PACKED_ACCEL_AXES;
  }

  if(tail) {
    /* the tail starts at base_len(layout), not at a fixed offset */
    p = buf + base_len;
    out->has_tail = 1;
    out->co2 = (header & BER_PACKED_HDR_CO2_FAIL) ? BER_PACKED_CO2_FAILED : (int)rd_u16(p);
    out->airflow = (header & BER_PACKED_HDR_AIR_FAIL) ? BER_PACKED_AIR_FAILED : (int)rd_u16(p + 2);
    out->vbat = (header & BER_PACKED_HDR_VBAT_FAIL) ? BER_PACKED_VBAT_FAILED : (int)rd_u16(p + 4);
  }
  out->header = header;
  out->layout = layout;
  return BER_PACKED_OK;
}
/*---------------------------------------------------------------------------*/
const char *
ber_packed_strerror(int rc)
{
  switch(rc) {
  case BER_PACKED_OK:
    return "ok";
  case BER_PACKED_E_LAYOUT:
    return "reserved layout";
  case BER_PACKED_E_LENGTH:
    return "length does not match the header";
  case BER_PACKED_E_FLAGS:
    return "failure flag set without the tail";
  default:
    return "unknown error";
  }
}
/*---------------------------------------------------------------------------*/
int
ber_fmt_fixed(char *out, size_t cap, int32_t value, unsigned decimals)
{
  static const uint32_t pow10[] = {
    1UL, 10UL, 100UL, 1000UL, 10000UL, 100000UL, 1000000UL, 10000000UL,
    100000000UL, 1000000000UL
  };
  /* the magnitude through int64, so INT32_MIN is safe */
  int64_t v = (int64_t)value;
  uint32_t mag = (uint32_t)(v < 0 ? -v : v);
  if(decimals > 9) {
    decimals = 9;
  }
  if(decimals == 0) {
    return snprintf(out, cap, "%s%lu", value < 0 ? "-" : "",
                    (unsigned long)mag);
  }
  return snprintf(out, cap, "%s%lu.%0*lu", value < 0 ? "-" : "",
                  (unsigned long)(mag / pow10[decimals]), (int)decimals,
                  (unsigned long)(mag % pow10[decimals]));
}
/*---------------------------------------------------------------------------*/

/*
 * Copyright (c) 2026, Professor Menachem Moshelion,
 * Field4D Research Framework, The Hebrew University of Jerusalem, Israel
 * All rights reserved. Same licence as ber.c (see LICENSE).
 */
/**
 * \file
 *         Decoder for the packed IMF4D SP-v2 payload (packing A).
 *
 *         Pure C99, no Contiki include, so the host test in test/ compiles
 *         the very file the BER builds.
 *
 *         Wire format (all multi-byte fields little-endian):
 *           byte 0       header: bits 7-4 layout, bit 0 T (tail present),
 *                        bit 1 CO2 failed, bit 2 airflow failed,
 *                        bit 3 VBAT failed (bits 1-3 only with T = 1)
 *           layout 1     set 1, 44 bytes, 50 with the tail
 *           layout 2     set 2 (IIS3DHHC x, y, z after the base), 50 bytes,
 *                        56 with the tail
 *           layout 3     set 2 with the accelerometer read failed: as
 *                        layout 2, its 6 accelerometer bytes are ignored
 *           layouts 0 and 4 to 15 are reserved and rejected.
 *         The full tables are in README.md.
 */
#ifndef BER_PACKED_H_
#define BER_PACKED_H_

#include <stddef.h>
#include <stdint.h>

#define BER_PACKED_BASE_FIELDS 19 /* PayloadBaseBuffer, struct order */
#define BER_PACKED_ACCEL_AXES  3
#define BER_PACKED_TAIL_LEN    6

#define BER_PACKED_LAYOUT_SET1         1
#define BER_PACKED_LAYOUT_SET2         2
#define BER_PACKED_LAYOUT_SET2_NOACCEL 3

#define BER_PACKED_SET1_BASE_LEN 44
#define BER_PACKED_SET2_BASE_LEN 50

#define BER_PACKED_HDR_TAIL      0x01
#define BER_PACKED_HDR_CO2_FAIL  0x02
#define BER_PACKED_HDR_AIR_FAIL  0x04
#define BER_PACKED_HDR_VBAT_FAIL 0x08
#define BER_PACKED_HDR_FAIL_MASK 0x0E

/* The failure values the tail flags restore, as the SP sends them today
 * in its 16-byte advanced payload (printed by ber.c case 16). */
#define BER_PACKED_CO2_FAILED  (-1)
#define BER_PACKED_AIR_FAILED  (-100)
#define BER_PACKED_VBAT_FAILED (-1)

#define BER_PACKED_OK       0
#define BER_PACKED_E_LAYOUT 1 /* layout 0 or 4 to 15 */
#define BER_PACKED_E_LENGTH 2 /* length is not the one the header implies */
#define BER_PACKED_E_FLAGS  3 /* a failure flag set with T = 0 */

struct ber_packed_rec {
  uint8_t header;
  uint8_t layout;
  int base[BER_PACKED_BASE_FIELDS]; /* the 19 ints, as case 76 receives them */
  int has_accel;                    /* 1 for layout 2 only */
  int accel[BER_PACKED_ACCEL_AXES]; /* IIS3DHHC raw words, 0.076 mg/digit */
  int has_tail;
  int co2;                          /* ppm, or -1 */
  int airflow;                      /* F662 word, or -100 */
  int vbat;                         /* mV, or -1 */
};

/* Base length of a layout, without the tail; 0 for a reserved layout. */
int ber_packed_base_len(uint8_t layout);

/* Decode one packed frame. Returns BER_PACKED_OK or an error code; on an
 * error *out is left zeroed and nothing may be printed as JSON. */
int ber_packed_decode(const uint8_t *buf, uint16_t len, struct ber_packed_rec *out);

/* OPT3001 word (exponent in bits 15-12, mantissa in 11-0) to centilux. */
int32_t ber_packed_opt_centilux(uint16_t word);

/* A short name for an error code, for the BER's log line. */
const char *ber_packed_strerror(int rc);

/* Sign-correct fixed-point formatter: value / 10^decimals with exactly
 * `decimals` digits after the point, e.g. (-50, 2) gives "-0.50" and
 * (-76, 3) gives "-0.076". Returns snprintf's count. */
int ber_fmt_fixed(char *out, size_t cap, int32_t value, unsigned decimals);

#endif /* BER_PACKED_H_ */

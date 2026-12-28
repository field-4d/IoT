/*
 * test_packed: the host test of the packed decoder (packing A, plan T2).
 *
 *   test_packed                 run every check; rc 0 only if all pass
 *   test_packed --plant N1|N2|N3  the same checks with a planted fault; must fail
 *   test_packed --emit-legacy   print the legacy frames (vectors/legacy.txt)
 *   test_packed --emit-packed   print the packed frames (vectors/packed.txt)
 *   test_packed --emit-sign     print the frost-sign frames (vectors/sign.txt)
 *
 * It links this branch's ber.c through harness.c (stub Contiki headers), so
 * the JSON it checks is printed by the BER's own udp_rx_callback.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../ber-packed.h"
#include "harness.h"
#include "pack_host.h"

/*---------------------------------------------------------------------------*/
/* Base vectors, 19 ints in PayloadBaseBuffer order (index 15 ZTP ambient,
 * 16 ZTP object). hit1 and hit2 are RECORDED: field-4d/imf4d e1cae636,
 * docs/bench/run-2026-12-26-main-bench/reads/decode-read-1.txt:5 and :7.
 * The others are the edges of the plan's section 2.3 and ztp-range-1.txt. */
#define NBASE 9
static const char *base_name[NBASE] = {
  "hit1", "hit2", "min", "max", "fail", "open", "opt", "neg", "zero"
};
static const int base_vec[NBASE][19] = {
  /* hit1 */ { 9995385, 2091, 9995680, 2188, 2157, 5867, 2338, 5338, 2231, 5684,
               1220, 1156, 1172, 1186, 1218, 10140, 10529, 3292, 1 },
  /* hit2 */ { 9995283, 2091, 9995736, 2193, 2153, 5861, 2339, 5327, 2235, 5668,
               1236, 1218, 1188, 1202, 1227, 10081, 10492, 3292, 2 },
  /* min: pressure and temperature clamps, HDC floor, OPT 0, ZTP ambient
   * -64184 and object -6582 (ztp-range-1.txt), batmon -4, package 1 */
  /* min */  { 3000000, -4000, 3000000, -4000, -4000, 0, -4000, 0, -4000, 0,
               0, 0, 0, 0, 0, -64184, -6582, -4, 1 },
  /* max: OPT 4095 << 15, ZTP ambient 15763 and object 51495, batmon 7996,
   * package 2^24 - 1 */
  /* max */  { 12500000, 8500, 12500000, 8500, 12499, 9999, 12499, 9999, 12499, 9999,
               134184960, 134184960, 134184960, 134184960, 134184960, 15763, 51495, 7996, 16777215 },
  /* fail: the SP's 999 in every checked field, batmon -4 (no check) */
  /* fail */ { 999, 999, 999, 999, 999, 999, 999, 999, 999, 999,
               999, 999, 999, 999, 999, 999, 999, -4, 3 },
  /* open: the ZTP thermistor open, ambient -39608 */
  /* open */ { 9995385, 2091, 9995680, 2188, 2157, 5867, 2338, 5338, 2231, 5684,
               1220, 1156, 1172, 1186, 1218, -39608, 10529, 3292, 4 },
  /* opt: OPT3001 words of several exponents */
  /* opt */  { 9995385, 2091, 9995680, 2188, 2157, 5867, 2338, 5338, 2231, 5684,
               4095, 4096, 8190, 262144, 2048 << 14, 10140, 10529, 3292, 5 },
  /* neg: -1 and other negatives through every signed width (int16, int24) */
  /* neg */  { 3000000, -1, 3000000, -50, -99, 1, -100, 2, -3999, 9999,
               999, 999, 999, 999, 999, -100, -32769, -1, 6 },
  /* zero */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

/* Tails {co2, airflow, vbat}: plan T2 (c): CO2 0 / 5000 / 65535 / -1,
 * airflow 0 / 65535 / -100, VBAT 0 / 9890 / -1. */
#define NTAIL 7
static const int tail_vec[NTAIL][3] = {
  { 0, 0, 0 }, { 5000, 1234, 3300 }, { 65535, 65535, 9890 }, { -1, -100, -1 },
  { -1, 2500, 3100 }, { 420, -100, 3000 }, { 420, 2500, -1 }
};

/* IIS3DHHC raw words: zero; about +1 g, -1 g and one digit; the int16 ends */
#define NACC 3
static const int acc_vec[NACC][3] = {
  { 0, 0, 0 }, { 13158, -13158, 1 }, { 32767, -32768, -1 }
};

/*---------------------------------------------------------------------------*/
struct pk {
  const char *id;
  int layout, b, a, t; /* a, t: -1 for none */
  int header;          /* -1: as packed; else the header byte written over it */
  int trunc;           /* 0: as packed; else the frame cut to this length */
  int rc;              /* the decoder's expected answer */
};
static const struct pk pk_list[] = {
  /* layout 1, 44 B */
  { "p44-hit1", 1, 0, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-hit2", 1, 1, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-min", 1, 2, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-max", 1, 3, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-fail", 1, 4, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-open", 1, 5, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-opt", 1, 6, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-neg", 1, 7, -1, -1, -1, 0, BER_PACKED_OK },
  { "p44-zero", 1, 8, -1, -1, -1, 0, BER_PACKED_OK },
  /* layout 1 + tail, 50 B */
  { "p50t-hit1-t1", 1, 0, -1, 1, -1, 0, BER_PACKED_OK },
  { "p50t-hit1-t3", 1, 0, -1, 3, -1, 0, BER_PACKED_OK },
  { "p50t-hit2-t2", 1, 1, -1, 2, -1, 0, BER_PACKED_OK },
  { "p50t-min-t0", 1, 2, -1, 0, -1, 0, BER_PACKED_OK },
  { "p50t-max-t4", 1, 3, -1, 4, -1, 0, BER_PACKED_OK },
  { "p50t-fail-t5", 1, 4, -1, 5, -1, 0, BER_PACKED_OK },
  { "p50t-neg-t6", 1, 7, -1, 6, -1, 0, BER_PACKED_OK },
  /* layout 2 base, 50 B, and layout 3 (accelerometer failed) */
  { "p50a-hit1-a1", 2, 0, 1, -1, -1, 0, BER_PACKED_OK },
  { "p50a-max-a2", 2, 3, 2, -1, -1, 0, BER_PACKED_OK },
  { "p50a-min-a0", 2, 2, 0, -1, -1, 0, BER_PACKED_OK },
  { "p50n-hit1", 3, 0, -1, -1, -1, 0, BER_PACKED_OK },
  /* layout 2 or 3 + tail, 56 B */
  { "p56-hit1-a1-t1", 2, 0, 1, 1, -1, 0, BER_PACKED_OK },
  { "p56-max-a2-t3", 2, 3, 2, 3, -1, 0, BER_PACKED_OK },
  { "p56-neg-a2-t2", 2, 7, 2, 2, -1, 0, BER_PACKED_OK },
  { "p56n-hit2-t2", 3, 1, -1, 2, -1, 0, BER_PACKED_OK },
  /* rejected: a wrong length for the header */
  { "r44-l1-T1", 1, 0, -1, -1, 0x11, 0, BER_PACKED_E_LENGTH },
  { "r50-l1-T0", 1, 0, -1, 1, 0x10, 0, BER_PACKED_E_LENGTH },
  { "r44-l3", 1, 0, -1, -1, 0x30, 0, BER_PACKED_E_LENGTH },
  { "r56-l1-T1", 2, 0, 1, 1, 0x11, 0, BER_PACKED_E_LENGTH },
  /* rejected: reserved layouts */
  { "r44-l0", 1, 0, -1, -1, 0x00, 0, BER_PACKED_E_LAYOUT },
  { "r50-l4", 1, 0, -1, 1, 0x41, 0, BER_PACKED_E_LAYOUT },
  { "r50-l15", 1, 0, -1, 1, 0xF1, 0, BER_PACKED_E_LAYOUT },
  { "r56-l0", 2, 0, 1, 1, 0x01, 0, BER_PACKED_E_LAYOUT },
  /* rejected: failure flags set with T = 0 */
  { "r44-flag-co2-T0", 1, 0, -1, -1, 0x12, 0, BER_PACKED_E_FLAGS },
  { "r44-flags-all-T0", 1, 0, -1, -1, 0x1E, 0, BER_PACKED_E_FLAGS },
  { "r50-l2-flag-vbat-T0", 2, 0, 1, -1, 0x28, 0, BER_PACKED_E_FLAGS },
  /* rejected: truncated frames */
  { "r50-trunc-of-56", 2, 0, 1, 1, -1, 50, BER_PACKED_E_LENGTH },
  { "r44-trunc-of-50", 1, 0, -1, 1, -1, 44, BER_PACKED_E_LENGTH },
};
#define NPK ((int)(sizeof(pk_list) / sizeof(pk_list[0])))

/*---------------------------------------------------------------------------*/
static int failures;
static int checks;

static void
check(int ok, const char *what, const char *id)
{
  checks++;
  if(!ok) {
    failures++;
    printf("FAIL %s %s\n", what, id);
  }
}

static void
print_hex(const char *id, const uint8_t *b, size_t n)
{
  size_t i;
  printf("%s ", id);
  for(i = 0; i < n; i++) {
    printf("%02x", b[i]);
  }
  printf("\n");
}

static size_t
build_pk(const struct pk *e, uint8_t *buf, size_t cap)
{
  size_t n = host_pack(buf, cap, e->layout, base_vec[e->b],
                       e->a >= 0 ? acc_vec[e->a] : NULL,
                       e->t >= 0 ? tail_vec[e->t] : NULL);
  if(e->header >= 0) {
    buf[0] = (uint8_t)e->header;
  }
  if(e->trunc > 0) {
    n = (size_t)e->trunc;
  }
  return n;
}

static size_t
le32(uint8_t *p, int v)
{
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
  p[2] = (uint8_t)((v >> 16) & 0xFF);
  p[3] = (uint8_t)((v >> 24) & 0xFF);
  return 4;
}

static size_t
build_76(int b, uint8_t *buf)
{
  size_t n = 0;
  int i;
  for(i = 0; i < 19; i++) {
    n += le32(buf + n, base_vec[b][i]);
  }
  return n;
}

static size_t
build_16(int t, int pkg, uint8_t *buf)
{
  size_t n = 0;
  n += le32(buf + n, tail_vec[t][0]);
  n += le32(buf + n, tail_vec[t][1]);
  n += le32(buf + n, pkg);
  n += le32(buf + n, tail_vec[t][2]);
  return n;
}

static void
emit_legacy(void)
{
  uint8_t buf[128];
  char id[64];
  size_t n;
  int i;
  static const int case68[17] = { 12, 34, 3, 3012, 1013, 25, 21, 50, 22, 10,
                                  58, 30, 0, 0, 0, 0, 77 };
  static const uint8_t energest[32] = { 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0,
                                        0, 0, 5, 0, 0, 0, 6, 0, 0, 0, 0, 60, 0, 0, 0, 9 };

  printf("# legacy frames, emitted by test_packed --emit-legacy; little-endian int32 per int\n");
  buf[0] = 0x01;
  buf[1] = 0x02;
  print_hex("l2-ping", buf, 2);
  n = 0;
  n += le32(buf + n, 412);
  n += le32(buf + n, 1234);
  n += le32(buf + n, 9);
  print_hex("l12-a", buf, n);
  for(i = 0; i < NTAIL; i++) {
    snprintf(id, sizeof(id), "l16-t%d", i);
    n = build_16(i, 100 + i, buf);
    print_hex(id, buf, n);
  }
  print_hex("l32-energest", energest, 32);
  memset(buf, 0, 43);
  print_hex("l43-unexpected", buf, 43);
  n = 0;
  for(i = 0; i < 17; i++) {
    n += le32(buf + n, case68[i]);
  }
  print_hex("l68-a", buf, n);
  for(i = 0; i < NBASE; i++) {
    snprintf(id, sizeof(id), "l76-%s", base_name[i]);
    n = build_76(i, buf);
    print_hex(id, buf, n);
  }
}

/* The frost-sign vector (PR 2b): -1, -50, -99, 0, 50, 12345, -12345 in the
 * 2-decimal fields, -50 and -1 in the ZTP; test/sign_check.sh holds the
 * expected strings. */
static const int sign_vec[19] = {
  9995385, -1, 9995680, -50, -99, 0, 50, 12345, -12345, 5684,
  1220, 1156, 1172, 1186, 1218, -50, -1, 3292, 8
};

static void
emit_sign(void)
{
  uint8_t buf[128];
  size_t n = 0;
  int i;
  printf("# frost-sign frames, emitted by test_packed --emit-sign\n");
  for(i = 0; i < 19; i++) {
    n += le32(buf + n, sign_vec[i]);
  }
  print_hex("l76-sign", buf, n);
  n = host_pack(buf, sizeof(buf), 1, sign_vec, NULL, NULL);
  print_hex("p44-sign", buf, n);
  n = host_pack(buf, sizeof(buf), 2, sign_vec, acc_vec[2], tail_vec[1]);
  print_hex("p56-sign-a2-t1", buf, n);
}

static void
emit_packed(void)
{
  uint8_t buf[128];
  int i;
  printf("# packed frames, emitted by test_packed --emit-packed (host packer, pack_host.c)\n");
  for(i = 0; i < NPK; i++) {
    size_t n = build_pk(&pk_list[i], buf, sizeof(buf));
    print_hex(pk_list[i].id, buf, n);
  }
}

/*---------------------------------------------------------------------------*/
/* Planted decoders for the negative controls */
static int
decode_length_only(const uint8_t *buf, uint16_t len, struct ber_packed_rec *out)
{
  /* N2: the layout guessed from the length alone: 44 set 1, 50 set 1 + tail,
   * 56 set 2 + tail */
  uint8_t copy[64];
  if(len > sizeof(copy) || len < 1) {
    return ber_packed_decode(buf, len, out);
  }
  memcpy(copy, buf, len);
  if(len == 44) {
    copy[0] = 0x10;
  } else if(len == 50) {
    copy[0] = (uint8_t)(0x11 | (buf[0] & 0x0E));
  } else if(len == 56) {
    copy[0] = (uint8_t)(0x21 | (buf[0] & 0x0E));
  }
  return ber_packed_decode(copy, len, out);
}

static int
decode_no_checks(const uint8_t *buf, uint16_t len, struct ber_packed_rec *out)
{
  /* N3: a decoder that never rejects: any layout taken as set 1 or 2, the tail
   * bit and flags made to fit the length */
  uint8_t copy[64];
  uint8_t layout;
  int base;
  if(len > sizeof(copy) || len < 1) {
    return ber_packed_decode(buf, len, out);
  }
  memcpy(copy, buf, len);
  layout = (uint8_t)(buf[0] >> 4);
  if(ber_packed_base_len(layout) == 0) {
    layout = 1;
  }
  if(len < ber_packed_base_len(layout)) {
    layout = 1;
  }
  base = ber_packed_base_len(layout);
  if(len - base == 6) {
    copy[0] = (uint8_t)((layout << 4) | 0x01 | (buf[0] & 0x0E));
  } else {
    copy[0] = (uint8_t)(layout << 4);
  }
  if(len != base && len != base + 6) {
    len = (uint16_t)base;
  }
  return ber_packed_decode(copy, len, out);
}

static int (*decode)(const uint8_t *, uint16_t, struct ber_packed_rec *) = ber_packed_decode;

/*---------------------------------------------------------------------------*/
/* JSON helpers over ber.c's captured output */
static char *
json_block(const char *out)
{
  const char *s = strstr(out, "\nJSON_START\n");
  const char *e;
  char *r;
  if(s == NULL) {
    return NULL;
  }
  e = strstr(s, "JSON_END\n");
  if(e == NULL) {
    return NULL;
  }
  e += strlen("JSON_END\n");
  r = malloc((size_t)(e - s) + 1);
  memcpy(r, s, (size_t)(e - s));
  r[e - s] = '\0';
  return r;
}

/* the line of `key` in a JSON block, without its trailing comma */
static void
key_line(const char *block, const char *key, char *dst, size_t cap)
{
  char pat[96];
  const char *s, *e;
  size_t n;
  dst[0] = '\0';
  snprintf(pat, sizeof(pat), "    \"%s\":", key);
  s = strstr(block, pat);
  if(s == NULL) {
    return;
  }
  e = strchr(s, '\n');
  n = (size_t)(e - s);
  if(n > 0 && s[n - 1] == ',') {
    n--;
  }
  if(n >= cap) {
    n = cap - 1;
  }
  memcpy(dst, s, n);
  dst[n] = '\0';
}

static const char *CLOSER = "\n}\nJSON_END\n";

/*---------------------------------------------------------------------------*/
static void
test_literal(void)
{
  /* vectors/literal.txt, by make_literal.py from the plan's tables alone */
  static const char *lit_l1 =
    "107984982b08a085988c086d08eb162209da14b7083416c40484049404a204c2049c2700212900dc0c010000";
  static const char *lit_l1t =
    "117984982b08a085988c086d08eb162209da14b7083416c40484049404a204c2049c2700212900dc0c0100008813d204e40c";
  uint8_t buf[64];
  char hex[160];
  size_t n, i;
  struct ber_packed_rec r;

  n = host_pack(buf, sizeof(buf), 1, base_vec[0], NULL, NULL);
  for(i = 0; i < n; i++) {
    snprintf(hex + 2 * i, 3, "%02x", buf[i]);
  }
  check(n == 44 && strcmp(hex, lit_l1) == 0, "literal: host packer equals the table's bytes", "lit-l1-hit1");
  check(decode(buf, (uint16_t)n, &r) == BER_PACKED_OK && memcmp(r.base, base_vec[0], sizeof(r.base)) == 0
        && !r.has_tail && !r.has_accel, "literal: decodes to hit1", "lit-l1-hit1");

  n = host_pack(buf, sizeof(buf), 1, base_vec[0], NULL, tail_vec[1]);
  for(i = 0; i < n; i++) {
    snprintf(hex + 2 * i, 3, "%02x", buf[i]);
  }
  check(n == 50 && strcmp(hex, lit_l1t) == 0, "literal: host packer equals the table's bytes", "lit-l1t-hit1-t1");
  check(decode(buf, (uint16_t)n, &r) == BER_PACKED_OK && memcmp(r.base, base_vec[0], sizeof(r.base)) == 0
        && r.has_tail && r.co2 == 5000 && r.airflow == 1234 && r.vbat == 3300 && !r.has_accel,
        "literal: decodes to hit1 + t1", "lit-l1t-hit1-t1");
}

static void
test_roundtrip_and_rejects(void)
{
  uint8_t buf[128];
  int i;
  for(i = 0; i < NPK; i++) {
    const struct pk *e = &pk_list[i];
    struct ber_packed_rec r;
    size_t n = build_pk(e, buf, sizeof(buf));
    int rc = decode(buf, (uint16_t)n, &r);
    check(rc == e->rc, "decoder return code", e->id);
    if(e->rc != BER_PACKED_OK || rc != BER_PACKED_OK) {
      continue;
    }
    check(r.layout == e->layout, "layout from the header", e->id);
    check(memcmp(r.base, base_vec[e->b], sizeof(r.base)) == 0, "19 base ints round trip", e->id);
    check(r.has_accel == (e->layout == 2), "accelerometer present only for layout 2", e->id);
    if(e->layout == 2) {
      check(r.accel[0] == acc_vec[e->a][0] && r.accel[1] == acc_vec[e->a][1]
            && r.accel[2] == acc_vec[e->a][2], "accelerometer round trip", e->id);
    }
    check(r.has_tail == (e->t >= 0), "tail present as packed", e->id);
    if(e->t >= 0) {
      check(r.co2 == tail_vec[e->t][0] && r.airflow == tail_vec[e->t][1]
            && r.vbat == tail_vec[e->t][2], "tail round trip (flags restore -1 / -100 / -1)", e->id);
    }
  }
  /* decoder-level only: empty and short frames */
  {
    struct ber_packed_rec r;
    uint8_t b0[44] = { 0x10 };
    check(decode(b0, 0, &r) == BER_PACKED_E_LENGTH, "decoder return code", "len0");
    check(decode(b0, 43, &r) == BER_PACKED_E_LENGTH, "decoder return code", "len43-l1");
    check(decode(b0, 1, &r) == BER_PACKED_E_LENGTH, "decoder return code", "len1-l1");
  }
}

static void
test_json(void)
{
  uint8_t buf[128], b76[80], b16[16];
  int i;
  for(i = 0; i < NPK; i++) {
    const struct pk *e = &pk_list[i];
    size_t n = build_pk(e, buf, sizeof(buf));
    const char *out = ber_feed(buf, (uint16_t)n);
    char *pj;
    if(e->rc != BER_PACKED_OK) {
      /* rejected: one log line, never JSON */
      check(strstr(out, "JSON_START") == NULL, "rejected frame prints no JSON", e->id);
      check(strstr(out, "Packed payload rejected: ") != NULL, "rejected frame is logged", e->id);
      continue;
    }
    pj = json_block(out);
    check(pj != NULL, "packed frame prints one JSON record", e->id);
    if(pj == NULL) {
      continue;
    }
    {
      /* case 76 of the same 19 ints, printed by the same ber.c */
      size_t n76 = build_76(e->b, b76);
      char *j76 = json_block(ber_feed(b76, (uint16_t)n76));
      size_t body = strlen(j76) - strlen(CLOSER);
      char expect[2048];
      size_t x = 0;
      check(strncmp(pj, j76, body) == 0, "the 19-key body equals case 76's, byte for byte", e->id);
      if(e->layout != 2 && e->t < 0) {
        check(strcmp(pj, j76) == 0, "no accelerometer, no tail: the whole record equals case 76's", e->id);
      }
      /* what must follow the body: the accelerometer, the tail, the closer */
      expect[0] = '\0';
      if(e->layout == 2) {
        static const char *ax[3] = { "x", "y", "z" };
        int k;
        for(k = 0; k < 3; k++) {
          /* an independent oracle: double arithmetic, printf's own sign */
          x += (size_t)snprintf(expect + x, sizeof(expect) - x, ",\n    \"iis3dhhc_%s_acceleration\":%.3f",
                                ax[k], acc_vec[e->a][k] * 0.076);
        }
      }
      if(e->t >= 0) {
        /* the tail lines of case 16, printed by the same ber.c, same values */
        size_t n16 = build_16(e->t, 7, b16);
        char *j16 = json_block(ber_feed(b16, (uint16_t)n16));
        char line[128];
        key_line(j16, "co2_ppm", line, sizeof(line));
        x += (size_t)snprintf(expect + x, sizeof(expect) - x, ",\n%s", line);
        key_line(j16, "air_velocity", line, sizeof(line));
        x += (size_t)snprintf(expect + x, sizeof(expect) - x, ",\n%s", line);
        key_line(j16, "vbat_mv", line, sizeof(line));
        x += (size_t)snprintf(expect + x, sizeof(expect) - x, ",\n%s", line);
        free(j16);
      }
      snprintf(expect + x, sizeof(expect) - x, "%s", CLOSER);
      check(strcmp(pj + body, expect) == 0, "accelerometer, tail and closer after the body", e->id);
      if(strcmp(pj + body, expect) != 0) {
        printf("  got:    [%s]\n  expect: [%s]\n", pj + body, expect);
      }
      free(j76);
    }
    free(pj);
  }
}

static void
test_opt_words(void)
{
  unsigned w;
  int bad = 0;
  for(w = 0; w < 65536u; w++) {
    int32_t c = ber_packed_opt_centilux((uint16_t)w);
    uint16_t w2 = host_opt_word((int)c);
    if(ber_packed_opt_centilux(w2) != c) {
      bad++;
    }
  }
  check(bad == 0, "all 65536 OPT3001 words re-encode to the same centilux", "opt-sweep");
  check(ber_packed_opt_centilux(host_opt_word(999)) == 999, "OPT 999 round trip", "opt-999");
  check(ber_packed_opt_centilux(0xFFFF) == 134184960, "OPT largest word is 4095 << 15", "opt-max");
}

static void
test_fmt(void)
{
  static const struct {
    int32_t v;
    unsigned d;
    const char *s;
  } t[] = {
    { 0, 2, "0.00" }, { -1, 2, "-0.01" }, { -50, 2, "-0.50" }, { -99, 2, "-0.99" },
    { 50, 2, "0.50" }, { 12345, 2, "123.45" }, { -12345, 2, "-123.45" },
    { -100, 2, "-1.00" }, { -76, 3, "-0.076" }, { 2490292, 3, "2490.292" },
    { -2490368, 3, "-2490.368" }, { 9995385, 4, "999.5385" }, { 7, 0, "7" },
    { -2147483647 - 1, 2, "-21474836.48" }
  };
  char s[32];
  size_t i;
  for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
    ber_fmt_fixed(s, sizeof(s), t[i].v, t[i].d);
    check(strcmp(s, t[i].s) == 0, "ber_fmt_fixed", t[i].s);
  }
}

int
main(int argc, char **argv)
{
  const char *plant = NULL;
  if(argc == 2 && strcmp(argv[1], "--emit-legacy") == 0) {
    emit_legacy();
    return 0;
  }
  if(argc == 2 && strcmp(argv[1], "--emit-packed") == 0) {
    emit_packed();
    return 0;
  }
  if(argc == 2 && strcmp(argv[1], "--emit-sign") == 0) {
    emit_sign();
    return 0;
  }
  if(argc == 3 && strcmp(argv[1], "--plant") == 0) {
    plant = argv[2];
    if(strcmp(plant, "N1") == 0) {
      plant_int16_ztp = 1;
    } else if(strcmp(plant, "N2") == 0) {
      decode = decode_length_only;
    } else if(strcmp(plant, "N3") == 0) {
      decode = decode_no_checks;
    } else {
      fprintf(stderr, "unknown plant %s\n", plant);
      return 2;
    }
    printf("PLANTED FAULT %s\n", plant);
  } else if(argc != 1) {
    fprintf(stderr, "usage: %s [--plant N1|N2|N3 | --emit-legacy | --emit-packed]\n", argv[0]);
    return 2;
  }
  test_literal();
  test_roundtrip_and_rejects();
  test_json();
  test_opt_words();
  test_fmt();
  printf("%s: %d checks, %d failed\n", failures ? "FAIL" : "PASS", checks, failures);
  return failures ? 1 : 0;
}

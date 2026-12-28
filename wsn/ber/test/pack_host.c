/*
 * Host packer for the test, written to the plan's section 2 tables
 * (ops/research/packing-a-plan-2026-12-28/PACKING-A-PLAN-2026-12-28.md in
 * field-4d/ifrach-moshelion-agentic), independently of ber-packed.c: it
 * stands in for the SP's sp-pack.c until that exists (packing A, PR 3).
 */
#include "pack_host.h"

#include <string.h>

int plant_int16_ztp; /* negative control N1: a packer that keeps the ZTP in int16 */

static uint8_t *
w16(uint8_t *p, int v)
{
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
  return p + 2;
}
static uint8_t *
w24(uint8_t *p, int v)
{
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
  p[2] = (uint8_t)((v >> 16) & 0xFF);
  return p + 3;
}

/* The plan's OPT word: e the smallest exponent with v >> e < 4096,
 * word = (e << 12) | (v >> e) (plan section 2.3; packplan_main opt_word.py). */
uint16_t
host_opt_word(int centilux)
{
  unsigned v = (unsigned)centilux;
  unsigned e = 0;
  while((v >> e) >= 4096u && e < 15u) {
    e++;
  }
  return (uint16_t)((e << 12) | ((v >> e) & 0x0FFFu));
}

static int
ztp_field(int v)
{
  if(plant_int16_ztp) {
    if(v > 32767) {
      v = 32767;
    }
    if(v < -32768) {
      v = -32768;
    }
  }
  return v;
}

size_t
host_pack(uint8_t *out, size_t cap, int layout, const int base[19],
          const int *accel, const int *tail)
{
  uint8_t *p = out;
  uint8_t header = (uint8_t)(layout << 4);
  size_t need = (layout == 1 ? 44u : 50u) + (tail ? 6u : 0u);
  int i;
  if(cap < need) {
    return 0;
  }
  memset(out, 0, need);
  if(tail) {
    header |= 0x01;
    if(tail[0] == -1) {
      header |= 0x02;
    }
    if(tail[1] == -100) {
      header |= 0x04;
    }
    if(tail[2] == -1) {
      header |= 0x08;
    }
  }
  *p++ = header;
  p = w24(p, base[0]);
  p = w16(p, base[1]);
  p = w24(p, base[2]);
  p = w16(p, base[3]);
  for(i = 4; i <= 9; i++) {
    p = w16(p, base[i]);
  }
  for(i = 10; i <= 14; i++) {
    p = w16(p, host_opt_word(base[i]));
  }
  p = w24(p, ztp_field(base[15]));
  p = w24(p, ztp_field(base[16]));
  p = w16(p, base[17]);
  p = w24(p, base[18]);
  if(layout == 2 || layout == 3) {
    for(i = 0; i < 3; i++) {
      p = w16(p, (layout == 2 && accel) ? accel[i] : 0);
    }
  }
  if(tail) {
    p = w16(p, tail[0] == -1 ? 0 : tail[0]);
    p = w16(p, tail[1] == -100 ? 0 : tail[1]);
    p = w16(p, tail[2] == -1 ? 0 : tail[2]);
  }
  return (size_t)(p - out);
}

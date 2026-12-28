/*
 * Host harness: compiles a ber.c (the branch's, or 7fe581df's extracted by
 * the Makefile) against the stub headers in stubs/, and feeds frames to its
 * own udp_rx_callback. Every printf of ber.c is captured into a buffer, so
 * the very code the BER builds is what the test reads.
 *
 * BER_SOURCE is the path of the ber.c to include, set by the Makefile.
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"

static char cap_buf[1 << 16];
static size_t cap_len;

static int
cap_printf(const char *fmt, ...)
{
  va_list ap;
  int n;
  size_t room = sizeof(cap_buf) - cap_len;
  va_start(ap, fmt);
  n = vsnprintf(cap_buf + cap_len, room, fmt, ap);
  va_end(ap);
  if(n < 0) {
    return n;
  }
  if((size_t)n >= room) {
    fprintf(stderr, "harness: capture buffer full\n");
    exit(2);
  }
  cap_len += (size_t)n;
  return n;
}

#define printf cap_printf
#include BER_SOURCE
#undef printf

const char *
ber_feed(const uint8_t *data, uint16_t len)
{
  /* a fixed sender, fd00::212:4b00:1234:5678 */
  static const uip_ipaddr_t sender = { { 0xfd, 0x00, 0, 0, 0, 0, 0, 0,
                                         0x02, 0x12, 0x4b, 0x00, 0x12, 0x34, 0x56, 0x78 } };
  static const uip_ipaddr_t receiver = { { 0xfd, 0x00, 0, 0, 0, 0, 0, 0,
                                           0x02, 0x12, 0x4b, 0x00, 0, 0, 0, 1 } };
  cap_len = 0;
  cap_buf[0] = '\0';
  udp_rx_callback(&udp_conn, &sender, UDP_CLIENT_PORT, &receiver, UDP_SERVER_PORT,
                  data, len);
  return cap_buf;
}

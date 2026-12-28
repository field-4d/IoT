/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_UIP_H_
#define STUB_UIP_H_
#include <stdint.h>
typedef union { uint8_t u8[16]; uint16_t u16[8]; } uip_ipaddr_t;
#endif

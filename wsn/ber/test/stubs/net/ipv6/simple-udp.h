/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_SIMPLE_UDP_H_
#define STUB_SIMPLE_UDP_H_
#include <stdint.h>
#include "net/ipv6/uip.h"
struct simple_udp_connection;
typedef void (*simple_udp_callback)(struct simple_udp_connection *c,
                                    const uip_ipaddr_t *source_addr, uint16_t source_port,
                                    const uip_ipaddr_t *dest_addr, uint16_t dest_port,
                                    const uint8_t *data, uint16_t datalen);
struct simple_udp_connection { simple_udp_callback receive_callback; };
static inline int simple_udp_register(struct simple_udp_connection *c, uint16_t local_port,
                                      uip_ipaddr_t *remote_addr, uint16_t remote_port,
                                      simple_udp_callback receive_callback)
{ (void)local_port; (void)remote_addr; (void)remote_port; c->receive_callback = receive_callback; return 1; }
static inline int simple_udp_sendto(struct simple_udp_connection *c, const void *data, uint16_t datalen,
                                    const uip_ipaddr_t *to)
{ (void)c; (void)data; (void)datalen; (void)to; return 0; }
#endif

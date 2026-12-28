/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_ROUTING_H_
#define STUB_ROUTING_H_
struct stub_routing_driver { int (*root_start)(void); };
static inline int stub_root_start(void) { return 0; }
static const struct stub_routing_driver NETSTACK_ROUTING = { stub_root_start };
#endif

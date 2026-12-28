/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_NETSTACK_H_
#define STUB_NETSTACK_H_
struct stub_mac_driver { int (*on)(void); };
static inline int stub_mac_on(void) { return 0; }
static const struct stub_mac_driver NETSTACK_MAC = { stub_mac_on };
#endif

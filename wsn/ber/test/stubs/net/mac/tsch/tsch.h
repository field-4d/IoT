/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_TSCH_H_
#define STUB_TSCH_H_
static inline void tsch_set_coordinator(int enable) { (void)enable; }
#endif

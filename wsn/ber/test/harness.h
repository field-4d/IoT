#ifndef BER_TEST_HARNESS_H_
#define BER_TEST_HARNESS_H_
#include <stdint.h>

/* Feed one UDP payload to ber.c's udp_rx_callback; returns all it printed. */
const char *ber_feed(const uint8_t *data, uint16_t len);

#endif

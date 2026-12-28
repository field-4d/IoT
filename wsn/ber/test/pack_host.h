#ifndef BER_TEST_PACK_HOST_H_
#define BER_TEST_PACK_HOST_H_
#include <stddef.h>
#include <stdint.h>

extern int plant_int16_ztp;

uint16_t host_opt_word(int centilux);

/* layout 1, 2 or 3; accel: 3 raw words for layout 2 (else ignored);
 * tail: {co2, airflow, vbat} or NULL; -1 / -100 / -1 set the failure flags. */
size_t host_pack(uint8_t *out, size_t cap, int layout, const int base[19],
                 const int *accel, const int *tail);

#endif

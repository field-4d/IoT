/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_CONTIKI_H_
#define STUB_CONTIKI_H_
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "net/ipv6/uip.h"
typedef unsigned char process_event_t;
typedef void *process_data_t;
#define PROCESS(name, strname) static int process_thread_##name(process_event_t ev, process_data_t data)
#define AUTOSTART_PROCESSES(...) extern int stub_autostart_unused
#define PROCESS_THREAD(name, ev, data) static int process_thread_##name(process_event_t ev, process_data_t data)
#define PROCESS_BEGIN() do { (void)ev; (void)data; } while(0)
#define PROCESS_END() return 0
static inline unsigned short random_rand(void) { return 0; }
#endif

/* Host-test stub (wsn/ber/test): just enough of Contiki-NG for ber.c to
 * compile on the host. NOT Contiki: see test/README.md. */
#ifndef STUB_LOG_H_
#define STUB_LOG_H_
#include <stdio.h>
#define LOG_LEVEL_NONE 0
#define LOG_LEVEL_ERR  1
#define LOG_LEVEL_WARN 2
#define LOG_LEVEL_INFO 3
#define LOG_LEVEL_DBG  4
/* Contiki prints "[INFO: <module>] "; the host prefix is fixed and the same for
 * the ref build and the branch build, so the outputs compare byte for byte. */
#define LOG_INFO(...) do { printf("[INFO: %s] ", LOG_MODULE); printf(__VA_ARGS__); } while(0)
#endif

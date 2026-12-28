/*
 * feed: read frames ("<id> <hex bytes>" per line, '#' lines skipped) from a
 * file and print, for each, "=== <id> len=<n>" and what ber.c printed.
 * Built twice: feed_ref (7fe581df's ber.c, for the golden files) and
 * feed_new (this branch's ber.c).
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"

static int
hexval(int c)
{
  if(c >= '0' && c <= '9') {
    return c - '0';
  }
  c = tolower(c);
  if(c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  return -1;
}

int
main(int argc, char **argv)
{
  char line[4096];
  FILE *f;
  if(argc != 2) {
    fprintf(stderr, "usage: %s <frames.txt>\n", argv[0]);
    return 2;
  }
  f = fopen(argv[1], "r");
  if(f == NULL) {
    perror(argv[1]);
    return 2;
  }
  while(fgets(line, sizeof(line), f) != NULL) {
    char id[128];
    uint8_t buf[512];
    unsigned n = 0;
    char *p;
    if(line[0] == '#' || line[0] == '\n') {
      continue;
    }
    if(sscanf(line, "%127s", id) != 1) {
      continue;
    }
    p = line + strlen(id);
    while(*p) {
      int hi, lo;
      while(*p == ' ' || *p == '\t') {
        p++;
      }
      if(*p == '\n' || *p == '\0') {
        break;
      }
      hi = hexval((unsigned char)p[0]);
      lo = hexval((unsigned char)p[1]);
      if(hi < 0 || lo < 0 || n >= sizeof(buf)) {
        fprintf(stderr, "bad hex in frame %s\n", id);
        return 2;
      }
      buf[n++] = (uint8_t)(hi * 16 + lo);
      p += 2;
    }
    printf("=== %s len=%u\n", id, n);
    fputs(ber_feed(buf, (uint16_t)n), stdout);
  }
  fclose(f);
  return 0;
}

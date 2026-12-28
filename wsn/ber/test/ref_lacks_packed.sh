#!/bin/sh
# ref_lacks_packed.sh <feed_ref output of vectors/packed.txt>: the control.
# 7fe581df's BER must print no JSON for any packed frame and must say
# "Unexpected data length received." for each one: it has no case 44, 50, 56.
awk '
  /^=== / { n++ }
  $0 == "JSON_START" { js++ }
  /Unexpected data length received\./ { u++ }
  END { printf "ref: %d packed frames, %d JSON records, %d unexpected-length lines\n", n, js, u; exit (n > 0 && js == 0 && u == n) ? 0 : 1 }
' "$1"

#!/bin/sh
# golden_diff.sh [--ztp-swap] [--sign-fix] <golden> <new>
#
# Compares a feed output of this branch against a 7fe581df golden, line by
# line. With no option the two must be byte-equal. Each option allows ONE
# named change and nothing else:
#   --ztp-swap  a golden line '    "ztp_315_object_temperature":V' may read
#               '    "ztp_315_ambient_temperature":V' (and the reverse), the
#               value V unchanged; and every ZTP line of the golden must
#               have changed so (the swap is complete).
#   --sign-fix  a golden value ':0.NN' (or ':0.NNNN') may read ':-0.NN'.
# Any other difference, or a different line count, fails (rc 1).
ztp=0
sign=0
while [ $# -gt 2 ]; do
  case "$1" in
    --ztp-swap) ztp=1 ;;
    --sign-fix) sign=1 ;;
    *) echo "golden_diff: unknown option $1" >&2; exit 2 ;;
  esac
  shift
done
[ $# -eq 2 ] || { echo "usage: $0 [--ztp-swap] [--sign-fix] <golden> <new>" >&2; exit 2; }
g="$1"
n="$2"
if [ "$ztp" -eq 0 ] && [ "$sign" -eq 0 ]; then
  cmp -s "$g" "$n" && { echo "golden_diff: byte-equal"; exit 0; }
  echo "golden_diff: NOT byte-equal"; diff "$g" "$n" | head -20; exit 1
fi
awk -v ztp="$ztp" -v sign="$sign" '
  NR == FNR { g[FNR] = $0; gl = FNR; next }
  { nl = FNR; nw[FNR] = $0 }
  END {
    if (gl != nl) { printf "golden_diff: line count %d vs %d\n", gl, nl; exit 1 }
    bad = 0; zg = 0; zc = 0; sc = 0
    O = "    \"ztp_315_object_temperature\":"
    A = "    \"ztp_315_ambient_temperature\":"
    for (i = 1; i <= gl; i++) {
      a = g[i]; b = nw[i]
      isz = (index(a, O) == 1 || index(a, A) == 1)
      if (isz) zg++
      if (a == b) continue
      t = a
      if (ztp && isz) {
        if (index(t, O) == 1) t = A substr(t, length(O) + 1)
        else t = O substr(t, length(A) + 1)
        if (t == b) { zc++; continue }
      }
      if (sign) {
        u = t
        if (sub(/":0\./, "\":-0.", u) && u == b) { sc++; if (t != a) zc++; continue }
      }
      printf "golden_diff: line %d not allowed\n  golden: %s\n  new:    %s\n", i, a, b
      bad++
    }
    if (ztp && zc != zg) { printf "golden_diff: %d ZTP lines in the golden, %d swapped\n", zg, zc; bad++ }
    printf "golden_diff: %d lines, %d ZTP name swaps, %d sign fixes, %d not allowed\n", gl, zc, sc, bad
    exit bad ? 1 : 0
  }' "$g" "$n"

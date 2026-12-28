#!/bin/sh
# sign_check.sh <feed output of vectors/sign.txt> [frame ids]: in every named
# frame (default: all), each key below must print exactly the value below.
f="$1"; shift
awk -v ids="$*" '
  BEGIN {
    e["bmp_390_u18_temperature"] = "-0.01"; e["bmp_390_u19_temperature"] = "-0.50"
    e["hdc_2010_u13_temperature"] = "-0.99"; e["hdc_2010_u13_humidity"] = "0.00"
    e["hdc_2010_u16_temperature"] = "0.50"; e["hdc_2010_u16_humidity"] = "123.45"
    e["hdc_2010_u17_temperature"] = "-123.45"
    e["ztp_315_ambient_temperature"] = "-0.50"; e["ztp_315_object_temperature"] = "-0.01"
    n = split(ids, want, " "); for (i = 1; i <= n; i++) w[want[i]] = 1
  }
  /^=== / { cur = $2; if (n == 0 || (cur in w)) { frames++; sel = 1 } else sel = 0; next }
  sel && /^    "[a-z0-9_]+":/ {
    k = $0; sub(/^    "/, "", k); sub(/".*/, "", k)
    v = $0; sub(/^[^:]*:/, "", v); sub(/,$/, "", v)
    if (k in e) { seen[cur, k] = 1; if (v != e[k]) { printf "sign_check: %s %s printed %s, expected %s\n", cur, k, v, e[k]; bad++ } else good++ }
  }
  END {
    printf "sign_check: %d frames, %d values right, %d wrong\n", frames, good, bad
    exit (bad || frames == 0 || good == 0) ? 1 : 0
  }' "$f"

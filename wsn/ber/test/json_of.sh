#!/bin/sh
# json_of.sh <feed output> <frame id>: the JSON_START..JSON_END block that
# ber.c printed for that frame (empty if none).
awk -v id="$2" '
  /^=== / { cur = $2; inj = 0; next }
  cur == id && $0 == "JSON_START" { inj = 1 }
  cur == id && inj { print }
  cur == id && $0 == "JSON_END" { inj = 0 }
' "$1"

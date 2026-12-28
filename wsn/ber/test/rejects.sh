#!/bin/sh
# rejects.sh <feed_new output of vectors/packed.txt>: every frame whose id
# starts with "r" must print the reject log line and no JSON; every other
# frame must print exactly one JSON record.
awk '
  function done() {
    if (cur == "") return
    if (substr(cur, 1, 1) == "r") { nr++; if (js != 0 || rej != 1) { print "rejects: " cur " json=" js " rejected=" rej; bad++ } }
    else { na++; if (js != 1 || rej != 0) { print "rejects: " cur " json=" js " rejected=" rej; bad++ } }
  }
  /^=== / { done(); cur = $2; js = 0; rej = 0; next }
  $0 == "JSON_START" { js++ }
  /Packed payload rejected: / { rej++ }
  END { done(); printf "rejects: %d rejected frames, %d accepted, %d wrong\n", nr, na, bad; exit (bad || nr == 0) ? 1 : 0 }
' "$1"

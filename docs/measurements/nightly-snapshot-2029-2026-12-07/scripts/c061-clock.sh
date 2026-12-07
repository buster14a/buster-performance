#!/bin/bash
# c061-clock.sh LOG: each direct-mode row of a c061 log (benchmark-checker-bindings --pipeline): its input, ns, user
# cycles and cycles per ns, the clock the measured CPU appears to run at if every cycle is the process's own.
set -u
grep -E "^checker-binding-benchmark: source|^pipeline: mode=direct" "$1" | sed -E 's/source=.*\/(sqlite3\.c)/source=\1/' |
    awk '/source=/ { s = $2 }
         /mode=direct/ { match($0, / ns=[0-9]+/); ns = substr($0, RSTART + 4, RLENGTH - 4); match($0, /cycles=[0-9]+/); cy = substr($0, RSTART + 7, RLENGTH - 7); printf "%s ns=%d cycles=%d cycles_per_ns=%.2f\n", s, ns, cy, cy / ns }'

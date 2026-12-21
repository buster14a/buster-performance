#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
RES=$W/res/seq5; rm -rf "$RES"; mkdir -p "$RES/raw" "$W/seq5"
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
OUT=/dev/shm/5723/seq5; mkdir -p "$OUT"
fsync1() { python3 -c 'import os,sys; fd=os.open(sys.argv[1],os.O_RDONLY); os.fsync(fd); os.close(fd)' "$1"; }
for i in 0 1 2 3 4 5 6 7; do
  rm -rf "$W/seq5/ask" "$W/seq5/nop"
  for arm in ask nop; do
    mkdir -p "$W/seq5/$arm"
    cat "$W/bin/askA_$arm" > "$W/seq5/$arm/wf-cc"
    chmod 755 "$W/seq5/$arm/wf-cc"
    fsync1 "$W/seq5/$arm/wf-cc"
    "$W/bin/thpfile" -t -q -a 0 "$W/seq5/$arm/wf-cc" >/dev/null 2>&1 || true; cat "$W/seq5/$arm/wf-cc" > /dev/null
  done
  for step in 1 2 3; do
    for k in 0 1; do
      if [ $(( (i + step + k) % 2 )) = 0 ]; then arm=ask; else arm=nop; fi
      perf stat -a -C 2 -x, -r 1 -e "$EV" -o "$RES/raw/s${step}_${arm}_c${i}.csv" -- \
        "$W/bin/runpin" "$W/seq5/$arm/wf-cc" -c "$W/small/intx.c" -o "$OUT/o.o" >/dev/null 2>&1
    done
  done
done
echo DONE

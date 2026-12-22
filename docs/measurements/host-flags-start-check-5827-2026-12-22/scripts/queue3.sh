#!/usr/bin/env bash
# queue3.sh: the buster-ld cells of run 1 that have no result yet, one lock hold per cell, after queue2b.sh.
cd "$HOME/buster-fast-bench/5827-claude" || exit 1
while [ "$(tail -1 queue2.log)" != done ]; do sleep 2; done
for i in hello sqlite synth raddbg; do for l in 1 4 8 0; do n="ld1_${i}_$l"; grep -q "^$i .*lanes $l " "out/$n.log" 2>/dev/null && continue
  scripts/lock.sh timeout -k 5 110 scripts/ldbench.py $i $l 41 "ld1/${i}_$l.tsv" > "out/$n.log" 2>&1; echo "$(date -u +%T) $n exit $?"; done; done
echo done

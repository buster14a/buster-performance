#!/usr/bin/env bash
# queue2.sh RUN ROUNDS: every buster-ld cell, one lock hold per cell.
cd "$HOME/buster-fast-bench/5827-claude" || exit 1; mkdir -p "ld$1"
while [ "$(tail -1 queue1.log)" != done ] && ! grep -q 'buildld-head exit 0' queue1.log; do sleep 2; done
run() { n="$1"; shift; scripts/lock.sh "$@" > "out/$n.log" 2>&1; s=$?; echo "$(date -u +%T) $n exit $s"; return $s; }
[ -s ldin/raddbg.cmd ] || run ldprep timeout -k 5 170 scripts/ldprep2.sh || exit 1
for i in hello sqlite synth raddbg; do for l in 1 4 8 0; do run "ld$1_${i}_$l" timeout -k 5 110 scripts/ldbench.py $i $l "$2" "ld$1/${i}_$l.tsv"; done; done
echo done

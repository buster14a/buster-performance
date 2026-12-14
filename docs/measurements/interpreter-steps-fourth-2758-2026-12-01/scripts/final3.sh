#!/bin/bash
# Round 2 final (v6): main (base2) against the branch, 00040.c alone and CI's command with timestamps, then the tests.
S=${SCRATCH:?set SCRATCH to a work directory}
cd /home/user/buster
files=$(sed -n "s|^\([0-9][0-9]*\)\$|$S/c-testsuite/tests/single-exec/\1.c|p" tests/c-testsuite/subset.txt)
ts() { # binary label
  local start=$(date +%s.%N)
  (BUSTER_PARALLEL_CPUS=4 /usr/bin/time -f 'wall %e user %U sys %S' $1 test-ssa-source --typed --tier1 $files 2>&1) | while IFS= read -r line; do printf '%.2f %s\n' "$(echo "$(date +%s.%N) - $start" | bc)" "$line"; done > $S/measure3/cmd-$2.txt
  printf 'command %s 00040 %s end %s\n' "$2" "$(grep '00040.c functions' $S/measure3/cmd-$2.txt | cut -d' ' -f1)" "$(tail -1 $S/measure3/cmd-$2.txt)" >> $S/measure3/results.txt
}
for san in asan msan tsan release; do
  rounds=3; [ $san = tsan ] && rounds=2
  for r in $(seq 1 $rounds); do
    for v in base2 r2v6; do
      /usr/bin/time -f "solo $san $v round $r wall %e user %U sys %S" -o $S/measure3/solo-$san-$v-$r.time $S/bin/$v-$san test-ssa-source --typed --tier1 $S/c-testsuite/tests/single-exec/00040.c > $S/measure3/solo-$san-$v-$r.out 2>&1
      cat $S/measure3/solo-$san-$v-$r.time >> $S/measure3/results.txt
      ts $S/bin/$v-$san $san-$v-$r
    done
  done
done
echo timed > $S/measure3/timed.done
for san in msan asan tsan release; do CPUS=2 $S/interp-tests.sh $S/bin/r2v6-$san r2v6-$san > $S/logs/interp-r2v6-$san.txt 2>&1; done
echo done > $S/measure3/final.done

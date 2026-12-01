#!/bin/bash
# measure.sh SANITIZERS...: for each sanitizer label (release, msan, asan, tsan), alternately base and head:
#  - 00040.c alone: wall and CPU (/usr/bin/time), ROUNDS_SOLO rounds;
#  - CI's command on the 220 programs (BUSTER_PARALLEL_CPUS=4): wall and CPU, ROUNDS_CMD rounds, outputs kept.
S=${SCRATCH:?set SCRATCH to a work directory}
cd /home/user/buster
files=$(sed -n "s|^\([0-9][0-9]*\)\$|$S/c-testsuite/tests/single-exec/\1.c|p" tests/c-testsuite/subset.txt)
mkdir -p $S/measure
for san in "$@"; do
  for r in $(seq 1 ${ROUNDS_SOLO:-3}); do
    for v in base head6; do
      /usr/bin/time -f "solo $san $v round $r wall %e user %U sys %S" -o $S/measure/solo-$san-$v-$r.time $S/bin/$v-$san test-ssa-source --typed --tier1 $S/c-testsuite/tests/single-exec/00040.c > $S/measure/solo-$san-$v-$r.out 2>&1
      cat $S/measure/solo-$san-$v-$r.time >> $S/measure/results.txt
    done
  done
  for r in $(seq 1 ${ROUNDS_CMD:-3}); do
    for v in base head6; do
      BUSTER_PARALLEL_CPUS=4 /usr/bin/time -f "command $san $v round $r wall %e user %U sys %S" -o $S/measure/cmd-$san-$v-$r.time $S/bin/$v-$san test-ssa-source --typed --tier1 $files > $S/measure/cmd-$san-$v-$r.out 2>&1
      cat $S/measure/cmd-$san-$v-$r.time >> $S/measure/results.txt
    done
  done
done

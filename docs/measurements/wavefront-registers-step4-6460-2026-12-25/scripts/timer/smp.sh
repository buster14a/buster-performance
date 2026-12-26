#!/bin/bash
# smp.sh NAME TREE DUMP ROUNDS: builds and samples on four cores
S=/tmp/claude-0/s/038137940478/scratchpad/step4; O=/dev/shm/smp-$1; python3 -B $S/rt/sample.py $2 $O; cd $O; read -ra H <<< "$(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags | tr '\0' ' ')"
clang -std=c17 -O3 -g "${H[@]}" -fno-strict-aliasing -w -no-pie -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o build/smp -lm 2>&1 | grep error -A4 | head
for c in 0 1 2 3; do taskset -c $c build/smp $S/../dumps/$3.wfir $4 $O/s.$c & done; wait; (head -n 1 $O/s.0; tail -q -n +2 $O/s.[0-3]) > $O/s.all; python3 $S/rt/lines.py build/smp $O/s.all

#!/bin/bash
# tscmd.sh BINARY LABEL [--first]: CI's c-testsuite comparison with each output line's time; prints 00040.c's and the end's.
S=${SCRATCH:?set SCRATCH to a work directory}
cd /home/user/buster
files=$(sed -n "s|^\([0-9][0-9]*\)\$|$S/c-testsuite/tests/single-exec/\1.c|p" tests/c-testsuite/subset.txt)
first=""
[ "$3" = "--first" ] && first="--first $S/c-testsuite/tests/single-exec/00040.c"
start=$(date +%s.%N)
(BUSTER_PARALLEL_CPUS=4 /usr/bin/time -f 'wall %e user %U sys %S' $1 test-ssa-source --typed --tier1 $first $files 2>&1) | while IFS= read -r line; do printf '%.2f %s\n' "$(echo "$(date +%s.%N) - $start" | bc)" "$line"; done > $S/runs/ts-$2.txt
printf '%s: 00040 at %s, passed=%s, %s\n' "$2" "$(grep '00040.c functions' $S/runs/ts-$2.txt | cut -d' ' -f1)" "$(grep -o 'passed=[0-9]*' $S/runs/ts-$2.txt | tail -1)" "$(tail -1 $S/runs/ts-$2.txt | cut -c1-60)"

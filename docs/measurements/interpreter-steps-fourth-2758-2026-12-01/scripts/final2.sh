#!/bin/bash
# Round 2: build the final code's four variants, check them, then time main (base2) against them on the quiet machine.
S=${SCRATCH:?set SCRATCH to a work directory}
cd /home/user/buster
b() { (BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=$1 ./build.sh --config Release > $S/logs/$2.log 2>&1; echo "build exit $?" >> $S/logs/$2.log); cp -L build/compiler $S/bin/$2; }
b "" r2v5-release
for t in test-interpreter test-ir-interpreter; do $S/bin/r2v5-release $t > $S/logs/r2v5-$t.log 2>&1; echo "$t exit $?" >> $S/logs/r2v5-$t.log; done
$S/bin/r2v5-release -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c > $S/logs/r2v5-selfcheck.log 2>&1; echo "selfcheck exit $?" >> $S/logs/r2v5-selfcheck.log
(BUSTER_HOST_ARCH=vector ./build.sh check-call-graph --config Release > $S/logs/r2v5-call-graph.log 2>&1; echo "call-graph exit $?" >> $S/logs/r2v5-call-graph.log)
b address r2v5-asan
b memory r2v5-msan
b thread r2v5-tsan
echo builds > $S/measure2/builds.done
files=$(sed -n "s|^\([0-9][0-9]*\)\$|$S/c-testsuite/tests/single-exec/\1.c|p" tests/c-testsuite/subset.txt)
first="--first $S/c-testsuite/tests/single-exec/00040.c"
ts() { # binary label [first]
  local start=$(date +%s.%N)
  (BUSTER_PARALLEL_CPUS=4 /usr/bin/time -f 'wall %e user %U sys %S' $1 test-ssa-source --typed --tier1 $3 $files 2>&1) | while IFS= read -r line; do printf '%.2f %s\n' "$(echo "$(date +%s.%N) - $start" | bc)" "$line"; done > $S/measure2/cmd-$2.txt
  printf 'command %s 00040 %s end %s\n' "$2" "$(grep '00040.c functions' $S/measure2/cmd-$2.txt | cut -d' ' -f1)" "$(tail -1 $S/measure2/cmd-$2.txt)" >> $S/measure2/results.txt
}
for san in asan msan tsan release; do
  rounds=3; [ $san = tsan ] && rounds=2
  for r in $(seq 1 $rounds); do
    for v in base2 r2v5; do
      /usr/bin/time -f "solo $san $v round $r wall %e user %U sys %S" -o $S/measure2/solo-$san-$v-$r.time $S/bin/$v-$san test-ssa-source --typed --tier1 $S/c-testsuite/tests/single-exec/00040.c > $S/measure2/solo-$san-$v-$r.out 2>&1
      cat $S/measure2/solo-$san-$v-$r.time >> $S/measure2/results.txt
    done
  done
  for r in $(seq 1 $rounds); do
    ts $S/bin/base2-$san $san-base2-$r ""
    ts $S/bin/r2v5-$san $san-r2v5-first-$r "$first"
    ts $S/bin/r2v5-$san $san-r2v5-nofirst-$r ""
  done
done
for san in release asan msan tsan; do
  for v in base2 r2v5; do $S/forms.sh $S/bin/$v-$san final2-$v-$san $S/c-testsuite/tests/single-exec/00040.c >> $S/measure2/forms.txt; done
done
echo done > $S/measure2/final.done

#!/bin/bash
# #5156: the kept tests on the head; then main's base against the head on the kept benchmarks, Release, 9700X, CPU 2,
# three rounds with the order alternating, every run its own hold of the lock.
set -u
D=~/buster-fast-bench/5156-claude
cd $D
export EXCLUSIVE_OWNER=claude-5156 EXCLUSIVE_TITLE="Delete the C compile path from main (#5156)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5156
X=~/buster-fast-bench/exclusive.sh
snap='{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; }'
$X bash -c "$snap > out/inside-tests.txt; cd $D/head && timeout 900 ./build/compiler parallel --jobs 8 $D/kept.tests" > out/tests-head.log 2>&1
echo "tests head exit $?" >> out/status.txt
run()
{
  local name=$1 arm=$2 round=$3; shift 3
  $X bash -c "$snap > out/inside-$name-$arm-$round.txt; cd $D/$arm && timeout 900 $*" > out/$name-$arm-$round.txt 2>&1
  echo "$name $arm $round exit $?" >> out/status.txt
}
for round in 1 2 3; do
  if [ $((round % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
  for arm in $arms; do
    run assembler $arm $round taskset -c 2 ./build/compiler benchmark-assembler
    run executable $arm $round taskset -c 2 ./build/compiler benchmark-executable
    run foreign-linkers $arm $round taskset -c 2 ./build/compiler benchmark-foreign --linkers
    run link $arm $round ./build/compiler benchmark-link --cpus 2 --no-linker-fork
  done
done
echo measure-done >> out/status.txt

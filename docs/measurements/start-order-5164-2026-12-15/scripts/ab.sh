#!/bin/bash
# #5164: the 9700X's start-order list (new) against the container-traced one (old), at the same revision. Builds new,
# copies both executables with cp (so that their page caches are written alike), then alternates them: 20 rounds of a
# small link and a small assembly under perf stat (page faults, task-clock), and 3 rounds of benchmark-link and
# benchmark-assembler pinned to CPU 2. Each batch or benchmark holds the lock on its own.
set -u
D=~/buster-fast-bench/5156-claude/start-order
cd $D
export EXCLUSIVE_OWNER=claude-5164 EXCLUSIVE_TITLE="Finish #5156's follow-ups (#5164)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5164
X=~/buster-fast-bench/exclusive.sh
cp BusterStartOrder.new.txt new/cmake/BusterStartOrder.txt
$X bash -c "cd $D/new && ./build.sh --config Release" > out/build-new.log 2>&1
echo "build new exit $?" >> out/status.txt
for arm in old new; do rm -f copy-$arm; cp $D/$arm/build/compiler copy-$arm; done
sha256sum copy-old copy-new > out/copies.sha256
snap='{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; }'
$X bash -c "$snap > out/inside-stat.txt; for i in \$(seq 1 20); do if [ \$((i % 2)) -eq 1 ]; then arms='old new'; else arms='new old'; fi; for arm in \$arms; do printf 'link\t%s\t%s\t' \$i \$arm; taskset -c 2 perf stat -x, -e page-faults,task-clock,instructions:u -- $D/copy-\$arm link-foreign $(cat out/link-args.txt) -o $D/ab-\$arm 2>&1 >/dev/null | awk -F, '{printf \"%s\\t\", \$1}'; echo; printf 'assemble\t%s\t%s\t' \$i \$arm; taskset -c 2 perf stat -x, -e page-faults,task-clock,instructions:u -- $D/copy-\$arm assemble -o /dev/shm/ab-\$arm.o $D/f.s 2>&1 >/dev/null | awk -F, '{printf \"%s\\t\", \$1}'; echo; done; done" > out/stat.tsv 2> out/stat.err
echo "stat exit $?" >> out/status.txt
rm -f /dev/shm/ab-old.o /dev/shm/ab-new.o
for round in 1 2 3; do
  if [ $((round % 2)) -eq 1 ]; then arms="old new"; else arms="new old"; fi
  for arm in $arms; do
    $X bash -c "$snap > out/inside-link-$arm-$round.txt; cd $D/$arm && timeout 900 $D/copy-$arm benchmark-link --cpus 2 --no-linker-fork" > out/link-$arm-$round.txt 2>&1
    echo "link $arm $round exit $?" >> out/status.txt
    $X bash -c "$snap > out/inside-assembler-$arm-$round.txt; cd $D/$arm && timeout 900 taskset -c 2 $D/copy-$arm benchmark-assembler" > out/assembler-$arm-$round.txt 2>&1
    echo "assembler $arm $round exit $?" >> out/status.txt
  done
done
echo ab-done >> out/status.txt

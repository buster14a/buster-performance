#!/bin/bash
# ab.sh OUT ROUNDS: compiler-base and compiler-fix's `benchmark-executable --only references`, alternating which goes
# first each round, each process under its own hold of the lock, pinned to CPU 2. Writes OUT/VARIANT-ROUND.txt.
cd ~/buster-fast-bench/4481-claude || exit 1
export EXCLUSIVE_OWNER=claude-4481 EXCLUSIVE_TITLE='plain blocks row modes (#4481)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4481
out=$1; rounds=$2
mkdir -p $out
date -u +%FT%TZ > $out/start
for ((r = 0; r < rounds; r++)); do
    if ((r % 2 == 0)); then order="base ${3:-fix}"; else order="${3:-fix} base"; fi
    for v in $order; do
        ~/buster-fast-bench/exclusive.sh bash -c "{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; } > $out/$v-$r.load; timeout -k 5 120 taskset -c 2 ./compiler-$v benchmark-executable --only references > $out/$v-$r.txt 2>&1; echo \$? > $out/$v-$r.status"
    done
done
date -u +%FT%TZ > $out/end
echo done > $out/done

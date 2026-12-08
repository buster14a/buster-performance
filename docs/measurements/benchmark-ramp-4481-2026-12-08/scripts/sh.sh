#!/bin/bash
# sh.sh: base's and fix2's builds at 0, 16, 32 and 48 bytes of padding before executable_benchmark.c, then OUT gate:
# ROUNDS rounds over the placements, base and fix2 alternating first, each process under its own hold, on CPU 2.
cd ~/buster-fast-bench/4481-claude || exit 1
export EXCLUSIVE_OWNER=claude-4481 EXCLUSIVE_TITLE='plain blocks row modes (#4481)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4481
for v in base fix2; do
    (cd tree-$v && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh shifts --config Release "$PWD/../shift-$v" executable_benchmark.c 0 16 32 48) > shift-$v.log 2>&1 || { echo "failure $v" > sh.status; exit 1; }
done
out=$1; rounds=$2
mkdir -p $out
date -u +%FT%TZ > $out/start
for ((r = 0; r < rounds; r++)); do
    for s in 0 16 32 48; do
        if (((r + s / 16) % 2 == 0)); then order="base fix2"; else order="fix2 base"; fi
        for v in $order; do
            ~/buster-fast-bench/exclusive.sh bash -c "{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; } > $out/$v-$s-$r.load; timeout -k 5 120 taskset -c 2 ./shift-$v/compiler-$s benchmark-executable --only references > $out/$v-$s-$r.txt 2>&1; echo \$? > $out/$v-$s-$r.status"
        done
    done
done
date -u +%FT%TZ > $out/end
echo done > sh.status

#!/usr/bin/bash
# #6101: main (merge base) and this change, buster-wf-opt -O2 on sqlite3.c and shell.c at five code placements, one hold a
# unit and placement.
umask 077
cd "$(dirname "$0")"
sha256sum -c hashes.txt > /dev/null || { echo "bad hashes" > progress.txt; exit 1; }
export EXCLUSIVE_OWNER=claude-6101 EXCLUSIVE_TITLE='Wavefront Opt: ?: with an omitted operand in initializers (#6101), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6116
mkdir -p objects
for x in sqlite3 shell; do
    : > "gate-$x.log"
    for n in 0 16 32 48 1040; do
        export x n
        "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
            cat /proc/loadavg; date +%T
            echo; echo "== $x p$n"
            ./wf_bench --cpu 2 --reps 25 --copies 4 --copy-dir /dev/shm --raw "$x-$n.raw" --pair -- main "./main-$n" -O2 -c -w -I. "$x.c" -o "objects/$x-m.o" ::: head "./head-$n" -O2 -c -w -I. "$x.c" -o "objects/$x-h.o" ::: main-again "./main-$n" -O2 -c -w -I. "$x.c" -o "objects/$x-n.o" || exit 1
            cmp "objects/$x-m.o" "objects/$x-h.o" && echo "objects identical"
            if [ "$n" = 0 ]; then for a in main head; do
                echo; echo "== $x $a counters"
                taskset -c 2 perf stat -r 10 -x, -e instructions:u,branch-misses:u "./$a-0" -O2 -c -w -I. "$x.c" -o "objects/$x-c.o" 2>&1
            done; fi
            date +%T' >> "gate-$x.log" 2>&1
        echo "$x p$n exit $?" >> progress.txt
    done
done
echo done >> progress.txt

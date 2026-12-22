#!/usr/bin/bash
# #6038: main (0ff802a0) and the change (dedf49a3), buster-wf-cc on sqlite3.c and shell.c at the standard eight pads, one hold a unit.
cd "$(dirname "$0")"
sha256sum -c hashes.txt > /dev/null || { echo "bad hashes" > progress.txt; exit 1; }
export EXCLUSIVE_OWNER=claude-6038 EXCLUSIVE_TITLE='Wavefront: vector casts (#6038), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6038
mkdir -p objects
for x in sqlite3 shell; do
    export x
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
        cat /proc/loadavg; date +%T
        for n in 0 528 1056 1584 2112 2640 3168 3696; do
            echo "== $x p$n"
            ./wf_bench --cpu 2 --reps 15 --copies 4 --copy-dir /dev/shm --raw "$x-$n.raw" --pair -- main "./base-cc-p$n" -c -w -I. "$x.c" -o "objects/$x-m.o" ::: head "./head-cc-p$n" -c -w -I. "$x.c" -o "objects/$x-h.o" || exit 1
            cmp "objects/$x-m.o" "objects/$x-h.o" && echo "objects identical"
        done
        for a in base head; do
            echo "== $x $a counters"
            taskset -c 2 perf stat -r 10 -x, -e instructions:u,branch-misses:u,cycles:u "./$a-cc-p0" -c -w -I. "$x.c" -o "objects/$x-c.o" 2>&1
        done
        date +%T; cat /proc/loadavg' > "gate-$x.log" 2>&1
    echo "$x exit $?" >> progress.txt
done

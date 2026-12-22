#!/usr/bin/bash
# #5938, #5939: main (merge base), #5935's head and this change, buster-wf-cc on sqlite3.c and shell.c at five code
# placements, one hold a unit.
umask 077
cd "$(dirname "$0")"
sha256sum -c hashes.txt > /dev/null || { echo "bad hashes" > progress.txt; exit 1; }
export EXCLUSIVE_OWNER=claude-5938 EXCLUSIVE_TITLE='Wavefront: string initializers (#5938, #5939), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5938
mkdir -p objects
for x in sqlite3 shell; do
    export x
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; date +%T
        for n in 0 16 32 48 1040; do
            echo "== $x p$n"
            ./wf_bench --cpu 2 --reps 25 --copies 4 --copy-dir /dev/shm --raw "$x-$n.raw" --pair -- main "./main-$n" -c -w -I. "$x.c" -o "objects/$x-m.o" ::: base "./base-$n" -c -w -I. "$x.c" -o "objects/$x-b.o" ::: head "./head-$n" -c -w -I. "$x.c" -o "objects/$x-h.o" ::: main-again "./main-$n" -c -w -I. "$x.c" -o "objects/$x-n.o" || exit 1
            cmp "objects/$x-m.o" "objects/$x-h.o" && echo "objects identical"
        done
        for a in main base head; do
            echo "== $x $a counters"
            taskset -c 2 perf stat -r 10 -x, -e instructions:u,branch-misses:u "./$a-0" -c -w -I. "$x.c" -o "objects/$x-c.o" 2>&1
        done
        date +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6' > "gate-$x.log" 2>&1
    echo "$x exit $?" >> progress.txt
done

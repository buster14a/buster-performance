#!/usr/bin/bash
# #6111: main (merge base) and this change, buster-wf-opt -O2 on sqlite3.c and shell.c at the eight standard code placements,
# half the placements of one unit a hold.
umask 077
cd "$(dirname "$0")"
sha256sum -c hashes.txt > /dev/null || { echo "bad hashes" > progress.txt; exit 1; }
export EXCLUSIVE_OWNER=claude-6111 EXCLUSIVE_TITLE='Wavefront: ?: without its middle operand, on current main (#6111), buster-wf-opt' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6111
mkdir -p objects
for part in "sqlite3 1 0 528 1056 1584" "shell 1 0 528 1056 1584" "sqlite3 2 2112 2640 3168 3696" "shell 2 2112 2640 3168 3696"; do
    read -r x half pads <<< "$part"
    export x pads
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; date +%T
        for n in $pads; do
            echo "== $x p$n"
            ./wf_bench --cpu 2 --reps 15 --copies 4 --copy-dir /dev/shm --raw "$x-$n.raw" --pair -- main "./base-$n" -O2 -c -w -I. "$x.c" -o "objects/$x-m.o" ::: head "./head-$n" -O2 -c -w -I. "$x.c" -o "objects/$x-h.o" ::: main-again "./base-$n" -O2 -c -w -I. "$x.c" -o "objects/$x-n.o" || exit 1
        done
        for a in base head; do
            echo "== $x $a counters"
            taskset -c 2 perf stat -r 10 -x, -e instructions:u,cycles:u,branch-misses:u "./$a-${pads%% *}" -O2 -c -w -I. "$x.c" -o "objects/$x-c.o" 2>&1
        done
        date +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6' > "gate-$x-$half.log" 2>&1
    echo "$x $half exit $?" >> progress.txt
done
echo done >> progress.txt

#!/usr/bin/bash
# #5912: main against the PR's head, buster-wf-cc on sqlite3.c and shell.c at five code placements, and counts; one hold.
umask 077
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-5912 EXCLUSIVE_TITLE='Wavefront: where a # starts a directive (#5912), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5912
mkdir -p objects
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; date +%T
    for x in sqlite3 shell; do
        for n in 0 16 32 48 1040; do
            echo "== $x p$n"
            ./wf_bench --cpu 2 --reps 25 --copies 5 --copy-dir /dev/shm --raw "$x-$n.raw" --pair -- main "./main-$n" -c -w -I. "$x.c" -o "objects/$x-m.o" ::: head "./head-$n" -c -w -I. "$x.c" -o "objects/$x-h.o" ::: main-again "./main-$n" -c -w -I. "$x.c" -o "objects/$x-n.o" || exit 1
            cmp "objects/$x-m.o" "objects/$x-h.o" && echo "objects identical"
        done
    done
    for x in sqlite3 shell lua/lvm lua/loslib; do
        for a in main head; do
            echo "== $x $a counters"
            taskset -c 2 perf stat -r 10 -x, -e instructions:u,branch-misses:u "./$a-0" -c -w -I. "$x.c" -o "objects/c.o" 2>&1
        done
    done
    date +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6' > gate.log 2>&1
echo "exit $?" > progress.txt

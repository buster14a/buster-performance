#!/usr/bin/bash
# #5894: main against the PR's head, buster-wf-cc on sqlite3.c and shell.c at five code placements, one hold a unit.
umask 022
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-5894 EXCLUSIVE_TITLE='Wavefront: strings left open (#5894), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5894
mkdir -p objects; rm -f progress.txt
for x in sqlite3 shell; do
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 118 /usr/bin/bash -c '
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; date +%T
        for n in 0 16 32 48 1040; do
            echo "== $1 p$n"
            ./wf_bench --cpu 2 --reps 41 --copies 8 --copy-dir /dev/shm --raw "$1-$n.raw" --pair -- main "./main-$n" -c -w -I. "$1.c" -o "objects/$1-m.o" ::: head "./head-$n" -c -w -I. "$1.c" -o "objects/$1-h.o" ::: main-again "./main-$n" -c -w -I. "$1.c" -o "objects/$1-n.o" || exit 1
            cmp "objects/$1-m.o" "objects/$1-h.o" && echo "objects identical"
            for a in main head; do echo "instr $a $(taskset -c 2 perf stat -x, -r 5 -e instructions:u,branch-misses:u ./$a-$n -c -w -I. "$1.c" -o objects/$1-i.o 2>&1 | cut -d, -f1 | tr "\n" " ")"; done
        done
        date +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6' g "$x" > "$x.log" 2>&1
    echo "$x $?" >> progress.txt
done

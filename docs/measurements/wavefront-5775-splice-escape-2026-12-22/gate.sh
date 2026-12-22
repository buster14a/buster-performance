#!/usr/bin/bash
# #5775: main against the PR's head, buster-wf-cc on sqlite3.c and shell.c at five code placements, one hold a unit.
umask 077
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-5775 EXCLUSIVE_TITLE='Wavefront: splices inside escapes (#5775), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5775
mkdir -p objects
for x in sqlite3 shell; do
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 115 /usr/bin/bash -c '
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; date +%T
        for n in 0 16 32 48 1040; do
            echo "== $1 p$n"
            ./wf_bench --cpu 2 --reps 25 --copies 4 --copy-dir /dev/shm --raw "$1-$n.raw" --pair -- main "./main-$n" -c -w -I. "$1.c" -o "objects/$1-m.o" ::: head "./head-$n" -c -w -I. "$1.c" -o "objects/$1-h.o" ::: main-again "./main-$n" -c -w -I. "$1.c" -o "objects/$1-n.o" || exit 1
            cmp "objects/$1-m.o" "objects/$1-h.o" && echo "objects identical"
        done
        date +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6' g "$x" > "$x.log" 2>&1
    echo "$x $?" >> progress.txt
done

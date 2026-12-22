#!/usr/bin/bash
# buster#5893: main against the PR's head, buster-wf-cc on sqlite3.c and shell.c at the guide's eight pads, four pads a hold.
umask 077
cd "$(dirname "$0")"; rm -f progress.txt
export EXCLUSIVE_OWNER=claude-5893 EXCLUSIVE_TITLE='Wavefront: splices in # operands (#5893), 1% gate' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5931
mkdir -p objects
for part in "sqlite3 0 528 1056 1584" "sqlite3 2112 2640 3168 3696" "shell 0 528 1056 1584 2112 2640 3168 3696"; do
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 118 /usr/bin/bash -c '
        x=$1; shift; date +%T; cat /proc/loadavg
        for n in "$@"; do
            echo "== $x p$n"
            ./wf_bench --cpu 2 --reps 25 --copies 4 --copy-dir /dev/shm --raw "$x-$n.raw" --pair -- main "./main-$n" -c -w -I. "$x.c" -o "objects/$x-m.o" ::: head "./head-$n" -c -w -I. "$x.c" -o "objects/$x-h.o" ::: main-again "./main-$n" -c -w -I. "$x.c" -o "objects/$x-n.o" || exit 1
            cmp "objects/$x-m.o" "objects/$x-h.o" && echo "objects identical"
        done; date +%T; cat /proc/loadavg' g $part >> "${part%% *}.log" 2>&1
    echo "$part $?" >> progress.txt
done

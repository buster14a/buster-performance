#!/usr/bin/env bash
# round.sh MODE ROUND, under one hold of the lock: every shift and revision's speedtest1 run, the revisions in turn,
# rotated by round and shift and reversed every other cycle (the two-build Williams design, the earlier record's). MODE warm
# runs each once without recording; MODE time appends a line per run to runs/runs.txt. Each run is pinned to CPU 2 and
# counted by perf stat (task-clock, user cycles and instructions), from a fresh database and temporary directory on
# tmpfs, made and removed outside its count.
set -u
. $(dirname $0)/common.sh
O=$W/runs
mode=$1; r=$2
E=task-clock,cycles:u,instructions:u
T=$(mktemp -d /tmp/claude2553r.XXXXXX)
echo "$(date -u +%FT%TZ) $mode $r start: $(cat /proc/loadavg)" >> $O/busy.txt
k=0
for n in $SHIFTS; do
    if [ $(( (r + k) % 2 )) = 0 ]; then rot="base head"; else rot="head base"; fi
    if [ $(( ((r + k) / 2) % 2 )) = 1 ]; then rot=$(echo $rot | tr ' ' '\n' | tac | tr '\n' ' '); fi
    for t in $rot; do
        rm -f $T/one.txt
        d=$(mktemp -d /dev/shm/st2553r.XXXXXX) && mkdir $d/db $d/tmp
        (cd $d/db && SQLITE_TMPDIR=$d/tmp taskset -c 2 perf stat -x, -e $E -o $T/one.txt $W/exe/st-$t-s$n $STOPTS speedtest1.db > /dev/null 2>&1)
        rc=$?
        rm -rf $d
        [ $mode = time ] && awk -F, -v head="st $n $r $t st" -v rc=$rc 'BEGIN { ORS = ""; print head " status=" rc } /^[0-9]/ { m = $3; sub(/:u$/, "", m); print " " m "=" $1 } END { print "\n" }' $T/one.txt >> $O/runs.txt
    done
    k=$((k + 1))
done
echo "$(date -u +%FT%TZ) $mode $r end: $(cat /proc/loadavg)" >> $O/busy.txt
rm -rf $T

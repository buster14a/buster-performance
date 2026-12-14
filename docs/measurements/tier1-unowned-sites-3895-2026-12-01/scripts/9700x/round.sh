#!/usr/bin/env bash
# round.sh MODE ROUND [FIRST LAST], run under one hold of the lock by time.sh: every Lua run of a round (each order
# from FIRST to LAST, script and revision), as #2553's time.sh orders them: the revisions in turn, rotated by round, order and script, and reversed
# every other cycle. MODE warm runs each once without recording; MODE time appends a line per run to runs/runs.txt.
# Each run is pinned to CPU 2 and counted by perf stat: task-clock, user cycles and instructions, and user L1
# instruction-cache and branch misses (#3894). The busiest processes and the load average go to runs/busy.txt.
set -u
. $(dirname $0)/common.sh
O=$W/runs
mode=$1; r=$2; first=${3:-0}; last=${4:-999}
scripts="calls tables strings arithmetic closures"
E=task-clock,cycles:u,instructions:u,L1-icache-load-misses:u,branch-misses:u
orders=$(awk -v f=$first -v l=$last '$1 >= f && $1 <= l {print $1}' $W/orders.txt)
T=$(mktemp -d /tmp/claude3895.XXXXXX)
busy() { { echo "$(date -u +%FT%TZ) $mode lua $r $1: $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } >> $O/busy.txt; }
rotation() {
    local n=$(echo $REVS | wc -w) list
    list=$(echo $REVS | tr ' ' '\n' | awk -v k=$(( $1 % n )) -v n=$n '{ a[NR - 1] = $0 } END { for (i = 0; i < n; i++) print a[(i + k) % n] }')
    if [ $(( ($1 / n) % 2 )) = 1 ]; then list=$(echo "$list" | tac); fi
    echo $list
}
record() {
    [ $mode = time ] && awk -F, -v head="$1" -v rc=$2 'BEGIN { ORS = ""; print head " status=" rc } /^[0-9]/ { n = $3; sub(/:u$/, "", n); print " " n "=" $1 } END { print "\n" }' $T/one.txt >> $O/runs.txt
}
busy start
for o in $orders; do
    i=0
    for s in $scripts; do
        rot=$(rotation $(( r + o + i )))
        for t in $rot; do
            rm -f $T/one.txt
            (cd $I/lua && taskset -c 2 perf stat -x, -e $E -o $T/one.txt $W/exe/lua-$t-o$o $s.lua > /dev/null 2>&1)
            record "lua $o $r $t $s" $?
        done
        i=$((i + 1))
    done
done
busy end
rm -rf $T

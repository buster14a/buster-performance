#!/bin/bash
# sweep.sh OUT ROUNDS TREE...: sqlite3.c's plain -c by each TREE at each of $PLACEMENTS ($SHIFTS/TREE/compiler-SHIFT),
# in one lock hold: whole processes on CPU 2, one perf stat a run, ROUNDS rounds, the builds (the trees in turn at
# each placement) in an order that turns with the round, after one compile a round that is not counted. Each build's object is hashed first. Writes
# $W/results/OUT/runs.tsv (round, unit, TREE@SHIFT, perf stat's counts), objects.txt and the host's state.
set -uo pipefail
. "$(dirname "$0")/common.sh"
out=$W/results/$1 rounds=$2
shift 2
mkdir -p $out
builds=()
for p in $PLACEMENTS; do for t in "$@"; do builds+=("$t@$p"); done; done
printf '%s\n' "${builds[@]}" > $out/builds.txt
inner()
{
    set -uo pipefail
    mapfile -t builds < $out/builds.txt
    args=(-c $sqlite_flags $SQLITE/sqlite3.c)
    obj=/dev/shm/3743-claude-homes-cost.o
    snapshot before > $out/host.txt
    : > $out/objects.txt
    for b in "${builds[@]}"; do
        cc=$SHIFTS/${b%@*}/compiler-${b#*@}
        $cc "${args[@]}" -o $obj > /dev/null 2> $out/stderr.txt; status=$?
        printf '%s\t%s\t%s\n' "$b" "$status" "$(sha256sum < $obj | cut -c1-16)" >> $out/objects.txt
    done
    events=task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults
    : > $out/runs.tsv
    n=${#builds[@]}
    for r in $(seq 1 $rounds); do
        taskset -c 2 $SHIFTS/${builds[0]%@*}/compiler-${builds[0]#*@} "${args[@]}" -o $obj > /dev/null 2>&1
        for k in $(seq 0 $((n - 1))); do
            b=${builds[$(( (k + r) % n ))]}
            cc=$SHIFTS/${b%@*}/compiler-${b#*@}
            taskset -c 2 perf stat -x, -e $events -o /dev/shm/3743-claude-homes-cost.stat $cc "${args[@]}" -o $obj > /dev/null 2>&1
            printf '%s\t%s\t%s\t%s\n' $r sqlite3 $b "$(grep -v '^#' /dev/shm/3743-claude-homes-cost.stat | awk -F, 'NF > 3 { printf "%s=%s ", $3, $1 }')" >> $out/runs.tsv
        done
    done
    rm -f $obj /dev/shm/3743-claude-homes-cost.stat
    snapshot after >> $out/host.txt
}
export -f inner snapshot
export out rounds SHIFTS SQLITE sqlite_flags
$LOCK timeout -k 15 900 bash -c inner > $out/hold.log 2>&1
echo "exit $?" >> $out/hold.log
"$(dirname "$0")/summary.sh" $out/runs.tsv | tee $out/summary.txt

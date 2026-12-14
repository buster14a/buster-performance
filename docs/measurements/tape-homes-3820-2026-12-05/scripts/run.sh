#!/bin/bash
# run.sh PROGRAM ROUNDS CONFIG...: one lock hold; a warm-up round 0 and ROUNDS rounds of each configuration's build of
# PROGRAM (speedtest1, musl, or a Lua script's name), the order rotating a round, each run on CPU 2 under perf stat
# (outside taskset), through the runner; speedtest1 from a fresh database made outside the time.
set -uo pipefail
. "$(dirname "$0")/common.sh"
program=$1 rounds=$2
shift 2
inner()
{
    snapshot before
    set -- $CONFIGS
    n=$#
    for r in $(seq 0 $rounds); do
        order=
        for i in $(seq 0 $((n - 1))); do
            k=$(( (i + r) % n + 1 ))
            order="$order ${!k}"
        done
        for c in $order; do
            f=$out/$c.$r
            if [ $program = speedtest1 ]; then
                d=$W/rt-$c.$r
                mkdir -p $d/tmp
                echo "$W/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $d/db" > $out/cmd.$c
                (cd $d && TMPDIR=$d/tmp SQLITE_TMPDIR=$d/tmp perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $RUNLIST $out/cmd.$c > $f.wall 2>/dev/null)
                rm -rf "${d:?}"
            elif [ $program = musl ]; then
                echo "$W/bin/bench-$c 1" > $out/cmd.$c
                perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $RUNLIST $out/cmd.$c > $f.wall 2>/dev/null
            else
                echo "$W/bin/lua-$c lua/$program.lua" > $out/cmd.$c
                (cd $O/scripts && perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $RUNLIST $out/cmd.$c > $f.wall 2>/dev/null)
            fi
        done
    done
    snapshot after
}
export -f inner snapshot
out=$W/results/runtime/$program
mkdir -p $out
CONFIGS="$*"
export W O RUNLIST CONFIGS program rounds out
$LOCK timeout -k 15 900 bash -c inner > $out/hold.log 2>&1

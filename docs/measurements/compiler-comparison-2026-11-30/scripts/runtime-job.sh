#!/bin/bash
# runtime-job.sh PROGRAM ROUNDS (PROGRAM: speedtest1, or a Lua script's name): one lock hold; ROUNDS rounds of every
# config's build, round r starting at config r (rotated), each run on CPU 2 with its counters; speedtest1 from a fresh
# database (removed outside the time).
set -uo pipefail
. "$(dirname "$0")/common.sh"
program=$1 rounds=$2
inner()
{
    snapshot before
    set -- $CONFIGS
    n=$#
    configs=("$@")
    for r in $(seq 0 $rounds); do
        for k in $(seq 0 $((n - 1))); do
            c=${configs[$(((r + k) % n))]}
            f=$out/$c.$r
            if [ $program = speedtest1 ]; then
                rm -rf $T/rt-$program && mkdir -p $T/rt-$program/tmp
                echo "$W/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $T/rt-$program/db" > $out/cmd
                (cd $T/rt-$program && TMPDIR=$T/rt-$program/tmp SQLITE_TMPDIR=$T/rt-$program/tmp perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd > $f.wall 2>/dev/null)
            elif [ $program = musl ]; then
                echo "$W/musl-rt/bench-$c 1" > $out/cmd
                perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd > $f.wall 2>/dev/null
            else
                echo "$W/bin/lua-$c lua/$program.lua" > $out/cmd
                (cd $W/scripts && perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd > $f.wall 2>/dev/null)
            fi
        done
    done
    snapshot after
}
export -f inner snapshot
out=$W/results/runtime/$program
mkdir -p $out
export W T CONFIGS program rounds out
$LOCK timeout -k 15 1800 bash -c inner > $out/hold.log 2>&1
touch $out/done

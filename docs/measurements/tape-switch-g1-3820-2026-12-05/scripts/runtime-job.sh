#!/bin/bash
# runtime-job.sh PROGRAM ROUNDS (speedtest1, musl, or a Lua script's name): one lock hold; a warm-up round 0 and ROUNDS
# rounds of each path's build, the paths' order alternating a round, each run on CPU 2 with its counters; speedtest1
# from a fresh database (made outside the time).
set -uo pipefail
. "$(dirname "$0")/common.sh"
program=$1 rounds=$2
inner()
{
    snapshot before
    for r in $(seq 0 $rounds); do
        order="tape direct"
        [ $((r % 2)) = 1 ] && order="direct tape"
        for c in $order; do
            f=$out/$c.$r
            if [ $program = speedtest1 ]; then
                d=$T/rt-$program.$c.$r
                mkdir -p $d/tmp
                echo "$T/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $d/db" > $out/cmd.$c
                (cd $d && TMPDIR=$d/tmp SQLITE_TMPDIR=$d/tmp perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd.$c > $f.wall 2>/dev/null)
                rm -rf "${d:?}"
            elif [ $program = musl ]; then
                echo "$T/musl-rt/bench-$c 1" > $out/cmd.$c
                perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd.$c > $f.wall 2>/dev/null
            else
                echo "$T/bin/lua-$c lua/$program.lua" > $out/cmd.$c
                (cd $O/scripts && perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd.$c > $f.wall 2>/dev/null)
            fi
        done
    done
    snapshot after
}
export -f inner snapshot
out=$W/results/runtime/$program
mkdir -p $out
export W T O CONFIGS program rounds out
$LOCK timeout -k 15 900 bash -c inner > $out/hold.log 2>&1
touch $out/done

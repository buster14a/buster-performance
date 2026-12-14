#!/bin/bash
# runtime-job.sh PROGRAM ROUNDS (speedtest1, musl, or a Lua script's name): one lock hold; a warm-up round 0 and ROUNDS
# rounds of each config's build, the configs' order alternating a round, each run on CPU 2 with its counters;
# speedtest1 from a fresh database (made outside the time).
set -uo pipefail
. "$(dirname "$0")/common.sh"
program=$1 rounds=$2
inner()
{
    snapshot before
    for r in $(seq 0 $rounds); do
        order="tape full"
        [ $((r % 2)) = 1 ] && order="full tape"
        for c in $order; do
            f=$out/$c.$r
            if [ $program = speedtest1 ]; then
                d=$TS/rt-$program.$c.$r
                mkdir -p $d/tmp
                echo "$TS/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $d/db" > $out/cmd.$c
                (cd $d && TMPDIR=$d/tmp SQLITE_TMPDIR=$d/tmp perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd.$c > $f.wall 2>/dev/null)
                rm -rf "${d:?}"
            elif [ $program = musl ]; then
                echo "$TS/musl-rt/bench-$c 1" > $out/cmd.$c
                perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd.$c > $f.wall 2>/dev/null
            else
                echo "$TS/bin/lua-$c lua/$program.lua" > $out/cmd.$c
                (cd $W/inputs && perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $W/runlist $out/cmd.$c > $f.wall 2>/dev/null)
            fi
        done
    done
    snapshot after
}
export -f inner snapshot
out=$R/results/runtime/$program
mkdir -p $out
export W R T TS OPTION HEAD_COMMIT BASE_COMMIT SLICE program rounds out
$LOCK timeout -k 15 900 bash -c inner > $out/hold.log 2>&1

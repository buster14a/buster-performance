#!/bin/bash
# parallel-job.sh NAME CORPUS JOBS ROUNDS CONFIG...: a whole build, one lock hold: the corpus's list by runjobs with
# JOBS commands at once, on every CPU the host has online (the kernel's choice), a warm-up round 0, then ROUNDS
# rounds of each configuration (LABEL:MODE), the order rotated a place each round; runjobs's wall time is the reading.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 corpus=$2 jobs=$3 rounds=$4
shift 4
configs=("$@")
r=$W/results/$name/$corpus.j$jobs
mkdir -p $r
inner()
{
    snapshot before
    local n=${#configs[@]} i k c label mode o tag
    for i in $(seq 0 $rounds); do
        for k in $(seq 0 $((n - 1))); do
            c=${configs[$(( (k + i) % n ))]}
            IFS=: read -r label mode <<< "$c"
            tag=$label.$mode
            o=$T/obj/$name/$corpus.j$jobs/$tag.$i
            rm -rf "${o:?}"
            mkdir -p $o
            perf stat -x, -o $r/$tag.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k,context-switches,page-faults -- $W/runjobs -j $jobs -C $o -s $r/$tag.status.$i $W/lists/$corpus.$label.$mode > $r/$tag.wall.$i 2> $r/$tag.stderr.$i
            [ $i = $rounds ] || rm -rf "${o:?}"
        done
    done
    snapshot after
}
export -f inner snapshot
export W T r name corpus jobs rounds
export CONFIGS="${configs[*]}"
$LOCK timeout -k 15 540 bash -c 'configs=($CONFIGS); inner' > $r/hold.log 2>&1
touch $r/done

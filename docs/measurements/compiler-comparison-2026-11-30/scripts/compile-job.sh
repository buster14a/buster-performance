#!/bin/bash
# compile-job.sh CORPUS CONFIG ROUNDS: one lock hold; a warm-up round 0 and ROUNDS timed rounds of the corpus's list, on
# CPU 2, each into an empty tmpfs directory (removed outside the time), the last round's objects kept.
set -uo pipefail
. "$(dirname "$0")/common.sh"
corpus=$1 config=$2 rounds=$3
r=$W/results/compile/$corpus/$config
mkdir -p $r
inner()
{
    snapshot before
    for i in $(seq 0 $rounds); do
        o=$T/obj/$corpus/$config
        rm -rf $o && mkdir -p $o
        perf stat -x, -o $r/perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- taskset -c 2 $W/runlist -C $o -s $r/status.$i $W/lists/$corpus.$config > $r/wall.$i 2> $r/stderr.$i
    done
    snapshot after
}
export -f inner snapshot
export W T r corpus config rounds
$LOCK timeout -k 15 1800 bash -c inner > $r/hold.log 2>&1
mkdir -p $W/objects/$corpus && rm -rf $W/objects/$corpus/$config && cp -r $T/obj/$corpus/$config $W/objects/$corpus/$config && rm -rf $T/obj/$corpus/$config
touch $r/done

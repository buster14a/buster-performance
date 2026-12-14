#!/bin/bash
# compile-job.sh CORPUS ROUNDS: one lock hold; a warm-up round 0 of each path, then ROUNDS timed rounds of the corpus's
# list by each path, the paths' order alternating a round, on CPU 2, each into an empty tmpfs directory (made outside
# the time), the last round's objects kept.
set -uo pipefail
. "$(dirname "$0")/common.sh"
corpus=$1 rounds=$2
r=$W/results/compile/$corpus
mkdir -p $r
inner()
{
    snapshot before
    for i in $(seq 0 $rounds); do
        order="tape direct"
        [ $((i % 2)) = 1 ] && order="direct tape"
        for c in $order; do
            o=$T/obj/$corpus/$c.$i
            mkdir -p $o
            perf stat -x, -o $r/$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- taskset -c 2 $W/runlist -C $o -s $r/$c.status.$i $W/lists/$corpus.$c > $r/$c.wall.$i 2> $r/$c.stderr.$i
        done
    done
    snapshot after
}
export -f inner snapshot
export W T r corpus rounds
$LOCK timeout -k 15 900 bash -c inner > $r/hold.log 2>&1
mkdir -p $T/objects/$corpus
for c in $CONFIGS; do rm -rf "${T:?}/objects/$corpus/$c" && cp -r $T/obj/$corpus/$c.$rounds $T/objects/$corpus/$c; done
rm -rf "${T:?}/obj/$corpus"
touch $r/done

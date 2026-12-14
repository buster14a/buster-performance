#!/bin/bash
# compile-job.sh CORPUS ROUNDS: one lock hold; a warm-up round 0 and ROUNDS rounds of each config's list, the configs'
# order alternating a round, on CPU 2 with its counters.
set -uo pipefail
. "$(dirname "$0")/common.sh"
corpus=$1 rounds=$2
inner()
{
    snapshot before
    for i in $(seq 0 $rounds); do
        set -- $(configs_of $corpus)
        order="$1 $2"
        [ $((i % 2)) = 1 ] && order="$2 $1"
        for c in $order; do
            o=$T/obj/$corpus/$c.$i
            rm -rf "${o:?}" && mkdir -p $o
            perf stat -x, -o $r/$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- taskset -c 2 $W/runlist -C $o -s $r/$c.status.$i $W/lists/$corpus.$c > $r/$c.wall.$i 2> $r/$c.stderr.$i
        done
        rm -rf "${T:?}/obj/$corpus"
    done
    snapshot after
}
r=$W/results/compile/$corpus
mkdir -p $r
export -f inner snapshot configs_of
export W T corpus rounds r
$LOCK timeout -k 15 900 bash -c inner > $r/hold.log 2>&1

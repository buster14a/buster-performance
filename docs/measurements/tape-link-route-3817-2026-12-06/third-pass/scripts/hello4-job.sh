#!/bin/bash
# hello4-job.sh ROUNDS: hello by --lanes 4 again, more rounds and the two builds' order swapped every round. A
# one-file link with --lanes N above 1 is not the tape path's, so base.4 and head.4 are the same path (the same
# instruction count); link-job.sh's 11 rounds, where head.4 always ran right after base.4, had the head 0.11 ms
# behind. One lock hold; a warm-up round 0, a cache directory a build, as link-job.sh.
set -uo pipefail
. "$(dirname "$0")/common.sh"
rounds=$1
r=$W/results/link/hello4
mkdir -p $r
inner()
{
    snapshot before
    mkdir -p $T/cache/base $T/cache/head
    for i in $(seq 0 $rounds); do
        if [ $((i % 2)) = 0 ]; then order="base head"; else order="head base"; fi
        for k in $order; do
            o=$T/run/hello4/$k.$i
            mkdir -p $o
            XDG_CACHE_HOME=$T/cache/$k taskset -c 0-7 perf stat -x, -o $r/$k.4.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- $W/runlist -C $o -s $r/$k.4.status.$i $W/lists/hello.$k.4 > $r/$k.4.wall.$i 2> $r/$k.4.stderr.$i
            rm -rf $o
        done
    done
    snapshot after
}
export -f inner snapshot
export W T r rounds
$LOCK timeout -k 15 300 bash -c inner > $r/hold.log 2>&1
rm -rf "${T:?}/run/hello4"
touch $r/done

#!/bin/bash
# compile-job2.sh NAME CORPUS ROUNDS CONFIG...: compile-job.sh's rounds, one lock hold, with CONFIG
# LABEL:MODE:CPUS[:VAR=VALUE]: the variable set for runlist and so for every compile (alone-env.patch's binary reads
# BUSTER_TAPE_PIPE_ALONE, the windows the generator fills itself before it starts the front's thread). A warm-up round
# 0, then ROUNDS timed rounds by each configuration, the order rotated a place each round, each under taskset on its
# CPUs into an empty tmpfs directory, `perf stat` around taskset's child; runlist's wall time is the reading.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 corpus=$2 rounds=$3
shift 3
configs=("$@")
r=$W/results/$name/$corpus
mkdir -p $r
inner()
{
    snapshot before
    local n=${#configs[@]} i k c label mode cpus setting o tag
    for i in $(seq 0 $rounds); do
        for k in $(seq 0 $((n - 1))); do
            c=${configs[$(( (k + i) % n ))]}
            IFS=: read -r label mode cpus setting <<< "$c"
            tag=$label.$mode.${cpus//,/+}${setting:+.${setting#*=}}
            o=$T/obj/$name/$corpus/$tag.$i
            rm -rf "${o:?}"
            mkdir -p $o
            perf stat -x, -o $r/$tag.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k,context-switches,page-faults,cpu-migrations -- env $setting taskset -c $cpus $W/runlist -C $o -s $r/$tag.status.$i $W/lists/$corpus.$label.$mode > $r/$tag.wall.$i 2> $r/$tag.stderr.$i
            [ $i = $rounds ] || rm -rf "${o:?}"
        done
    done
    snapshot after
}
export -f inner snapshot
export W T r name corpus rounds
export CONFIGS="${configs[*]}"
$LOCK timeout -k 15 540 bash -c 'configs=($CONFIGS); inner' > $r/hold.log 2>&1
touch $r/done

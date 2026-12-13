#!/bin/bash
# stat.sh OUT REPS ROW... : perf stat of benchmark-executable --only unwind's count pass for each row (shape,fdes), by
# bin/bases and bin/v3s (or NAMES), the row's count repeated REPS times a run.
set -u
out=$1
reps=$2
shift 2
cd ~/buster-fast-bench/4477-claude
mkdir -p "$out"
export EXCLUSIVE_OWNER=claude-4477 EXCLUSIVE_TITLE="GitHub issue #4477" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4477
for row in "$@"; do
    for name in ${NAMES:-bases v3s}; do
        BUSTER_UNWIND_ROW=$row BUSTER_UNWIND_REPS=$reps timeout 600 ~/buster-fast-bench/exclusive.sh perf stat -e cycles:u,instructions:u,ex_ret_brn_misp:u,de_no_dispatch_per_slot.backend_stalls:u -x, -o "$out/$name-$row.stat" taskset -c 2 bin/$name benchmark-executable --only unwind > "$out/$name-$row.out" 2>&1
        c=$(grep cycles "$out/$name-$row.stat" | cut -d, -f1); i=$(grep instructions "$out/$name-$row.stat" | cut -d, -f1)
        echo "$row $name cycles $c instructions $i $(grep 'count ' $out/$name-$row.out | awk '{print $(NF-3)}')"
    done
done

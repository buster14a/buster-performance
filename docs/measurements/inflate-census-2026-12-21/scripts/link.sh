#!/bin/bash
# One hold: links of one input with its debug sections uncompressed (none) and zlib-compressed (zl: llvm-objcopy's
# streams, zg: GNU objcopy's), taking turns, each over its own last output on tmpfs.
#   link.sh INPUT LANES ROUNDS    LANES: 1 (--lanes 1, CPU 2) or all (default lanes, every CPU)
# A line a link in results/link-INPUT-LANES.tsv: round, variant, exit status, then perf stat's counts.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
O=/dev/shm/inflate-census-claude
input=$1; lanes=$2; rounds=$3
cd $D || exit 1
mkdir -p $O
events=duration_time,task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults
variants=(none zl zg)
command_of()
{
    mapfile -t args < results/link-$input.args
    args=("${args[@]//VARIANT/$1}"); args=("${args[@]//OUTPUT/$O/$input-$1-$lanes.out}")
    if [ "$lanes" = all ]; then
        args=("${args[@]:0:2}" "${args[@]:4}")
        pin=()
    else
        args=("${args[@]//LANES/$lanes}")
        pin=(taskset -c 2)
    fi
}
out=results/link-$input-$lanes.tsv
echo "# $events" > $out
cat /proc/loadavg
for v in "${variants[@]}"; do
    command_of $v
    for warm in 1 2 3; do "${pin[@]}" "${args[@]}" > /dev/null 2>&1 || { echo "warm-up failed: $v"; exit 1; }; done
done
for round in $(seq 1 $rounds); do
    for k in 0 1 2; do
        v=${variants[$(((k + round) % 3))]}
        command_of $v
        "${pin[@]}" perf stat -x, -e $events -o $O/stat.txt -- "${args[@]}" > /dev/null 2>&1
        status=$?
        echo "$round $v $status $(grep -v '^#' $O/stat.txt | cut -d, -f1 | tr '\n' ' ')" >> $out
        [ $status = 0 ] || { echo "link failed: $v round $round"; exit 1; }
    done
done
for v in "${variants[@]}"; do
    command_of $v
    "${pin[@]}" "${args[@]}" --time > results/link-$input-$lanes-$v.time 2>&1
    echo "$v $(stat -c %s $O/$input-$v-$lanes.out) $(sha256sum < $O/$input-$v-$lanes.out | cut -c1-32)"
done
rm -f $O/$input-*-$lanes.out $O/stat.txt
cat /proc/loadavg
echo "link done"

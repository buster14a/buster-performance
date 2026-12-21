#!/bin/bash
# One hold: links of one input by the two builds (base: main, head: the change), its debug sections uncompressed (none)
# and zlib-compressed (zl), the four arms taking turns, each over its own last output on tmpfs.
#   link.sh INPUT LANES ROUNDS    LANES: 1 (--lanes 1, CPU 2) or all (default lanes, every CPU)
# A line a link in results/link-INPUT-LANES.tsv: round, arm, exit status, then perf stat's counts.
set -u
D=$HOME/buster-fast-bench/5730-opencode
O=/dev/shm/5730-opencode
input=$1; lanes=$2; rounds=$3
cd $D || exit 1
mkdir -p $O
events=duration_time,task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults
arms=(base-none base-zl head-none head-zl)
command_of()
{
    local build=${1%-*} variant=${1#*-}
    mapfile -t args < results/link-$input.args
    args[0]=$D/bin/compiler-$build
    args=("${args[@]//VARIANT/$variant}"); args=("${args[@]//OUTPUT/$O/$input-$1-$lanes.out}")
    if [ "$lanes" = all ]; then
        args=("${args[@]:0:2}" "${args[@]:4}")
        pin=()
    else
        args=("${args[@]//LANES/$lanes}")
        pin=(taskset -c 2)
    fi
}
out=$D/results/link-$input-$lanes.tsv
echo "# $events" > $out
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
for a in "${arms[@]}"; do
    command_of $a
    for warm in 1 2 3; do "${pin[@]}" "${args[@]}" > /dev/null 2>&1 || { echo "warm-up failed: $a"; exit 1; }; done
done
for round in $(seq 1 $rounds); do
    for k in 0 1 2 3; do
        a=${arms[$(((k + round) % 4))]}
        command_of $a
        "${pin[@]}" perf stat -x, -e $events -o $O/stat.txt -- "${args[@]}" > /dev/null 2>&1
        status=$?
        echo "$round $a $status $(grep -v '^#' $O/stat.txt | cut -d, -f1 | tr '\n' ' ')" >> $out
        [ $status = 0 ] || { echo "link failed: $a round $round"; exit 1; }
    done
done
for a in "${arms[@]}"; do
    command_of $a
    "${pin[@]}" "${args[@]}" --time > $D/results/link-$input-$lanes-$a.time 2>&1
    echo "$a $(stat -c %s $O/$input-$a-$lanes.out) $(sha256sum < $O/$input-$a-$lanes.out | cut -c1-32)"
done
rm -f $O/$input-*-$lanes.out $O/stat.txt
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
echo "link done"

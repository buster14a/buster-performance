#!/bin/bash
# One hold: link-foreign --time's own wall time with default lanes, the four arms taking turns: wall.sh ROUNDS
set -u
D=$HOME/buster-fast-bench/5730-opencode
O=/dev/shm/5730-opencode
cd $D || exit 1
mkdir -p $O
arms=(base-none base-zl head-none head-zl)
for input in sqlite self; do
    for round in $(seq 0 $1); do
        for k in 0 1 2 3; do
            a=${arms[$(((k + round) % 4))]}
            mapfile -t args < results/link-$input.args
            args[0]=$D/bin/compiler-${a%-*}
            args=("${args[@]//VARIANT/${a#*-}}"); args=("${args[@]//OUTPUT/$O/$input-$a-wall.out}")
            args=("${args[@]:0:2}" "${args[@]:4}")
            line=$("${args[@]}" --time 2>&1 | head -1) || { echo "link failed"; exit 1; }
            [ $round = 0 ] || echo "$input $a $line"
        done
    done
done > $D/results/wall-all.txt
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
rm -f $O/*-wall.out
echo "wall done"

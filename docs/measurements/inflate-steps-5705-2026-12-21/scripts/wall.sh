#!/bin/bash
# One hold: link-foreign --time's own wall time with default lanes, the four arms taking turns: wall.sh ROUNDS
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
S=$D/steps
O=/dev/shm/inflate-steps-claude
cd $D || exit 1
mkdir -p $O
arms=(base-none base-zl head-none head-zl)
for input in sqlite self; do
    for round in $(seq 0 $1); do
        for k in 0 1 2 3; do
            a=${arms[$(((k + round) % 4))]}
            mapfile -t args < results/link-$input.args
            args[0]=$S/bin/compiler-${a%-*}
            args=("${args[@]//VARIANT/${a#*-}}"); args=("${args[@]//OUTPUT/$O/$input-$a-wall.out}")
            args=("${args[@]:0:2}" "${args[@]:4}")
            line=$("${args[@]}" --time 2>&1 | head -1) || { echo "link failed"; exit 1; }
            [ $round = 0 ] || echo "$input $a $line"
        done
    done
done > $S/results/wall-all.txt
rm -f $O/*-wall.out
echo "wall done"

#!/bin/bash
# One hold: link-foreign --time's own wall time with default lanes, the variants taking turns: wall.sh ROUNDS
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
O=/dev/shm/inflate-census-claude
cd $D || exit 1
mkdir -p $O
variants=(none zl zg)
for input in sqlite self; do
    for round in $(seq 0 $1); do
        for k in 0 1 2; do
            v=${variants[$(((k + round) % 3))]}
            mapfile -t args < results/link-$input.args
            args=("${args[@]//VARIANT/$v}"); args=("${args[@]//OUTPUT/$O/$input-$v-wall.out}")
            args=("${args[@]:0:2}" "${args[@]:4}")
            line=$("${args[@]}" --time 2>&1 | head -1) || { echo "link failed"; exit 1; }
            [ $round = 0 ] || echo "$input $v $line"
        done
    done
done > results/wall-all.txt
rm -f $O/*-wall.out
echo "wall done"

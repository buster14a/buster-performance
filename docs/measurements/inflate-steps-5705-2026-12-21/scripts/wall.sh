#!/bin/bash
# One hold: link-foreign --time's own wall time with default lanes, the four arms taking turns: wall.sh ROUNDS [HEAD]
# HEAD names the head arm's build (steps/bin/compiler-HEAD, default head) and tags the result file.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
S=$D/steps
O=/dev/shm/inflate-steps-claude
cd $D || exit 1
mkdir -p $O
arms=(base-none base-zl head-none head-zl)
head=${2:-head}
for input in sqlite self; do
    for round in $(seq 0 $1); do
        for k in 0 1 2 3; do
            a=${arms[$(((k + round) % 4))]}
            mapfile -t args < results/link-$input.args
            build=${a%-*}; [ $build = head ] && build=$head
            args[0]=$S/bin/compiler-$build
            args=("${args[@]//VARIANT/${a#*-}}"); args=("${args[@]//OUTPUT/$O/$input-$a-wall.out}")
            args=("${args[@]:0:2}" "${args[@]:4}")
            line=$("${args[@]}" --time 2>&1 | head -1) || { echo "link failed"; exit 1; }
            [ $round = 0 ] || echo "$input $a $line"
        done
    done
done > $S/results/wall-all${2:+-$2}.txt
rm -f $O/*-wall.out
echo "wall done"

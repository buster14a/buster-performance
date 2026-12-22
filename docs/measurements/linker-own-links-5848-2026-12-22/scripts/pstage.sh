#!/bin/bash
# pstage.sh SEED INPUT COPIES BUILD...: one hold. The phases (--time) of builds in real/, COPIES fresh files each, shuffled.
cd ~/buster-fast-bench/5848-claude || exit 2
seed=$1; input=$2; k=$3; shift 3; D=$PWD/bin/ps-$input-$seed; mkdir -p "$D" ps /dev/shm/5848-claude/$input
line=$(sed "s#/dev/shm/5848-claude/$input/[^\t]*\.out#/dev/shm/5848-claude/$input/one.out#g" lists/$input.mt.list | head -1); IFS=$'\t' read -r -a f <<< "$line"
B=(); for b in "$@"; do for c in $(seq $k); do cp --reflink=never real/$b "$D/$b-$c"; B+=($b-$c); done; done; sync
end=$((SECONDS+92)); r=0
while [ $SECONDS -lt $end ]; do for b in $(shuf -e "${B[@]}"); do echo "@ $r $b"; "$D/$b" --time "${f[@]:4}" 2>&1; done; r=$((r+1)); done > ps/$input.$seed.txt
rm -rf "$D" /dev/shm/5848-claude/$input

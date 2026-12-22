#!/bin/bash
# real.sh SEED MODE COPIES SECONDS INPUT...: one hold. The product"s own Release buster-ld (znver5): rb0 the stack"s base, rb1
# main before #5906, rb2 #5906; COPIES fresh files of each.
cd ~/buster-fast-bench/5848-claude || exit 2
seed=$1; mode=$2; copies=$3; max=$4; shift 4
for input in "$@"; do D=$PWD/bin/fs-$input-$mode-$seed; mkdir -p "$D" fs /dev/shm/5848-claude/$input
  line=$(sed "s#/dev/shm/5848-claude/$input/[^\t]*\.out#/dev/shm/5848-claude/$input/one.out#g" lists/$input.$mode.list | head -1); n=${line%%$'\t'*}; rest=${line#*$'\t'}; L=fs/$input.$mode.$seed; : > $L.list
  for k in $(seq $copies); do for f in $(ls shf); do cp --reflink=never shf/$f "$D/$f-c$k"; printf "%s\t%s\n" "$f-c$k" "${rest//"$PWD/bin/$n"/$D/$f-c$k}" >> $L.list; done; done
  sync; bin/linkbench $L.list 1 4000 1 $max warm $seed > $L.tsv 2> $L.err || echo "$input failed"
  rm -rf "$D" /dev/shm/5848-claude/$input
done

#!/bin/bash
# run.sh NAME FIRST LAST COUNT COMPILER...: random units FIRST to LAST; prints what is wrong or refused, and a sum
S=/tmp/claude-0/s/784911910304/scratchpad; n=$1; a=$2; b=$3; k=$4; shift 4; W=/dev/shm/dead.$n; rm -rf $W; mkdir -p $W; cd $W
case "$*" in clang*) nc=noclang;; *) nc=;; esac
wrong=0; refused=0; fine=0
for s in $(seq $a $b); do
  python3 -I $S/t/dead/gen.py $s $k g $nc
  if ! "$@" -w -c g.u.c -o g.o 2> err && ! "$@" -c g.u.c -o g.o 2> err; then refused=$((refused+1)); echo "seed $s refused: $(grep -m1 error err | cut -c1-140)"; continue; fi
  clang -w -O1 -c g.m.c -o m.o && clang m.o g.o -o g.out 2> err || { echo "seed $s: no link: $(tail -2 err | head -1 | cut -c1-140)"; refused=$((refused+1)); continue; }
  if timeout 20 ./g.out > res; then fine=$((fine+1)); else wrong=$((wrong+1)); echo "seed $s: $(tail -1 res) $(head -1 res)"; fi
done | tee log | head -8
echo "$n: $(grep -c 'functions wrong' log) wrong, $(grep -c 'refused\|no link' log) refused, of $((b-a+1)) units of $k functions"
rm -rf $W

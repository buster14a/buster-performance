#!/bin/bash
# usage: pl.sh PAD ARGS... -- pair base vs head at one .text placement
cd "$(dirname "$0")"
n=$1; shift
./cc-base-p$n -c "$@" -o /dev/shm/5564/x.o && ./cc-head-p$n -c "$@" -o /dev/shm/5564/y.o || exit 1
../wf_bench --cpu 2 --reps 25 --label "p$n" --pair --repeat 2 -- base ./cc-base-p$n -c "$@" -o /dev/shm/5564/a.o ::: head ./cc-head-p$n -c "$@" -o /dev/shm/5564/b.o | tail -1

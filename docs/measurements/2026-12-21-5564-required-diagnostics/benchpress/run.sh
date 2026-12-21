#!/bin/bash
# usage: run.sh UNIT_LABEL -- compiles one input with base and head in wf_bench --pair (25 rounds, repeat 2) on CPU 2
cd "$(dirname "$0")"
label=$1; shift
mkdir -p /dev/shm/5564
./cc-base -c "$@" -o /dev/shm/5564/chk-base.o && ./cc-head2 -c "$@" -o /dev/shm/5564/chk-head.o || { echo "compile check failed"; exit 1; }
cmp /dev/shm/5564/chk-base.o /dev/shm/5564/chk-head.o && echo "objects identical"
./wf_bench --cpu 2 --reps 25 --label "$label" --raw "raw-$label.txt" --pair --repeat 2 -- base ./cc-base -c "$@" -o /dev/shm/5564/a.o ::: head ./cc-head2 -c "$@" -o /dev/shm/5564/b.o

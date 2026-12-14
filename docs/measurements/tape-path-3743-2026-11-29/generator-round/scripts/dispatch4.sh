#!/bin/bash
# dispatch4.sh: the dispatch a processor is told (gen4.py's programs: a line of `call` instructions written for a
# window of sqlite3.c's token kinds and run once) beside the jumps it predicts (gen3.py's), each a process that sees
# the 716,157 tokens once. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
for n in d_raw d_raw_ahead d_pair d_pair_ahead d_calls_raw d_calls_pair; do $clang -O2 -march=znver5 -static -w $n.c -o $n || exit 1; done
st() { echo "== $*"; taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u "$@" 2>&1 | grep -E "cycles|instructions|branch" | cut -c1-70; }
st ./d_raw kinds.bin
st ./d_raw_ahead kinds.bin
st ./d_pair pairs.bin
st ./d_pair_ahead pairs.bin
for form in 0 1 2; do
  st ./d_calls_raw kinds.bin 1 0 1 $form
  for buffers in 1 2 8; do st ./d_calls_raw kinds.bin 1 16384 $buffers $form; done
  st ./d_calls_raw kinds.bin 1 1024 8 $form
done
st ./d_calls_pair pairs.bin 2 0 1 0
st ./d_calls_pair pairs.bin 2 8192 2 0
st ./d_calls_pair pairs.bin 2 8192 2 2
head -c 1 kinds.bin > one.bin
st ./d_raw one.bin
st ./d_calls_raw one.bin 1 0 1 0

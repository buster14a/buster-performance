#!/bin/bash
# dispatch3.sh: mispredicted branches of a jump at each handler's end over sqlite3.c's 716,157 preprocessed tokens,
# each seen once a process: by raw kind (89 kinds), by class (35), by pairs of classes (274 pairs, two tokens a jump),
# each with the jump's target loaded from the table at the jump, or computed one handler ahead and kept in a register.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
for n in raw raw_ahead class class_ahead pair pair_ahead; do
  case $n in raw*) f=kinds.bin;; class*) f=classes.bin;; pair*) f=pairs.bin;; esac
  echo "== $n"
  taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u ./d_$n $f 2>&1 | grep -E "cycles|instructions|branch" | cut -c1-90
done

#!/bin/bash
# dispatch.sh: mispredicted branches of a per-token dispatch over sqlite3.c's 716,157 preprocessed token kinds, each
# token seen once a process: (0) one central indirect jump, (1) a jump at each handler's end, (2) the same with two
# tables chosen by whether the previous token ends an operand.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
for mode in 0 1 2; do
  echo "== mode $mode"
  taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u ./dispatch2 kinds.bin $mode 1 2 24 9 68 13 7 2>&1 | grep -E "cycles|instructions|branch" | cut -c1-90
done
echo "== no tokens (the process's own)"
head -c 1 kinds.bin > one.bin
taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u ./dispatch2 one.bin 0 1 2>&1 | grep -E "cycles|instructions|branch" | cut -c1-90

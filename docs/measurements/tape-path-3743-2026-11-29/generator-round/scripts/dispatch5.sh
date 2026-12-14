#!/bin/bash
# dispatch5.sh: the dispatch's mispredictions when part of the stream needs no jump: sqlite3.c's 716,157 token kinds
# (k_all.bin), the same without ( ) , ; (k_nostruct.bin: what masks can class), and without those and the operands
# (k_ops.bin: a jump for operators and keywords only), each kind a handler that jumps to the next token's, the target
# loaded at the jump or a handler ahead. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
st() { echo "== $*"; taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branch-misses:u "$@" 2>&1 | grep -E "cycles|instructions|branch" | cut -c1-70; }
for f in k_all k_nostruct k_ops; do st ./d_raw $f.bin; st ./d_raw_ahead $f.bin; done

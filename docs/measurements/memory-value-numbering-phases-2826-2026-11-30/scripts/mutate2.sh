#!/bin/bash
set -u
cd /home/user/mut
F=src/buster/compiler/ir_optimize_memory.c
L=/tmp/claude-0/-home-user/116fe72e-e919-5ec8-bf3d-d3c8e7a76b5a/scratchpad
C=/home/user/corpus
SQ="--predefines $C/provenance/gnu17-pinned-predefines.txt -march=znver5 -std=gnu17 -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include"
/home/user/work/c-prod2 --tier1 --tier1-passes=+memory $SQ -c $C/sqlite/sqlite3.c -o /home/user/work/mut2-ref.o
run() {
  name=$1; from=$2; to=$3
  cp $F /home/user/work/mut-orig.c
  python3 -c "import sys; s=open('$F').read(); a=sys.argv[1]; b=sys.argv[2]; assert s.count(a)==1, a; open('$F','w').write(s.replace(a,b,1))" "$from" "$to" || { echo "$name: no match"; return; }
  ./build.sh --config Release > $L/mut2-$name.log 2>&1 || { echo "$name: build failed"; cp /home/user/work/mut-orig.c $F; return; }
  t=$(cd /home/user/buster && /home/user/mut/build/compiler test-ir-optimize 2>&1 | tail -1)
  ./build/compiler --tier1 --tier1-passes=+memory $SQ -c $C/sqlite/sqlite3.c -o /home/user/work/mut2-$name.o 2>/dev/null
  cmp -s /home/user/work/mut2-ref.o /home/user/work/mut2-$name.o && e=same || e=DIFFERS
  echo "$name: $t; sqlite3.c object $e"
  cp /home/user/work/mut-orig.c $F
}
run chain-no-inttoptr "moved = wide && types[a] == IR_I64;" "moved = false && types[a] == IR_I64;"
run chain-left-operand "next = left ? ir_optimize_forwarded(work, b) : next;" "next = left ? a : next;"
run chain-no-forward "uint32_t next = through != BUSTER_IR_NONE ? through : a;" "uint32_t next = through != BUSTER_IR_NONE ? a : a;"
run scan-unreachable "& ~(excluded != 0 ? excluded[first / 64] : 0);" "& ~(excluded != 0 ? 0 : 0);"
run scan-first-event "chunk_first[start / 64] + (uint32_t)__builtin_popcountll(chunk_events[start / 64] & below)" "chunk_first[start / 64] + (uint32_t)__builtin_popcountll(chunk_events[start / 64] & below & 0)"
run scan-observable "load_count += (uint32_t)__builtin_popcountll(load & ~observable);" "load_count += (uint32_t)__builtin_popcountll(load);"
run clear-back-edge "const IrMemoryBarrier barrier = other && !back ? barriers[predecessor] : (IrMemoryBarrier){ 0 };" "const IrMemoryBarrier barrier = other ? barriers[predecessor] : (IrMemoryBarrier){ 0 };"
run clear-no-sweeps "bool changed = ok && cyclic && join_count != 0;" "bool changed = false && cyclic && join_count != 0;"
echo mutate2 done

#!/bin/bash
# mutate.sh: builds /home/user/mut with each mutation in turn and runs test-ir-optimize and sqlite3.c's equivalence against c-prod.
set -u
cd /home/user/mut
F=src/buster/compiler/ir_optimize_memory.c
L=/tmp/claude-0/-home-user/116fe72e-e919-5ec8-bf3d-d3c8e7a76b5a/scratchpad
C=/home/user/corpus
SQ="--predefines $C/provenance/gnu17-pinned-predefines.txt -march=znver5 -std=gnu17 -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include"
/home/user/work/c-prod --tier1 --tier1-passes=+memory $SQ -c $C/sqlite/sqlite3.c -o /home/user/work/mut-ref.o
run() {
  name=$1; from=$2; to=$3
  cp $F /home/user/work/mut-orig.c
  python3 -c "import sys; s=open('$F').read(); a=sys.argv[1]; b=sys.argv[2]; assert s.count(a)==1, a; open('$F','w').write(s.replace(a,b,1))" "$from" "$to" || { echo "$name: no match"; return; }
  ./build.sh --config Release > $L/mut-$name.log 2>&1 || { echo "$name: build failed"; cp /home/user/work/mut-orig.c $F; return; }
  t=$(cd /home/user/buster && /home/user/mut/build/compiler test-ir-optimize 2>&1 | tail -1)
  ./build/compiler --tier1 --tier1-passes=+memory $SQ -c $C/sqlite/sqlite3.c -o /home/user/work/mut-$name.o 2>/dev/null
  cmp -s /home/user/work/mut-ref.o /home/user/work/mut-$name.o && e=same || e=DIFFERS
  echo "$name: $t; sqlite3.c object $e"
  cp /home/user/work/mut-orig.c $F
}
run no-overlap "m->key_overlapped[other] |= meet ? 1u : 0u;" "m->key_overlapped[other] |= 0u;"
run no-new-overlap "m->key_overlapped[keys] = meets ? 1u : 0u;" "m->key_overlapped[keys] = 0u;"
run no-crowd-entry "ir_memory_enter_key(m, entered, mask, other);" "(void)entered;"
run no-find "key = same ? other : key;" "key = key;"
run back-edge-dirty "const IrMemoryBarrier barrier = other && !back ? barriers[predecessor] : (IrMemoryBarrier){ 0 };" "const IrMemoryBarrier barrier = other ? barriers[predecessor] : (IrMemoryBarrier){ 0 };"
run no-sweeps "bool changed = ok && cyclic && join_count != 0;" "bool changed = false;"
echo mutate done

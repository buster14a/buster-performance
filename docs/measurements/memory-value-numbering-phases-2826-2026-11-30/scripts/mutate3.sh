#!/bin/bash
set -u
cd /home/user/mut
F=src/buster/compiler/ir_optimize_memory.c
L=/tmp/claude-0/-home-user/116fe72e-e919-5ec8-bf3d-d3c8e7a76b5a/scratchpad
C=/home/user/corpus
SQ="--predefines $C/provenance/gnu17-pinned-predefines.txt -march=znver5 -std=gnu17 -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include"
/home/user/work/c-prod2 --tier1 --tier1-passes=+memory $SQ -c $C/sqlite/sqlite3.c -o /home/user/work/mut3-ref.o
run() {
  name=$1; from=$2; to=$3
  cp $F /home/user/work/mut-orig.c
  python3 -c "import sys; s=open('$F').read(); a=sys.argv[1]; b=sys.argv[2]; assert s.count(a)==1, a; open('$F','w').write(s.replace(a,b,1))" "$from" "$to" || { echo "$name: no match"; return; }
  ./build.sh --config Release > $L/mut3-$name.log 2>&1 || { echo "$name: build failed"; cp /home/user/work/mut-orig.c $F; return; }
  t=$(cd /home/user/buster && /home/user/mut/build/compiler test-ir-optimize 2>&1 | tail -1)
  ./build/compiler --tier1 --tier1-passes=+memory $SQ -c $C/sqlite/sqlite3.c -o /home/user/work/mut3-$name.o 2>/dev/null
  cmp -s /home/user/work/mut3-ref.o /home/user/work/mut3-$name.o && e=same || e=DIFFERS
  echo "$name: $t; sqlite3.c object $e"
  cp /home/user/work/mut-orig.c $F
}
run chain-no-forward "uint32_t next = through != BUSTER_IR_NONE ? through : a;" "uint32_t next = through != BUSTER_IR_NONE ? a : a;"
run scan-unreachable "& ~(excluded != 0 ? excluded[first / 64] : 0);" "& ~(excluded != 0 ? 0 : 0);"
echo mutate3 done

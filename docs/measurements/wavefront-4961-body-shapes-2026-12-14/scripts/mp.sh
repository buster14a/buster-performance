#!/usr/bin/env bash
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
OUT="$ROOT/out/mispredict"; mkdir -p "$OUT"
cd "$ROOT/mp"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
"$CLANG" -O2 -march=znver5 mispredict.c -o mispredict
objdump -d --no-show-raw-insn mispredict | awk "/<run_4>:/,/ret/" > "$OUT/run.asm"
for i in 1 2 3; do taskset -c 2 ./mispredict > "$OUT/run_$i.txt" 2>&1; done
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
cat "$OUT/run_2.txt"; wc -l "$OUT/run.asm"

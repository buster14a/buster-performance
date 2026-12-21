#!/bin/bash
set -u
ROOT="$HOME/buster-fast-bench/5349-deepseek"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
T=/dev/shm/wf_gates_5349
rm -rf "$T"; mkdir -p "$T"
mkdir -p "$ROOT/gates"
"$ROOT/bin/wf_gates" --repo "$ROOT/repo-head" --tmp "$T" --keep-tmp --inputs "$ROOT/inputs" --clang "$CLANG" > "$ROOT/gates/all.log" 2>&1
rc=$?
tail -60 "$ROOT/gates/all.log"
echo "gates rc=$rc"
exit $rc

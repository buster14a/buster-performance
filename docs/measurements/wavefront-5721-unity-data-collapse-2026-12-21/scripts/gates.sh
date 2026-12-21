#!/bin/bash
set -uo pipefail
W=$HOME/buster-fast-bench/5721-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
T=/dev/shm/wf_gates_5721
rm -rf "$T"; mkdir -p "$T" "$W/gates"
"$W/bin/wf_gates" --repo "$W/repo-head" --tmp "$T" --keep-tmp --inputs "$W/inputs" --clang "$CLANG" > "$W/gates/all.log" 2>&1
rc=$?
tail -80 "$W/gates/all.log"
echo "gates rc=$rc"
exit $rc

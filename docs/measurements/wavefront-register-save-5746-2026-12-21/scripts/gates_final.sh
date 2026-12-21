#!/bin/bash
set -u
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
export PATH="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH"
T=/dev/shm/wf_gates_5746
rm -rf "$T"; mkdir -p "$T"
mkdir -p "$ROOT/gates"
cd "$ROOT/repo" || exit 1
for g in build self tile ctest sqlite lua musl rad san; do
    echo "== gate $g $(date -u +%T)"
    "$ROOT/lock.sh" timeout -k 5 900 "$ROOT/bin/wf_gates_final" --only "$g" --repo "$ROOT/repo" --tmp "$T/$g" --keep-tmp --inputs "$ROOT/inputs" --clang "$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang" > "$ROOT/gates/$g.log" 2>&1
    rc=$?
    grep -E "GATE|PASS|FAIL" "$ROOT/gates/$g.log" | tail -8
    if [ $rc -ne 0 ]; then echo "GATE $g FAILED rc=$rc"; exit 1; fi
done
rm -rf "$T"
echo ALL-GATES-DONE

#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5489-m6-agy
R=$W/head
G=$W/bin/wf_gates
T=/dev/shm/wf_gates_5489_m6
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
CTEST=$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec
LUA=$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
LUAS=$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts
RAD=$HOME/buster-fast-bench/census-5290-5258/corpora/rad

rm -rf "$T"
for g in build self tile ctest sqlite lua musl rad san; do
    echo "=== GATE $g ($(date -u +%H:%M:%SZ)) ==="
    EXCLUSIVE_OWNER=agy-5489-m6 \
    EXCLUSIVE_TITLE="5489 M6 wf_gates --only $g" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5489" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 \
        "$G" --only "$g" --repo "$R" --tmp "$T" --keep-tmp \
        --clang "$CL" --corpus "$CORP" --ctest "$CTEST" \
        --lua "$LUA" --lua-scripts "$LUAS" --rad "$RAD" \
        > "$W/gates/gate_${g}.log" 2>&1
    grep -E 'GATE|PASS|FAIL|linker:' "$W/gates/gate_${g}.log"
done
rm -rf "$T"
echo "ALL_9_GATES_PASS"

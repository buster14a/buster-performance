#!/usr/bin/env bash
set -euo pipefail
W=$HOME/buster-fast-bench/5487-agy
R=$W/head
G=$W/bin/wf_gates
T=/dev/shm/wf_gates_5487
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
CTEST=$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec
LUA=$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
LUAS=$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts
RAD=$HOME/buster-fast-bench/census-5290-5258/corpora/rad

rm -rf "$T"
for g in build self tile ctest sqlite lua musl rad san msan tsan; do
    echo "=== GATE $g ($(date -u +%H:%M:%SZ)) ==="
    EXCLUSIVE_OWNER=agy-5487 \
    EXCLUSIVE_TITLE="5487 wf_gates --only $g" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5487" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 \
        "$G" --only "$g" --repo "$R" --tmp "$T" --keep-tmp \
        --clang "$CL" --corpus "$CORP" --ctest "$CTEST" \
        --lua "$LUA" --lua-scripts "$LUAS" --rad "$RAD" \
        > "$W/gates/gate_${g}.log" 2>&1
    grep -E 'GATE|PASS|FAIL|linker:|SUMMARY|All ' "$W/gates/gate_${g}.log" || tail -n 10 "$W/gates/gate_${g}.log"
done

# Also run values/check.sh and preamble/check.sh on benchpress with static buster-wf-cc
echo "=== VALUES + PREAMBLE CHECK ON BENCHPRESS ==="
EXCLUSIVE_OWNER=agy-5487 \
EXCLUSIVE_TITLE="5487 values + preamble check" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5487" \
~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
    set -euo pipefail
    bash "'"$R"'/tests/wavefront/values/check.sh" "'"$W"'/bin/final_head_buster-wf-cc-p0" "'"$CL"'"
    bash "'"$R"'/tests/wavefront/preamble/check.sh" "'"$W"'/bin/final_head_buster-wf-cc-p0" "'"$CL"'"
' > "$W/gates/gate_values_preamble.log" 2>&1
tail -n 20 "$W/gates/gate_values_preamble.log"

rm -rf "$T"
echo "ALL_11_GATES_AND_VALUE_PREAMBLE_PASS"

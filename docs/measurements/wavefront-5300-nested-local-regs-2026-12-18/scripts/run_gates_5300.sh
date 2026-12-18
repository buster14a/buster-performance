#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5300-agy"
REPO="$ROOT/head"
RES="$ROOT/res"
TMP="/dev/shm/wf_5300_gates"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP_ARGS=(
    --corpus /var/lib/buster-9700x/corpora/preprocessor-391e729af658
    --ctest "$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
    --lua "$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
    --lua-scripts "$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
    --rad "$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
)
mkdir -p "$RES" "$ROOT/bin"
rm -rf "$TMP"

run_locked() {
    local title="$1"; shift
    EXCLUSIVE_OWNER="agy-5300" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5300" \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 420 "$@"
}

run_locked "#5300 build wf_gates" "$CLANG" -O2 -Wall -Wextra -Werror "$REPO/tools/wavefront/wf_gates.c" -o "$ROOT/bin/wf_gates"

for g in build self tile ctest sqlite lua musl rad san; do
    echo "=== wf_gates built $g ==="
    run_locked "#5300 wf_gates built $g" "$ROOT/bin/wf_gates" --repo "$REPO" --clang "$CLANG" --tmp "$TMP" --keep-tmp --linker built "${CORP_ARGS[@]}" --only "$g" 2>&1 | tee "$RES/gate_built_${g}.log"
done

for g in ctest sqlite lua musl rad; do
    echo "=== wf_gates clang $g ==="
    run_locked "#5300 wf_gates clang $g" "$ROOT/bin/wf_gates" --repo "$REPO" --clang "$CLANG" --tmp "$TMP" --keep-tmp --linker clang "${CORP_ARGS[@]}" --only "$g" 2>&1 | tee "$RES/gate_clang_${g}.log"
done

# Keep buster-ld from TMP for runtime benchmark linking, then drop TMP
cp -f "$TMP/buster-ld" "$ROOT/bin/buster-ld"
rm -rf "$TMP"

run_locked "#5300 build.sh Release" bash -c "cd '$REPO' && ./build.sh --config Release" 2>&1 | tee "$RES/build_sh.log"
run_locked "#5300 test-call-graph" bash -c "cd '$REPO' && ./build/compiler test-call-graph" 2>&1 | tee "$RES/test_call_graph.log"
run_locked "#5300 check-call-graph" bash -c "cd '$REPO' && ./build.sh check-call-graph --config Release" 2>&1 | tee "$RES/call_graph.log"
rm -rf "$REPO/build"

echo "=== 5300 9/9 GATES + 5/5 CLANG + CALL-GRAPH PASS ==="

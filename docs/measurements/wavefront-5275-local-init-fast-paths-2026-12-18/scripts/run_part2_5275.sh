#!/usr/bin/env bash
set -euo pipefail

ROOT="$HOME/buster-fast-bench/5275-agy"
BENCH="$ROOT/bench"
BIN="$BENCH/bin"
RAW="$BENCH/raw"
LOCKS="$BENCH/locks"
GATES_OUT="$BENCH/gates"
CLANG="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CTEST="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
WF_GATES="$ROOT/wf_gates"
SHM="/dev/shm/wf5275_final"

mkdir -p "$BIN" "$RAW" "$LOCKS" "$GATES_OUT"

cleanup() {
    rm -rf "$SHM"
}
trap cleanup EXIT

run_locked() {
    local name="$1"
    local title="$2"
    local to_sec="$3"
    shift 3
    local host_file="$LOCKS/${name}.host.txt"
    local err_file="$LOCKS/${name}.exclusive.stderr"
    {
        echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        uname -a
        echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo NA)"
        echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo NA)"
        echo "loadavg=$(cat /proc/loadavg)"
        ps -eo pid,pcpu,comm --sort=-pcpu | head -n 10
    } > "$host_file"
    EXCLUSIVE_OWNER="agy-5275" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5275" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@" 2> >(tee "$err_file" >&2)
    {
        echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo NA)"
        echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo NA)"
        echo "loadavg=$(cat /proc/loadavg)"
    } >> "$host_file"
}

SELF="$ROOT/run_final_5275.sh"
G_COMMON=(--repo "$ROOT/head" --tmp "$ROOT/gates_tmp" --keep-tmp --corpus "$CORP" --ctest "$CTEST" --lua "$LUA_SRC" --lua-scripts "$LUA_SCRIPTS" --rad "$RAD_ROOT" --clang "$CLANG")

echo "=== A. ALL 9/9 WF_GATES + CLANG-LINKER PARITY (with --keep-tmp) ==="
rm -rf "$ROOT/gates_tmp" && mkdir -p "$ROOT/gates_tmp"
for g in build self tile ctest sqlite lua musl rad san; do
    run_locked "gate_$g" "wf #5275 final gate: $g" 120 "$WF_GATES" "${G_COMMON[@]}" --only "$g" | tee "$GATES_OUT/gate_${g}.log"
done
for g in ctest sqlite lua rad; do
    run_locked "gate_${g}_clang" "wf #5275 clang-linker gate: $g" 90 "$WF_GATES" "${G_COMMON[@]}" --linker clang --only "$g" | tee "$GATES_OUT/gate_${g}_clang.log"
done

echo "=== B. BUILD HEAD 3 PLACEMENTS + STAGE DRIVER + EXTRA CHECKS ==="
run_locked build_head "wf #5275 build final head 3 placements" 120 "$SELF" --step step_build_head
run_locked extra_checks "wf #5275 EvEmpty refusal & ld.lld parity" 60 bash -euo pipefail -c "
    rm -rf \"$SHM\" && mkdir -p \"$SHM\"
    printf 'typedef struct {} EvEmpty;\nint main(void) { EvEmpty a[2] = { 0 }; return (int)sizeof(a); }\n' > \"$SHM/ev_empty.c\"
    if \"$BIN/cc_head_p0\" -c \"$SHM/ev_empty.c\" -o \"$SHM/ev_empty.o\" >/dev/null 2>&1; then
        echo 'FAIL: EvEmpty { 0 } was not refused!' >&2
        exit 1
    fi
    echo 'PASS: EvEmpty a[2] = { 0 } properly refused' | tee \"$GATES_OUT/extra_checks.log\"
    \"$BIN/cc_head_p0\" -c \"$ROOT/head/tests/wavefront/values/local_init.c\" -o \"$SHM/local_init.o\"
    \"$CLANG\" -O0 -c \"$ROOT/head/tests/wavefront/values/local_init_main.c\" -o \"$SHM/local_init_main.o\"
    \"$CLANG\" -fuse-ld=lld -no-pie \"$SHM/local_init.o\" \"$SHM/local_init_main.o\" -o \"$SHM/li_wf_lld\"
    \"$CLANG\" -O0 -fuse-ld=lld -no-pie \"$ROOT/head/tests/wavefront/values/local_init.c\" \"$ROOT/head/tests/wavefront/values/local_init_main.c\" -o \"$SHM/li_ref_lld\"
    diff -u <(\"$SHM/li_ref_lld\") <(\"$SHM/li_wf_lld\")
    echo 'PASS: ld.lld local_init byte-equal vs clang -O0' | tee -a \"$GATES_OUT/extra_checks.log\"
    rm -rf \"$SHM\"
"

echo "=== C. OBJECT .text SIZE & PARITY CENSUS ==="
run_locked obj_census "wf #5275 final object .text census" 90 "$SELF" --step step_obj_census

echo "=== D. 3-PLACEMENT PAIRED COLD A/B (7 CORPORA x 3 PLACEMENTS x 15 ROUNDS) ==="
for c in raddbg sqlite3 lnk radbin shell lua musl; do
    echo "--- paired A/B: $c ---"
    run_locked "pair_$c" "wf #5275 final 3-placement paired A/B: $c" 180 "$SELF" --step step_pair_corpus "$c"
done

echo "=== E. --perf-stages 5 (5 SINGLE-TU CORPORA) ==="
run_locked perf_stages "wf #5275 final --perf-stages 5" 120 "$SELF" --step step_perf_stages

echo "=== F. COLD 4-PMC PERF STAT ON RADDBG (100.00% RUNNING SHARE) ==="
run_locked perf_stat_raddbg "wf #5275 final 4-PMC perf stat raddbg" 90 "$SELF" --step step_perf_stat_raddbg

echo "=== G. PERF RECORD CYCLES:U SYMBOL PROFILE ON RADDBG (20x LOOP) ==="
run_locked perf_rec_raddbg "wf #5275 final perf record cycles:u raddbg" 90 "$SELF" --step step_perf_rec_raddbg

echo "=== H. RUNTIME PARITY (<= 2% GATE) ON RADBIN & SQLITE3 SPEEDTEST1 ==="
run_locked runtime_parity "wf #5275 runtime parity radbin & speedtest1" 120 "$SELF" --step step_runtime_parity

echo "=== ALL_FINAL_5275_COMPLETE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="

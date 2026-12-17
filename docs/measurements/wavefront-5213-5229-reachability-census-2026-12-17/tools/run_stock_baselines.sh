#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5213-5229/scripts/common.sh

WF="$ROOT/bin/buster-wf-stock"
WFCC="$ROOT/bin/buster-wf-cc-stock"
WFB="$ROOT/bin/wf_bench"
TMP_OUT="/dev/shm/census5213_base"
mkdir -p "$TMP_OUT"
trap "rm -rf \"$TMP_OUT\"" EXIT

# Provenance
{
    echo "date_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "host=$(uname -n)"
    echo "kernel=$(uname -a)"
    echo "buster_head=$(git -C "$ROOT/buster" rev-parse HEAD)"
    echo "buster_subject=$(git -C "$ROOT/buster" log -1 --format=%s)"
    echo "clang_path=$CLANG"
    echo "clang_version=$("$CLANG" --version | head -n 1)"
    echo "clang_sha256=$(sha256sum "$CLANG" | awk "{print \$1}")"
    echo "cpu2_sibling10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "perf_version=$(perf --version)"
    lscpu | grep -E "Model name|CPU\(s\)|Thread|Core|MHz|Flags" | head -n 12
} > "$ROOT/baseline/provenance.txt"

# 1. Warm --perf-stages (5 reps) on single-TU corpora
: > "$ROOT/baseline/perf_stages_stock.txt"
for name in raddbg radbin lnk sqlite3 shell sqlite3_nolib shell_nolib; do
    source "$ROOT/scripts/workloads.sh"
    echo "=== PERF-STAGES STOCK: $name ===" | tee -a "$ROOT/baseline/perf_stages_stock.txt"
    # Extract flags and input file (last arg is input file)
    nargs=${#args[@]}
    in_file="${args[$((nargs-1))]}"
    flags=("${args[@]:0:$((nargs-1))}")
    if [ -n "$wdir" ]; then
        run_locked_with_ps bash -c "cd \"$wdir\" && exec \"$WF\" --perf-stages 5 \"$in_file\" \"$TMP_OUT/${name}.o\" \"\$@\"" -- "${flags[@]}" >> "$ROOT/baseline/perf_stages_stock.txt" 2>&1
    else
        run_locked_with_ps "$WF" --perf-stages 5 "$in_file" "$TMP_OUT/${name}.o" "${flags[@]}" >> "$ROOT/baseline/perf_stages_stock.txt" 2>&1
    fi
done

# 2. Cold wf_bench (9 reps wall + 5 perf reps) on single-TU + lua33
: > "$ROOT/baseline/cold_stock_wf_bench.txt"
for name in raddbg radbin lnk sqlite3 shell sqlite3_nolib shell_nolib; do
    source "$ROOT/scripts/workloads.sh"
    echo "=== COLD WF_BENCH STOCK: $name ===" | tee -a "$ROOT/baseline/cold_stock_wf_bench.txt"
    if [ -n "$wdir" ]; then
        run_locked_with_ps bash -c "cd \"$wdir\" && exec \"$WFB\" --cpu 2 --reps 9 --perf-reps 5 -- \"$WFCC\" -c -w \"\$@\" -o \"$TMP_OUT/${name}.o\"" -- "${args[@]}" >> "$ROOT/baseline/cold_stock_wf_bench.txt" 2>&1
    else
        run_locked_with_ps "$WFB" --cpu 2 --reps 9 --perf-reps 5 -- "$WFCC" -c -w "${args[@]}" -o "$TMP_OUT/${name}.o" >> "$ROOT/baseline/cold_stock_wf_bench.txt" 2>&1
    fi
done

# Lua 33 cold wf_bench
name=lua33
source "$ROOT/scripts/workloads.sh"
mkdir -p "$TMP_OUT/lua33"
echo "=== COLD WF_BENCH STOCK: lua33 ===" | tee -a "$ROOT/baseline/cold_stock_wf_bench.txt"
run_locked_with_ps bash -c "cd \"$TMP_OUT/lua33\" && exec \"$WFB\" --cpu 2 --reps 9 --perf-reps 5 -- \"$WFCC\" -c -w \"\$@\"" -- "${args[@]}" >> "$ROOT/baseline/cold_stock_wf_bench.txt" 2>&1

# musl 1,336 cold wf_bench (wall) + direct perf stat -j -r 5 (because wf_bench pargv[256] cap)
name=musl1336
source "$ROOT/scripts/workloads.sh"
mkdir -p "$TMP_OUT/musl1336"
echo "=== COLD WF_BENCH STOCK: musl1336 ===" | tee -a "$ROOT/baseline/cold_stock_wf_bench.txt"
run_locked_with_ps bash -c "cd \"$TMP_OUT/musl1336\" && exec \"$WFB\" --cpu 2 --reps 9 --perf-reps 0 -- \"$WFCC\" -c -w \"\$@\"" -- "${args[@]}" >> "$ROOT/baseline/cold_stock_wf_bench.txt" 2>&1

echo "=== COLD PERF STAT STOCK: musl1336 ===" > "$ROOT/baseline/perf_stat_stock_musl1336.txt"
run_locked_with_ps bash -c "cd \"$TMP_OUT/musl1336\" && exec perf stat -j -r 5 -e task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -- \"$WFCC\" -c -w \"\$@\"" -- "${args[@]}" >> "$ROOT/baseline/perf_stat_stock_musl1336.txt" 2>&1

echo "DONE STOCK BASELINES"

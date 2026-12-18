#!/usr/bin/env bash
# Part 3: Standalone 9700X (-O3 -march=znver5) trace-replay microbenchmark
# Replays exact sqlite3.c and raddbg_main.c FUNC_BODY identifier lookup + scope push/pop traces.
set -euo pipefail
source "$HOME/buster-fast-bench/census-5484-v4a-zmm-locals/scripts/common.sh"

MDIR="$ROOT/results/part3_micro"
rm -rf "$MDIR"
mkdir -p "$MDIR"

# 1. Build standalone microbenchmark (-O3 -march=znver5) under exclusive.sh
run_locked "V4-A #5484 Part3 build microbench" 90 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5484-v4a-zmm-locals/scripts/common.sh"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    "$ROOT/micro/v4a_microbench.c" -o "$ROOT/bin/v4a_microbench"
'

# 2. Functional equivalence check (exact checksum match across all arms) on sqlite3 and raddbg
run_locked "V4-A #5484 Part3 verify checksums" 60 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5484-v4a-zmm-locals/scripts/common.sh"
taskset -c 2 "$ROOT/bin/v4a_microbench" --arm verify "$SHM_ROOT/traces/sqlite3.trace.bin" | tee "$ROOT/results/part3_micro/verify_sqlite3_all.txt"
taskset -c 2 "$ROOT/bin/v4a_microbench" --arm verify --val-only "$SHM_ROOT/traces/sqlite3.trace.bin" | tee "$ROOT/results/part3_micro/verify_sqlite3_val.txt"
taskset -c 2 "$ROOT/bin/v4a_microbench" --arm verify --unity "$SHM_ROOT/traces/raddbg.trace.bin" | tee "$ROOT/results/part3_micro/verify_raddbg_all.txt"
taskset -c 2 "$ROOT/bin/v4a_microbench" --arm verify --unity --val-only "$SHM_ROOT/traces/raddbg.trace.bin" | tee "$ROOT/results/part3_micro/verify_raddbg_val.txt"
'

# 3. Run 4-PMC perf stat passes (100.00% running share) for every arm on sqlite3 and raddbg!
run_bench_suite() {
    local tag="$1"
    local trace="$2"
    local iters="$3"
    shift 3
    local extra=("$@")
    local sdir="$MDIR/$tag"
    mkdir -p "$sdir"

    local arms=(load_only stock_4step stock_baked stock_binds v4_zmm16 v4_zmm32 v4_zmm16_bl v4_zmm32_bl)
    if [[ "$tag" == *_all ]]; then
        arms+=(v4_zmm16_kw v4_zmm32_kw)
    fi

    for arm in "${arms[@]}"; do
        run_locked "V4-A #5484 Part3 micro ($tag $arm)" 90 bash -c '
            set -euo pipefail
            SDIR="$1"; ARM="$2"; ITERS="$3"; TRACE="$4"; BIN="$5"; shift 5
            # Warmup once
            taskset -c 2 "$BIN" --arm "$ARM" --iters 2 "$@" "$TRACE" > /dev/null
            { echo "=== STAT1 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$SDIR/${ARM}.meta"
            taskset -c 2 perf stat -j -r 5 -o "$SDIR/${ARM}_stat1.json" \
                -e cycles:u,instructions:u,branches:u,branch-misses:u \
                -- "$BIN" --arm "$ARM" --iters "$ITERS" "$@" "$TRACE" > "$SDIR/${ARM}.out"
            { echo "=== STAT2 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$SDIR/${ARM}.meta"
            taskset -c 2 perf stat -j -r 5 -o "$SDIR/${ARM}_stat2.json" \
                -e L1-dcache-loads:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,l2_cache_req_stat.ic_dc_miss_in_l2:u \
                -- "$BIN" --arm "$ARM" --iters "$ITERS" "$@" "$TRACE" > /dev/null
            { echo "=== STAT2 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$SDIR/${ARM}.meta"
        ' _ "$sdir" "$arm" "$iters" "$trace" "$ROOT/bin/v4a_microbench" "${extra[@]}" 2> "$sdir/${arm}.err"
        echo "DONE_MICRO $tag $arm"
    done
}

# All FUNC_BODY identifier lookups (sqlite3: 178K/iter x 200 = 35.7M; raddbg: 457K/iter x 60 = 27.4M)
run_bench_suite sqlite3_all "$SHM_ROOT/traces/sqlite3.trace.bin" 200
run_bench_suite raddbg_all  "$SHM_ROOT/traces/raddbg.trace.bin"  60 --unity
# Pre-filtered value-resolution lookups only (locals+params+globals+funcs+enums+typedefs, zero skipped-token branches!)
run_bench_suite sqlite3_val "$SHM_ROOT/traces/sqlite3.trace.bin" 300 --val-only
run_bench_suite raddbg_val  "$SHM_ROOT/traces/raddbg.trace.bin"  100 --unity --val-only

echo "ALL_PART3_MICRO_DONE"

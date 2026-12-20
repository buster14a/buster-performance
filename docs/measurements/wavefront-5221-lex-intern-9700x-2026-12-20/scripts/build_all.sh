#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5221-neon/scripts/common.sh"

LOG="$ROOT/logs/build.log"
: > "$LOG"

run_locked "Wavefront #5221 9700X build stock + exp1/drop2nd/masked16 (3 placements)" 240 "$LOG" bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/5221-neon/scripts/common.sh"
LOG="$ROOT/logs/build.log"
log_host_snap "build_before" "$LOG"

BIN="$ROOT/bin"
mkdir -p "$BIN" "$DENSE_DIR" "$ROOT/results"

# 1. Build dense C17 fixture generator and generate exact pinned fixtures
"$CLANG" -std=c17 -O2 -Wall -Wextra -Werror "$ROOT/scripts/gen_dense_fixtures.c" -o "$BIN/gen_dense_fixtures"
"$BIN/gen_dense_fixtures" "$DENSE_DIR/dense_punct.c" "$DENSE_DIR/mixed_density.c"
sha256sum "$DENSE_DIR/dense_punct.c" "$DENSE_DIR/mixed_density.c" > "$ROOT/results/dense_fixtures.sha256"

# Helper to build wf_cc (static) and wf_driver (-lm) across 3 intra-page hot placements (0, 1040, 2080)
CFLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror)
CC_LDFLAGS=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)

pids=()
# Unmodified stock wf_cc from clean src/
for pad in 0 1040 2080; do
    "$CLANG" "${CFLAGS[@]}" -DBUSTER_WF_HOT_PAD_BYTES="$pad" -I"$ROOT/src/src" \
        "${CC_LDFLAGS[@]}" "$ROOT/src/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-stock-p$pad" &
    pids+=($!)
done
# guard16 wf_cc (3 placements) and masked16 wf_cc (p0) from src_bench/
for pad in 0 1040 2080; do
    "$CLANG" "${CFLAGS[@]}" -DBUSTER_5221_MODE=1 -DBUSTER_WF_HOT_PAD_BYTES="$pad" -I"$ROOT/src_bench/src" \
        "${CC_LDFLAGS[@]}" "$ROOT/src_bench/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-guard16-p$pad" &
    pids+=($!)
done
"$CLANG" "${CFLAGS[@]}" -DBUSTER_5221_MODE=3 -DBUSTER_WF_HOT_PAD_BYTES=0 -I"$ROOT/src_bench/src" \
    "${CC_LDFLAGS[@]}" "$ROOT/src_bench/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-masked16-p0" &
pids+=($!)

for pid in "${pids[@]}"; do wait "$pid"; done

# Build wf_driver (--perf-stages 5-pass + --lex-only-perf) for all 4 modes x 3 placements (12 binaries, 6 at a time)
for batch in "0:stock 1:guard16" "2:drop2nd 3:masked16"; do
    pids=()
    for pair in $batch; do
        mode="${pair%%:*}"
        name="${pair##*:}"
        for pad in 0 1040 2080; do
            "$CLANG" "${CFLAGS[@]}" -DBUSTER_5221_MODE="$mode" -DBUSTER_WF_HOT_PAD_BYTES="$pad" -I"$ROOT/src_bench/src" \
                "$ROOT/src_bench/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-stq-$name-p$pad" -lm &
            pids+=($!)
        done
    done
    for pid in "${pids[@]}"; do wait "$pid"; done
done

# Record provenance & exact wf_lex_tile_core symbol addresses / sizes / disassembly diffs
{
    echo "date_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "host=$(uname -n)"
    echo "kernel=$(uname -r)"
    echo "cpu_model=$(grep -m1 "model name" /proc/cpuinfo | cut -d: -f2- | xargs)"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "origin_main_sha=$(cat "$ROOT/ORIGIN_MAIN_SHA")"
    echo "clang_path=$CLANG"
    echo "clang_version=$("$CLANG" --version | head -n 1)"
    echo "perf_version=$(perf --version)"
    echo "perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
    echo "nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog)"
    echo "loadavg=$(cat /proc/loadavg)"
    echo "--- wf_lex_tile_core symbols (p0/p1040/p2080) ---"
    for b in buster-wf-cc-stock-p0 buster-wf-cc-stock-p1040 buster-wf-cc-stock-p2080 \
             buster-wf-cc-guard16-p0 buster-wf-cc-guard16-p1040 buster-wf-cc-guard16-p2080 \
             buster-wf-stq-stock-p0 buster-wf-stq-guard16-p0 buster-wf-stq-drop2nd-p0 buster-wf-stq-masked16-p0 \
             buster-wf-stq-stock-p1040 buster-wf-stq-stock-p2080; do
        printf "%-32s " "$b"
        nm -nS "$BIN/$b" | grep " wf_lex_tile_core$" || true
    done
} > "$ROOT/results/provenance_9700x.txt"

for name in stock guard16 drop2nd masked16; do
    objdump -d --disassemble=wf_lex_tile_core "$BIN/buster-wf-stq-$name-p0" > "$ROOT/results/wf_lex_tile_core_${name}_p0.asm"
done

log_host_snap "build_after" "$LOG"
'
cat "$ROOT/results/provenance_9700x.txt"
cat "$ROOT/results/dense_fixtures.sha256"

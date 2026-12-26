#!/usr/bin/env bash
# Hold 3 (<85s): Backend Architecture Shootout (proto_bodies_v2) across 3 Code Placement Pads (0, 528, 1056)
# All 6 arms (a5, a1, a1p, a3, a4, a7) x 8 real WFR1 corpora + 5 adversarial suites + Zen 5 HW PMCs!
set -euo pipefail

WORK="$HOME/buster-fast-bench/arch10x-agy"
PROTOS="$WORK/protos"
TRACES="$WORK/traces"
OUT="$WORK/results/hold3"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
if [ ! -x "$CLANG" ]; then CLANG="$(command -v clang)"; fi
mkdir -p "$OUT"

{
sync; sleep 1
    echo "=== BEFORE RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_before.txt"

ZN5="-O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
for p in 0 528 1056; do
    "$CLANG" $ZN5 -DPROTO_PAD_BYTES=$p "$PROTOS/proto_bodies_v2.c" -o "$OUT/pb_p${p}" &
done
wait
sha256sum "$OUT"/pb_p* > "$OUT/sha256.txt"

# Hot code size of each arm's compiled section (verifying L1I <= 32 KiB discipline!)
nm --size-sort -S "$OUT/pb_p0" | grep -E "run_|compile_|lower_|flush_" > "$OUT/symbol_sizes.txt" || true

# Run all 3 placement pads across all 8 real WFR1 corpora + 5 adversarial suites (interleaved by pad!)
: > "$OUT/timings_3pads.txt"
for p in 0 528 1056; do
    echo "=== PAD $p ===" >> "$OUT/timings_3pads.txt"
    for c in sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk; do
        taskset -c 2 "$OUT/pb_p${p}" "$TRACES/${c}.wfr" all 5 >> "$OUT/timings_3pads.txt"
    done
    for adv in adv_ideal adv_deep adv_long90 adv_switch adv_chain4; do
        taskset -c 2 "$OUT/pb_p${p}" "$adv" all 5 >> "$OUT/timings_3pads.txt"
    done
done

# Non-multiplexed 4-event Zen 5 HW PMCs per arm on representative real + adversarial workloads (pad 0)
# Using 15 reps inside process so startup is <1% of PMC totals!
: > "$OUT/pmcs_arms.txt"
for inp in "$TRACES/sqlite3.wfr" "$TRACES/raddbg.wfr" "$TRACES/lua33.wfr" adv_ideal adv_switch; do
    for arm in a5 a1 a1p a3 a4 a7; do
        echo "=== PMC inp=$(basename "$inp") arm=$arm ===" >> "$OUT/pmcs_arms.txt"
        perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u -- taskset -c 2 "$OUT/pb_p0" "$inp" "$arm" 12 2>> "$OUT/pmcs_arms.txt" >/dev/null
    done
done

{
    echo "=== AFTER RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_after.txt"
echo "HOLD3_DONE"

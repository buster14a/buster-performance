#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

mkdir -p "$OUT/part2/l1i" "$BIN/l1i"

python3 "$ROOT/scripts/make_l1i_probe.py" "$SRC" "$ROOT/l1i_src"

run_locked "p2_l1i_build_and_nm" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

# Stock reference
readelf -SW "$BIN/stock/wf_cc.o" > "$OUT/part2/l1i/sections_stock.txt"
nm -nS "$BIN/stock/wf_cc.o" > "$OUT/part2/l1i/nm_stock.txt"

for v in lut_inline_compact lut_inline_fixed lut_outofline_pm; do
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Wno-unused-function -Wno-unused-variable -Wno-unused-parameter \
        -I"$ROOT/l1i_src/$v/src" -c "$ROOT/l1i_src/$v/tools/wavefront/wf_cc.c" -o "$BIN/l1i/wf_cc_${v}.o"
    readelf -SW "$BIN/l1i/wf_cc_${v}.o" > "$OUT/part2/l1i/sections_${v}.txt"
    nm -nS "$BIN/l1i/wf_cc_${v}.o" > "$OUT/part2/l1i/nm_${v}.txt"
done

# Also disassemble representative emit sites in wf_emit_load_warm & replay arm2_emit_mop_noinline
objdump -d --disassemble=wf_emit_load_warm "$BIN/stock/wf_cc.o" > "$OUT/part2/l1i/disasm_stock_load_warm.txt"
objdump -d --disassemble=wf_emit_load_warm "$BIN/l1i/wf_cc_lut_inline_compact.o" > "$OUT/part2/l1i/disasm_lut_inline_load_warm.txt"
objdump -d --disassemble=wf_emit_load_warm "$BIN/l1i/wf_cc_lut_outofline_pm.o" > "$OUT/part2/l1i/disasm_lut_call_load_warm.txt"
objdump -d --disassemble=arm2_emit_opt_noinline "$BIN/replay/replay.o" > "$OUT/part2/l1i/disasm_arm2_emit_opt_noinline.txt"
objdump -d --disassemble=arm1_encode_flush "$BIN/replay/replay.o" > "$OUT/part2/l1i/disasm_arm1_encode.txt"

echo "=== SECTION SIZE COMPARISON (.text.wf_hot_be <= 12288 B BUDGET!) ==="
for name in stock lut_inline_compact lut_inline_fixed lut_outofline_pm; do
    echo "--- $name ---"
    grep -E "\.text\.wf_(hot_be|warm_be|hot_enc|hot_fe)" "$OUT/part2/l1i/sections_${name}.txt"
    grep -E " (wf_lower_function|wf_lower_function_body_fast|wf_eval_expr|wf_eval_direct_call_hot|wf_emit_load_warm|wf_emit_cond|wf_v4c_emit_direct_pm|wf_encode_flush)$" "$OUT/part2/l1i/nm_${name}.txt" || true
done
'

echo "PART2_L1I_COMPLETE"

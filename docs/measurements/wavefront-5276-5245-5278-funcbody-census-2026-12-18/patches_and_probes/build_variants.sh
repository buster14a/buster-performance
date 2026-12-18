#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
BIN="$DIR/bin"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

# 1. Disposable census probe tree (zero edits to src/)
rm -rf "$DIR/src_census"
cp -a "$DIR/src" "$DIR/src_census"
python3 "$DIR/scripts/apply_census_probe.py" "$DIR/src_census" "$DIR/scripts/census_probe.h"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$DIR/src_census/src" "$DIR/src_census/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-census" -lm

# 2. C statement-entropy analyzer
"$CLANG" -O3 -march=znver5 -Wall -Wextra -Werror "$DIR/scripts/wf_stmt_entropy.c" -o "$BIN/wf_stmt_entropy"

# 3. Disposable #5245 Part 1 cmov prototype tree (zero edits to src/)
rm -rf "$DIR/src_cmov"
cp -a "$DIR/src" "$DIR/src_cmov"
python3 "$DIR/scripts/apply_cmov_5245.py" "$DIR/src_cmov"
diff -u "$DIR/src/src/buster/compiler/c_wavefront_lower.c" "$DIR/src_cmov/src/buster/compiler/c_wavefront_lower.c" > "$DIR/out/cmov_5245_p1.patch" || true

# Build buster-wf-cmov-g (for --perf-stages, LBR, IBS)
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -no-pie -Wall -Wextra -Werror \
  -I"$DIR/src_cmov/src" "$DIR/src_cmov/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-cmov-g" -lm
nm -nS "$BIN/buster-wf-cmov-g" > "$DIR/out/nm_wf_cmov_g.txt"

# Build buster-wf-cc-cmov-p{0,1040,2096} (exact production flags)
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$DIR/src_cmov/src" -c "$DIR/src_cmov/tools/wavefront/wf_cc.c" -o "$DIR/obj/wf_cc_cmov.o"
for PAD in 0 1040 2096; do
  "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$DIR/obj/pad_${PAD}.o" "$DIR/obj/wf_cc_cmov.o" -o "$BIN/buster-wf-cc-cmov-p${PAD}"
  nm -nS "$BIN/buster-wf-cc-cmov-p${PAD}" > "$DIR/out/nm_cmov_p${PAD}.txt"
done
readelf -SW "$BIN/buster-wf-cc-cmov-p0" > "$DIR/out/sections_cmov_p0.txt"

# Disassemble wf_eval_expr and wf_eval_direct_call_hot on stock vs cmov to verify ZERO branches for IDENT/INT!
llvm-objdump -d --disassemble=wf_eval_expr "$BIN/buster-wf-cc-stock-p0" > "$DIR/out/asm_stock_wf_eval_expr.txt"
llvm-objdump -d --disassemble=wf_eval_expr "$BIN/buster-wf-cc-cmov-p0" > "$DIR/out/asm_cmov_wf_eval_expr.txt"
llvm-objdump -d --disassemble=wf_eval_direct_call_hot "$BIN/buster-wf-cc-stock-p0" > "$DIR/out/asm_stock_wf_eval_direct_call_hot.txt"
llvm-objdump -d --disassemble=wf_eval_direct_call_hot "$BIN/buster-wf-cc-cmov-p0" > "$DIR/out/asm_cmov_wf_eval_direct_call_hot.txt"

echo "=== HOT_BE symbol sizes (stock vs cmov p0) ==="
grep -E " (wf_eval_expr|wf_eval_direct_call_hot|wf_lower_function_body_fast)$" "$DIR/out/nm_stock_p0.txt"
echo "--- cmov ---"
grep -E " (wf_eval_expr|wf_eval_direct_call_hot|wf_lower_function_body_fast)$" "$DIR/out/nm_cmov_p0.txt"
echo "=== .text.wf_hot_be section size ==="
grep "wf_hot_be" "$DIR/out/sections_stock_p0.txt" "$DIR/out/sections_cmov_p0.txt"

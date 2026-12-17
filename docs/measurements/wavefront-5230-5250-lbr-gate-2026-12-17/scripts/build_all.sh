#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
PADS="0 1040 2096"
LDFLAGS_CC="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"

"$CLANG" -O2 -Wall -Wextra -Werror "$DIR/src_base/tools/wavefront/wf_bench.c" -o "$DIR/bin/wf_bench" -lm
"$CLANG" -O2 -Wall -Wextra -Werror "$DIR/src_base/tools/wavefront/wf_gates.c" -o "$DIR/bin/wf_gates"
"$DIR/bin/wf_bench" --self-test

build_variant() {
  local name="$1"
  local src="$2"
  local extra="$3"
  local out="$DIR/$name"
  mkdir -p "$out"
  local cflags="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$src/src $extra"
  for pad in $PADS; do
    "$CLANG" -O2 -DWF_PAD_BYTES=$pad -c "$src/tools/wavefront/wf_pad.c" -o "$out/wf_pad_${pad}.o"
  done
  "$CLANG" $cflags -c "$src/tools/wavefront/wf_cc.c" -o "$out/wf_cc.o"
  for pad in $PADS; do
    "$CLANG" $LDFLAGS_CC "$out/wf_pad_${pad}.o" "$out/wf_cc.o" -o "$out/buster-wf-cc-p${pad}"
  done
  "$CLANG" $cflags -g -c "$src/tools/wavefront/wf_cc.c" -o "$out/wf_cc_dbg.o"
  "$CLANG" $LDFLAGS_CC "$out/wf_pad_0.o" "$out/wf_cc_dbg.o" -o "$out/buster-wf-cc-dbg"
  "$CLANG" $cflags -g "$src/tools/wavefront/wf_driver.c" -o "$out/buster-wf" -lm
  "$CLANG" $cflags -g -no-pie "$src/tools/wavefront/wf_driver.c" -o "$out/buster-wf-nopie" -lm
  nm -nS "$out/buster-wf-cc-p0" > "$DIR/results/nm_${name}_p0.txt"
  size -A "$out/buster-wf-cc-p0" > "$DIR/results/size_${name}_p0.txt"
  echo "=== Built $name ==="
  grep -E "\.text(\.wf_hot_be|\.wf_warm_be|\.wf_hot_enc|\.unlikely)?" "$DIR/results/size_${name}_p0.txt" || true
  grep -E " (wf_lower_function|wf_eval_expr|wf_lower_function_body_fast|wf_stmt_local_decl_warm|wf_scan_addr_taken_cold)$" "$DIR/results/nm_${name}_p0.txt" || true
}

build_variant base "$DIR/src_base" ""
build_variant toggle "$DIR/src_patch" ""
build_variant forced "$DIR/src_patch" "-DBUSTER_WF_FORCE_STACK_LOCALS=1"

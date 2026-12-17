#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"

mkdir -p "$BIN" "$WORK/obj" "$RAW/build"

CFLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src")
LDFLAGS=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)

run_locked "Build wf_bench + stock buster-wf-cc (3 placements)" "$RAW/build/stock_build.log" bash -c '
    set -euo pipefail
    source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
    CFLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src")
    LDFLAGS=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)

    "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
    "$BIN/wf_bench" --self-test

    "$CLANG" "${CFLAGS[@]}" -g "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf" -lm

    # Build stock wf_cc.o once, then link at 3 WF_PAD_BYTES placements
    "$CLANG" "${CFLAGS[@]}" -c "$SRC/tools/wavefront/wf_cc.c" -o "$WORK/obj/wf_cc_stock.o"
    for pad in 0 1040 2096; do
        "$CLANG" -O2 -c -DWF_PAD_BYTES=$pad "$SRC/tools/wavefront/wf_pad.c" -o "$WORK/obj/pad_${pad}.o"
        "$CLANG" "${LDFLAGS[@]}" "$WORK/obj/pad_${pad}.o" "$WORK/obj/wf_cc_stock.o" -o "$BIN/buster-wf-cc-stock-p${pad}"
    done
    ln -sf buster-wf-cc-stock-p0 "$BIN/buster-wf-cc"

    # Also check clang -v linker used
    "$CLANG" -static -Wl,--version -xc /dev/null -o /dev/null 2>&1 | head -n 5 || true
    ls -la "$BIN"/buster-wf-cc-stock-* "$BIN/buster-wf" "$BIN/wf_bench"
'

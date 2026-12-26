#!/usr/bin/env bash
# Hold 1 on benchpress: stage pinned wavefront-inputs + build main & census drivers with CI Clang 23.1.4.
set -euo pipefail

WORK="$HOME/buster-fast-bench/6506-agy"
SRC="$WORK/src-main"
BIN="$WORK/bin"
IN="$WORK/wavefront-inputs"
mkdir -p "$BIN" "$WORK/out"

CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
if [ ! -x "$CLANG" ]; then
    echo "ERROR: pinned benchpress-clang not found" >&2
    exit 1
fi
"$CLANG" --version | head -n 2

# 1. Stage pinned wavefront-inputs if not already staged
if [ ! -d "$IN/raddebugger/src" ] || [ ! -d "$IN/corpus/sqlite" ] || [ ! -d "$IN/corpus/libc/musl" ]; then
    "$CLANG" -O2 "$SRC/tools/ci/fetch-pinned.c" -o "$BIN/fetch-pinned"
    ( cd "$SRC" && "$BIN/fetch-pinned" wavefront "$IN" )
fi

# 2. Exact znver5 flags from build.sh print-host-flags & drivers.flags
mapfile -d '' -t ZEN5 < <(cd "$SRC" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
echo "ZEN5: ${ZEN5[*]}"

CC_COMPILE=(-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror \
    -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 \
    -mllvm -two-entry-phi-node-folding-threshold=16 \
    -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie)

# Build uninstrumented buster-wf-cc and buster-wf
"$CLANG" "${ZEN5[@]}" "${CC_COMPILE[@]}" -I"$SRC/src" "$SRC/tools/wavefront/wf_cc.c" \
    -o "$BIN/buster-wf-cc" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
"$CLANG" -g "${ZEN5[@]}" "${CC_COMPILE[@]}" -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" \
    -o "$BIN/buster-wf" -no-pie -lm

# Patch throwaway copy and build buster-wf-cc-census (-no-pie so glibc is live for rdpmc/malloc/fprintf)
python3 "$WORK/patch_census6506.py" "$SRC" "$WORK/fsk6506.h" "$WORK/src-census"
"$CLANG" "${ZEN5[@]}" "${CC_COMPILE[@]}" -DBUSTER_WF_LIBC_SYSCALLS=1 -I"$WORK/src-census/src" \
    "$WORK/src-census/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-census" -no-pie

sha256sum "$BIN/buster-wf-cc" "$BIN/buster-wf" "$BIN/buster-wf-cc-census" > "$WORK/out/bins.sha256"
cat "$WORK/out/bins.sha256"
echo "BUILD_CENSUS_OK"

#!/usr/bin/env bash
# Builds the census driver (stock tree + address-map dump at exit) on the 9700X. Run under exclusive.sh.
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-facts-01TiDLns"
SRC="$WORK/src"; BIN="$WORK/bin"; RAW="$WORK/raw"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$BIN" "$RAW"
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -I"$SRC/src" "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-map"
"$CLANG" -O2 -Wall -Wextra -Werror "$WORK/parrun.c" -o "$BIN/parrun"
nm -nS "$BIN/buster-wf-cc-map" > "$RAW/nm.txt"
readelf -SW "$BIN/buster-wf-cc-map" > "$RAW/sections.txt"
sha256sum "$BIN/buster-wf-cc-map" "$BIN/parrun" > "$RAW/binary_sha256.txt"
{ "$CLANG" --version | head -n 2; perf --version; uname -a; echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"; echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"; echo "thp=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"; echo "aslr=$(cat /proc/sys/kernel/randomize_va_space)"; echo "paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"; } > "$RAW/toolchain.txt"
echo BUILD_COMPLETE

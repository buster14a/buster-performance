#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
BIN="$WORK/bin"
RAW="$WORK/raw"
mkdir -p "$BIN" "$RAW" "$WORK/corpora" "$WORK/out"

ln -sfn /home/david/buster-fast-bench/census-5290-5258/corpora/rad "$WORK/corpora/rad"
ln -sfn /home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8 "$WORK/corpora/lua-5.4.8"
cp -f /home/david/buster-fast-bench/census-5491-fb-semantic-bmiss/corpora/lua33.list "$WORK/corpora/lua33.list"
cp -f /home/david/buster-fast-bench/census-5491-fb-semantic-bmiss/corpora/musl1336.list "$WORK/corpora/musl1336.list"

# Prepare disposable patched copy src_c1 (leaving src/ untouched clean origin/main)
rm -rf "$WORK/src_c1"
cp -a "$WORK/src" "$WORK/src_c1"
cp -f "$WORK/scripts/c5505_census.h" "$WORK/src_c1/src/buster/compiler/c5505_census.h"
python3 "$WORK/scripts/apply_census.py"

# 1. Stock production buster-wf-cc (clean origin/main)
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static \
  -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
  -I"$WORK/src/src" "$WORK/src/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc"

# 2. Stock wf_cc.o section sizes
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$WORK/src/src" -c "$WORK/src/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_stock.o"
readelf -SW "$BIN/wf_cc_stock.o" > "$RAW/wf_cc_stock_sections.txt"

# 3. Stock buster-wf and wf_bench
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -no-pie \
  -I"$WORK/src/src" "$WORK/src/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf" -lm
"$CLANG" -O2 -Wall -Wextra -Werror "$WORK/src/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm

# 4. Part 1 passive census binary (normal main entry so stdio/getenv work; identical lowering code)
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$WORK/src_c1/src" "$WORK/src_c1/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc-c1"

# 5. Standalone link kernel microbenchmark + code size report
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  "$WORK/scripts/bench_link_kernels.c" -o "$BIN/bench_link_kernels"
nm -nS "$BIN/bench_link_kernels" | grep -E "run_link" > "$RAW/bench_link_kernels_nm.txt"

echo "BUILD_PART1_OK"

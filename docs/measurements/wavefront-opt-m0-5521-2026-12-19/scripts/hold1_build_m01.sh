#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
REPO="$DIR/repo"
BIN="$DIR/bin"
OUT="$DIR/out"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src"
SPEEDTEST="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
"$CI_CLANG" --version | head -n 2
sha256sum "$CORPUS/sqlite/sqlite3.c" "$SPEEDTEST"

echo "=== BUILD TOOLS (znver5) ==="
"$CI_CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$REPO/src" "$REPO/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf" -lm
"$CI_CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$REPO/src" -c "$REPO/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc.o"
for pad in 0 1040 2096; do
    "$CI_CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$REPO/tools/wavefront/wf_pad.c" -o "$BIN/pad_${pad}.o"
    "$CI_CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$BIN/pad_${pad}.o" "$BIN/wf_cc.o" -o "$BIN/buster-wf-cc-p${pad}"
done
cp -f "$BIN/buster-wf-cc-p0" "$BIN/buster-wf-cc"
"$CI_CLANG" -O2 -Wall -Wextra -Werror "$REPO/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
"$CI_CLANG" -O2 -Wall -Wextra -Werror "$REPO/tools/wavefront/wf_opt_bench.c" -o "$BIN/wf_opt_bench" -lm

echo "=== SECTION SIZES (.text.wf_*) ==="
readelf -SW "$BIN/wf_cc.o" | grep -E "Name|\.text" | tee "$OUT/wf_cc_sections.txt"

echo "=== SELF-TESTS ==="
"$BIN/wf_bench" --self-test
"$BIN/wf_opt_bench" --self-test
"$BIN/buster-wf" --test

echo "=== FULL M0.1 CHECK (ALL 4 SUITES ON 9700X) ==="
"$BIN/wf_opt_bench" --check-m0 --repo "$REPO" --clang "$CI_CLANG" --wf-cc "$BIN/buster-wf-cc" \
    --host-arch znver5 --sqlite "$CORPUS/sqlite" --speedtest "$SPEEDTEST" --lua "$LUA_SRC" \
    --tmp /dev/shm/wf_m01_check | tee "$OUT/m01_check.txt"

echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10

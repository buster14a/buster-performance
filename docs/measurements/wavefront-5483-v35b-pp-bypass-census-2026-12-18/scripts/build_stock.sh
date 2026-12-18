#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"

# Prepare disposable shift=15 source tree (zero edits to src/)
rm -rf "$ROOT/src-shift15"
cp -a "$ROOT/src" "$ROOT/src-shift15"
sed -i 's/#define BUSTER_WF_T1_UNITY_SHIFT 16u/#define BUSTER_WF_T1_UNITY_SHIFT 15u/' \
    "$ROOT/src-shift15/src/buster/compiler/c_wavefront_base.h"

# Hold 1: Build stock binaries + shift=15 control + wf_bench + provenance
run_locked "Census #5483 V3.5-B build stock + shift15 binaries" 180 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
SRC="$ROOT/src"
BIN="$ROOT/bin"
mkdir -p "$BIN" "$ROOT/results" "$ROOT/logs"

"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_stock.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$BIN/wf_cc_stock.o" -o "$BIN/buster-wf-cc-stock"

"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_stock_g.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$BIN/wf_cc_stock_g.o" -o "$BIN/buster-wf-cc-stock-g"

"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-stock" -lm
"$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm

# Disposable shift=15 unity T1M control (#5371 separation)
S15="$ROOT/src-shift15"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$S15/src" -c "$S15/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_shift15_g.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$BIN/wf_cc_shift15_g.o" -o "$BIN/buster-wf-cc-shift15-g"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$S15/src" "$S15/tools/wavefront/wf_driver.c" -o "$BIN/buster-wf-shift15" -lm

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
    echo "perf_event_max_sample_rate=$(cat /proc/sys/kernel/perf_event_max_sample_rate)"
    echo "loadavg=$(cat /proc/loadavg)"
    echo "--- top processes ---"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} > "$ROOT/results/provenance.txt"

nm -nS "$BIN/buster-wf-cc-stock-g" | grep -E " (wf_pp_|wf_intern_|wf_lex_|wf_handle_directive|wf_hdr_|wf_structure_tile|wf_compile_)" > "$ROOT/results/nm_stock_g.txt"
readelf -SW "$BIN/buster-wf-cc-stock" | grep -E "Name|\.text" > "$ROOT/results/sections_stock.txt"

objcopy -O binary -j .text -j .text.wf_hot_fe -j .text.wf_warm_fe -j .text.wf_hot_be -j .text.wf_warm_be -j .text.wf_hot_enc "$BIN/buster-wf-cc-stock" "$BIN/stock.code.bin"
objcopy -O binary -j .text -j .text.wf_hot_fe -j .text.wf_warm_fe -j .text.wf_hot_be -j .text.wf_warm_be -j .text.wf_hot_enc "$BIN/buster-wf-cc-stock-g" "$BIN/stock_g.code.bin"
sha256sum "$BIN/stock.code.bin" "$BIN/stock_g.code.bin" >> "$ROOT/results/provenance.txt"
cmp "$BIN/stock.code.bin" "$BIN/stock_g.code.bin" && echo "CODE_IDENTICAL=YES" >> "$ROOT/results/provenance.txt" || echo "CODE_IDENTICAL=NO" >> "$ROOT/results/provenance.txt"
rm -f "$BIN/stock.code.bin" "$BIN/stock_g.code.bin"
' 2> "$ROOT/logs/build_stock.err"

# Hold 2: Compile all 7 corpora with stock buster-wf-cc and record SHA-256 baseline (1,374 .o)
run_locked "Census #5483 V3.5-B stock 7-corpus reference SHA-256" 180 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
BIN="$ROOT/bin/buster-wf-cc-stock"
rm -rf "$SHM_ROOT/ref_o"
mkdir -p "$SHM_ROOT/ref_o"/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}
: > "$ROOT/results/ref_objects.sha256"

for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    OUTDIR="$SHM_ROOT/ref_o/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        (cd "$CORP_CWD" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o")
        (cd "$OUTDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$ROOT/results/ref_objects.sha256"
    else
        (cd "$OUTDIR" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$OUTDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$ROOT/results/ref_objects.sha256"
    fi
done
echo "Total ref objects: $(wc -l < "$ROOT/results/ref_objects.sha256")"
rm -rf "$SHM_ROOT/ref_o"
' 2> "$ROOT/logs/ref_objects.err"

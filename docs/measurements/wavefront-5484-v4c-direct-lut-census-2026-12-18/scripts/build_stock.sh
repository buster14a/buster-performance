#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

mkdir -p "$BIN/stock" "$OUT/stock"

# 1. Build wf_bench
run_locked "build_wf_bench" "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm

# 2. Build stock buster-wf-cc (p0, p1040, p2096)
run_locked "build_stock_cc" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" \
    -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/stock/wf_cc.o"
for pad in 0 1040 2096; do
    "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$SRC/tools/wavefront/wf_pad.c" -o "$BIN/stock/pad_${pad}.o"
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$BIN/stock/pad_${pad}.o" "$BIN/stock/wf_cc.o" -o "$BIN/stock/buster-wf-cc-p${pad}"
done
readelf -SW "$BIN/stock/buster-wf-cc-p0" > "$OUT/stock/readelf_sections_p0.txt"
nm -nS "$BIN/stock/buster-wf-cc-p0" > "$OUT/stock/nm_all_p0.txt"
'

# 3. Build stock buster-wf-cc-p0-g1 (-gline-tables-only, verify 100% identical .text & custom text sections)
run_locked "build_stock_cc_g1" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" \
    -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/stock/wf_cc_g1.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$BIN/stock/pad_0.o" "$BIN/stock/wf_cc_g1.o" -o "$BIN/stock/buster-wf-cc-p0-g1"
{
    for sec in .text .text.wf_hot_be .text.wf_warm_be .text.wf_hot_enc .text.unlikely; do
        objcopy -O binary -j "$sec" "$BIN/stock/buster-wf-cc-p0" "$BIN/stock/p0${sec}.bin" 2>/dev/null || true
        objcopy -O binary -j "$sec" "$BIN/stock/buster-wf-cc-p0-g1" "$BIN/stock/p0g1${sec}.bin" 2>/dev/null || true
        if [ -s "$BIN/stock/p0${sec}.bin" ]; then
            cmp "$BIN/stock/p0${sec}.bin" "$BIN/stock/p0g1${sec}.bin"
            h=$(sha256sum "$BIN/stock/p0${sec}.bin" | awk "{print \$1}")
            sz=$(stat -c %s "$BIN/stock/p0${sec}.bin")
            echo "IDENTICAL $sec bytes=$sz sha256=$h"
        fi
    done
    sha256sum "$BIN/stock/buster-wf-cc-p0" "$BIN/stock/buster-wf-cc-p0-g1"
} | tee "$OUT/stock/g1_text_identity.txt"
'

# 4. Build stock buster-wf (--perf-stages driver)
run_locked "build_stock_driver" "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/stock/buster-wf" -lm

# 5. Record provenance + stock 1,374-file reference SHA256
run_locked "stock_provenance_and_ref" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
{
    echo "date_utc=$(date -u -Is)"
    echo "host=$(uname -a)"
    echo "cpu_model=$(lscpu | grep "Model name" | sed "s/.*: *//")"
    echo "cpu10_online=$(cat /sys/devices/system/cpu/cpu10/online)"
    echo "cpu2_governor=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)"
    echo "thp_enabled=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
    echo "thp_defrag=$(cat /sys/kernel/mm/transparent_hugepage/defrag)"
    echo "clang_version=$("$CLANG" --version | head -n 1)"
    echo "perf_version=$(perf --version)"
    echo "buster_origin_main=7f1761797f1a376b64c110ab54564ecd5de44624"
} | tee "$OUT/provenance.txt"

tmp="/dev/shm/wf_v4c_ref_$$"
mkdir -p "$tmp"
> "$OUT/ref_o_sha256.txt"
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    compile_corpus_one "$BIN/stock/buster-wf-cc-p0" "$c" "$tmp/$c"
    (cd "$tmp/$c" && find . -name "*.o" -type f | LC_ALL=C sort | xargs sha256sum | sed "s|  \\./|  $c/|") >> "$OUT/ref_o_sha256.txt"
done
wc -l "$OUT/ref_o_sha256.txt"
rm -rf "$tmp"
'

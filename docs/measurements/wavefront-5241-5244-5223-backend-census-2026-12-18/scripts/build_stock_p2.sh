#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

run_locked "build_stock_cc_g1" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" \
    -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/stock/wf_cc_g1.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$BIN/stock/pad_0.o" "$BIN/stock/wf_cc_g1.o" -o "$BIN/stock/buster-wf-cc-p0-g1"
objcopy -O binary -j .text "$BIN/stock/buster-wf-cc-p0" "$BIN/stock/p0.text"
objcopy -O binary -j .text "$BIN/stock/buster-wf-cc-p0-g1" "$BIN/stock/p0g1.text"
sha256sum "$BIN/stock/p0.text" "$BIN/stock/p0g1.text"
cmp "$BIN/stock/p0.text" "$BIN/stock/p0g1.text" && echo "G1_TEXT_IDENTICAL_OK" || echo "G1_TEXT_DIFF"
'

run_locked "build_stock_driver" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
build_wf_driver_variant "$SRC" "$BIN/stock/buster-wf" ""
'

run_locked "stock_provenance_and_ref" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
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
    echo "buster_origin_main=b8f097da6f4937499514a7a40a79bbbe9b19a097"
} > "$OUT/provenance.txt"
cat "$OUT/provenance.txt"

tmp="/dev/shm/wf_ref_$$"
mkdir -p "$tmp"
> "$OUT/ref_o_sha256.txt"
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    compile_corpus_one "$BIN/stock/buster-wf-cc-p0" "$c" "$tmp/$c"
    (cd "$tmp/$c" && find . -name "*.o" -type f | LC_ALL=C sort | xargs sha256sum | sed "s|  \\./|  $c/|") >> "$OUT/ref_o_sha256.txt"
done
wc -l "$OUT/ref_o_sha256.txt"
rm -rf "$tmp"
'

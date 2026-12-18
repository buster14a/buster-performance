#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

# 1. Build wf_bench
run_locked "build_wf_bench" "$CLANG" -O2 -Wall -Wextra -Werror "$SRC/tools/wavefront/wf_bench.c" -o "$BIN/wf_bench" -lm
run_locked "test_wf_bench" "$BIN/wf_bench" --self-test

# 2. Build stock buster-wf-cc (3 placements)
run_locked "build_stock_cc" bash -c "source $ROOT/scripts/common.sh && build_wf_cc_variant '$SRC' '$BIN/stock' '' 1"

# 3. Build stock buster-wf-cc-g (with -g, verified byte-identical .text to p0)
run_locked "build_stock_cc_g" bash -c "
source $ROOT/scripts/common.sh
mkdir -p '$BIN/stock'
'$CLANG' -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I'$SRC/src' \
    -c '$SRC/tools/wavefront/wf_cc.c' -o '$BIN/stock/wf_cc_g.o'
'$CLANG' -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    '$BIN/stock/pad_0.o' '$BIN/stock/wf_cc_g.o' -o '$BIN/stock/buster-wf-cc-p0-g'
objcopy -O binary -j .text '$BIN/stock/buster-wf-cc-p0' '$BIN/stock/p0.text'
objcopy -O binary -j .text '$BIN/stock/buster-wf-cc-p0-g' '$BIN/stock/p0g.text'
sha256sum '$BIN/stock/p0.text' '$BIN/stock/p0g.text'
cmp '$BIN/stock/p0.text' '$BIN/stock/p0g.text' && echo 'TEXT_IDENTICAL_OK'
"

# 4. Build stock buster-wf (--perf-stages driver)
run_locked "build_stock_driver" bash -c "source $ROOT/scripts/common.sh && build_wf_driver_variant '$SRC' '$BIN/stock/buster-wf' ''"

# 5. Record provenance & verify stock compiles all 7 corpora cleanly
run_locked "stock_provenance_and_ref" bash -c "
source $ROOT/scripts/common.sh
{
    echo 'date_utc='\"\$(date -u -Is)\"
    echo 'host='\"\$(uname -a)\"
    echo 'cpu_model='\"\$(lscpu | grep 'Model name' | sed 's/.*: *//')\"
    echo 'cpu10_online='\"\$(cat /sys/devices/system/cpu/cpu10/online)\"
    echo 'cpu2_governor='\"\$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)\"
    echo 'thp_enabled='\"\$(cat /sys/kernel/mm/transparent_hugepage/enabled)\"
    echo 'thp_defrag='\"\$(cat /sys/kernel/mm/transparent_hugepage/defrag)\"
    echo 'clang_version='\"\$('$CLANG' --version | head -n 1)\"
    echo 'perf_version='\"\$(perf --version)\"
    echo 'buster_origin_main=b8f097da6f4937499514a7a40a79bbbe9b19a097'
} > '$OUT/provenance.txt'
cat '$OUT/provenance.txt'

tmp=/dev/shm/wf_ref_$$
mkdir -p \"\$tmp\"
> '$OUT/ref_o_sha256.txt'
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    compile_corpus_one '$BIN/stock/buster-wf-cc-p0' \"\$c\" \"\$tmp/\$c\"
    (cd \"\$tmp/\$c\" && find . -name '*.o' -type f | LC_ALL=C sort | xargs sha256sum | sed \"s|  \\./|  \$c/|\") >> '$OUT/ref_o_sha256.txt'
done
wc -l '$OUT/ref_o_sha256.txt'
rm -rf \"\$tmp\"
"

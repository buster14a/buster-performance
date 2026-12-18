#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

python3 "$ROOT/scripts/make_5304_noguard.py" "$ROOT/src_c_5304" "$ROOT/src_c_5304_ng"

run_locked "c_build_ng" bash -euo pipefail -c "
    source $ROOT/scripts/common.sh
    build_wf_cc_variant '$ROOT/src_c_5304_ng' '$BIN/c_5304_ng' '' 1
"

run_locked "c_parity_ng" bash -euo pipefail -c '
    source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
    verify_o_parity_all7 "$BIN/stock/buster-wf-cc-p0" "$BIN/c_5304_ng/buster-wf-cc-p0" "c_5304_ng" | tee "$OUT/part_c/parity_c_5304_ng.txt"
'

run_locked "c_pmc_ng" bash -euo pipefail -c "
    source $ROOT/scripts/common.sh
    cc='$BIN/c_5304_ng/buster-wf-cc-p0'
    ev='cycles:u,cycles:k,minor-faults,dTLB-load-misses:u'
    for spec in 'raddbg:../src/raddbg/raddbg_main.c' 'radbin:../src/radbin/radbin_main.c' 'lnk:../src/linker/lnk.c'; do
        IFS=: read -r c src_rel <<< \"\$spec\"
        tmp=/dev/shm/wf_c_pmc_ng_\${c}_\$\$
        mkdir -p \"\$tmp\"
        (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_c/pmc_c_5304_ng_'\${c}'.json' -- \"\$cc\" \"\${RAD_FLAGS[@]}\" \"\$src_rel\" -o \"\$tmp/o.o\")
        t0=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        for i in 1 2 3 4 5; do
            (cd \"\$RAD_BUILD\" && taskset -c 2 \"\$cc\" \"\${RAD_FLAGS[@]}\" \"\$src_rel\" -o \"\$tmp/o.o\")
        done
        t1=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
        echo \"variant=c_5304_ng corpus=\$c runs=5 thp_fault_alloc_delta=\$((t1 - t0)) per_run=\$(python3 -c \"print((\$t1-\$t0)/5.0)\")\" > '$OUT/part_c/thp_c_5304_ng_'\${c}'.txt'
        rm -rf \"\$tmp\"
    done
"

run_locked "c_krec_ng" bash -euo pipefail -c "
    source $ROOT/scripts/common.sh
    cc='$BIN/c_5304_ng/buster-wf-cc-p0'
    for spec in 'raddbg:50:../src/raddbg/raddbg_main.c' 'radbin:80:../src/radbin/radbin_main.c' 'lnk:80:../src/linker/lnk.c'; do
        IFS=: read -r c nreps src_rel <<< \"\$spec\"
        tmp=/dev/shm/wf_c_krec_ng_\${c}_\$\$
        mkdir -p \"\$tmp\"
        pd=\"\$tmp/perf.data\"
        (cd \"\$RAD_BUILD\" && taskset -c 2 perf record -e cycles:k -c 200003 -o \"\$pd\" -- bash -c \"source $ROOT/scripts/common.sh; for i in \\\$(seq 1 \$nreps); do \\\"\\\$1\\\" \\\"\\\${RAD_FLAGS[@]}\\\" \\\"\\\$2\\\" -o \\\"\\\$3/o.o\\\"; done\" _ \"\$cc\" \"\$src_rel\" \"\$tmp\")
        thr=\$(perf report -i \"\$pd\" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
        echo \"PERF_RECORD_THROTTLE=\$thr\" > '$OUT/part_c/krec_c_5304_ng_'\${c}'_throttle.txt'
        perf report -i \"\$pd\" --stdio --no-children --percent-limit 0.5 > '$OUT/part_c/krec_c_5304_ng_'\${c}'_report.txt' 2>/dev/null
        rm -rf \"\$tmp\"
    done
"

for pad in 0 1040 2096; do
    for c in raddbg radbin lnk; do
        src_rel='../src/raddbg/raddbg_main.c'
        [ "$c" = "radbin" ] && src_rel='../src/radbin/radbin_main.c'
        [ "$c" = "lnk" ] && src_rel='../src/linker/lnk.c'
        tmp="/dev/shm/wf_c_pairng_${c}_p${pad}"
        mkdir -p "$tmp/st" "$tmp/p5304" "$tmp/png"
        run_locked "c_pairng_${c}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/part_c/pairng_${c}_p${pad}.raw" --pair -- \
            stock     "$BIN/stock/buster-wf-cc-p${pad}"     "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/st/o.o" ::: \
            c_5304    "$BIN/c_5304/buster-wf-cc-p${pad}"    "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/p5304/o.o" ::: \
            c_5304_ng "$BIN/c_5304_ng/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/png/o.o" \
            | tee "$OUT/part_c/pairng_${c}_p${pad}.txt"
        rm -rf "$tmp"
    done
done

echo "=== NG THROTTLE CHECK ==="
grep . "$OUT/part_c/krec_c_5304_ng_"*_throttle.txt
echo "=== NG THP CHECK ==="
cat "$OUT/part_c/thp_c_5304_ng_"*.txt
echo "PART_C_NG_COMPLETE"

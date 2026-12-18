#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

mkdir -p "$OUT/part_c"

# 1. Generate & build disposable src_c probe
python3 "$ROOT/scripts/make_probe_c.py" "$SRC" "$ROOT/src_c"
run_locked "c_build_probe" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
build_wf_cc_variant "$ROOT/src_c" "$BIN/c_probe" "" 0
'

# 2. Verify 100% SHA-256 .o parity across all 7 corpora + capture C probe counts (~3s hold)
run_locked "c_parity_and_probe" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
verify_o_parity_all7 "$BIN/stock/buster-wf-cc-p0" "$BIN/c_probe/buster-wf-cc" "c_probe" | tee "$OUT/part_c/parity_probe.txt"
tmp="/dev/shm/wf_c_probe_$$"
mkdir -p "$tmp"
> "$OUT/part_c/c_probe_all7.txt"
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    echo "=== CORPUS $c ===" >> "$OUT/part_c/c_probe_all7.txt"
    compile_corpus_one "$BIN/c_probe/buster-wf-cc" "$c" "$tmp/$c" 2>> "$OUT/part_c/c_probe_all7.txt"
done
rm -rf "$tmp"
'
cat "$OUT/part_c/c_probe_all7.txt"

# 3. Generate & build real disposable #5304 variants (packed THP, stock 4K, packed 4K) at 3 placements
python3 "$ROOT/scripts/make_5304_variants.py" "$SRC" "$ROOT/src_c_5304" "$ROOT/src_c_4k" "$ROOT/src_c_5304_4k"
for spec in "c_5304:$ROOT/src_c_5304" "c_4k:$ROOT/src_c_4k" "c_5304_4k:$ROOT/src_c_5304_4k"; do
    IFS=: read -r name sdir <<< "$spec"
    run_locked "c_build_${name}" bash -euo pipefail -c "
        source $ROOT/scripts/common.sh
        build_wf_cc_variant '$sdir' '$BIN/$name' '' 1
    "
done

# 4. Verify 100% SHA-256 .o parity across ALL 7 corpora for all 3 disposable variants (~5s hold)
run_locked "c_parity_variants" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
for name in c_5304 c_4k c_5304_4k; do
    verify_o_parity_all7 "$BIN/stock/buster-wf-cc-p0" "$BIN/$name/buster-wf-cc-p0" "$name" | tee "$OUT/part_c/parity_${name}.txt"
done
'

# 5. Measure exact /proc/vmstat thp_fault_alloc + perf stat (cycles:u, cycles:k, minor-faults, dTLB-load-misses:u)
#    across stock, c_5304, c_4k, c_5304_4k on raddbg, radbin, lnk (1 hold per variant, ~3s each!)
for v in stock c_5304 c_4k c_5304_4k; do
    cc="$BIN/stock/buster-wf-cc-p0"
    [ "$v" != "stock" ] && cc="$BIN/$v/buster-wf-cc-p0"
    run_locked "c_pmc_${v}" bash -euo pipefail -c "
        source $ROOT/scripts/common.sh
        ev='cycles:u,cycles:k,minor-faults,dTLB-load-misses:u'
        for spec in 'raddbg:../src/raddbg/raddbg_main.c' 'radbin:../src/radbin/radbin_main.c' 'lnk:../src/linker/lnk.c'; do
            IFS=: read -r c src_rel <<< \"\$spec\"
            tmp=/dev/shm/wf_c_pmc_${v}_\${c}_\$\$
            mkdir -p \"\$tmp\"
            (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_c/pmc_${v}_'\${c}'.json' -- '$cc' \"\${RAD_FLAGS[@]}\" \"\$src_rel\" -o \"\$tmp/o.o\")
            t0=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
            for i in 1 2 3 4 5; do
                (cd \"\$RAD_BUILD\" && taskset -c 2 '$cc' \"\${RAD_FLAGS[@]}\" \"\$src_rel\" -o \"\$tmp/o.o\")
            done
            t1=\$(awk '\$1==\"thp_fault_alloc\"{print \$2}' /proc/vmstat)
            echo \"variant=$v corpus=\$c runs=5 thp_fault_alloc_delta=\$((t1 - t0)) per_run=\$(python3 -c \"print((\$t1-\$t0)/5.0)\")\" > '$OUT/part_c/thp_${v}_'\${c}'.txt'
            rm -rf \"\$tmp\"
        done
    "
done

# 6. Measure kernel clear_page_erms exact cycles via perf record -e cycles:k (1 hold per variant, ~3s each!)
for v in stock c_5304 c_4k c_5304_4k; do
    cc="$BIN/stock/buster-wf-cc-p0"
    [ "$v" != "stock" ] && cc="$BIN/$v/buster-wf-cc-p0"
    run_locked "c_krec_${v}" bash -euo pipefail -c "
        source $ROOT/scripts/common.sh
        for spec in 'raddbg:50:../src/raddbg/raddbg_main.c' 'radbin:80:../src/radbin/radbin_main.c' 'lnk:80:../src/linker/lnk.c'; do
            IFS=: read -r c nreps src_rel <<< \"\$spec\"
            tmp=/dev/shm/wf_c_krec_${v}_\${c}_\$\$
            mkdir -p \"\$tmp\"
            pd=\"\$tmp/perf.data\"
            (cd \"\$RAD_BUILD\" && taskset -c 2 perf record -e cycles:k -c 200003 -o \"\$pd\" -- bash -c \"source $ROOT/scripts/common.sh; for i in \\\$(seq 1 \$nreps); do \\\"\\\$1\\\" \\\"\\\${RAD_FLAGS[@]}\\\" \\\"\\\$2\\\" -o \\\"\\\$3/o.o\\\"; done\" _ '$cc' \"\$src_rel\" \"\$tmp\")
            thr=\$(perf report -i \"\$pd\" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
            echo \"PERF_RECORD_THROTTLE=\$thr\" > '$OUT/part_c/krec_${v}_'\${c}'_throttle.txt'
            perf report -i \"\$pd\" --stdio --no-children --percent-limit 0.5 > '$OUT/part_c/krec_${v}_'\${c}'_report.txt' 2>/dev/null
            rm -rf \"\$tmp\"
        done
    "
done

# 7. 3-placement paired after-itself wf_bench --pair on raddbg, radbin, lnk (stock vs c_5304 vs c_4k vs c_5304_4k)
for pad in 0 1040 2096; do
    for c in raddbg radbin lnk; do
        src_rel='../src/raddbg/raddbg_main.c'
        [ "$c" = "radbin" ] && src_rel='../src/radbin/radbin_main.c'
        [ "$c" = "lnk" ] && src_rel='../src/linker/lnk.c'
        tmp="/dev/shm/wf_c_pair_${c}_p${pad}"
        mkdir -p "$tmp/st" "$tmp/p5304" "$tmp/p4k" "$tmp/p5304_4k"
        run_locked "c_pair_${c}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/part_c/pair_${c}_p${pad}.raw" --pair -- \
            stock     "$BIN/stock/buster-wf-cc-p${pad}"     "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/st/o.o" ::: \
            c_5304    "$BIN/c_5304/buster-wf-cc-p${pad}"    "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/p5304/o.o" ::: \
            c_4k      "$BIN/c_4k/buster-wf-cc-p${pad}"      "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/p4k/o.o" ::: \
            c_5304_4k "$BIN/c_5304_4k/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/p5304_4k/o.o" \
            | tee "$OUT/part_c/pair_${c}_p${pad}.txt"
        rm -rf "$tmp"
    done
done

echo "PART_C_COMPLETE"

#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

mkdir -p "$OUT/part1/rec" "$OUT/part1/annotate"

# Helper to run perf record + extract report, IP histogram, throttle check, and optional annotate
for spec in \
    "sqlite3:60:1009:1" \
    "shell:100:1009:0" \
    "lua33:60:1009:0" \
    "musl1336:25:4001:0" \
    "radbin:60:1009:0" \
    "lnk:50:1009:0" \
    "raddbg:25:1009:1"
do
    IFS=: read -r c nreps rdx_per do_extra <<< "$spec"
    run_locked "p1_rec_${c}" bash -euo pipefail -c '
        source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
        c="$1"; nreps="$2"; rdx_per="$3"; do_extra="$4"
        cc="$BIN/stock/buster-wf-cc-p0-g1"
        tmp="/dev/shm/wf_v4c_rec_${c}_$$"
        mkdir -p "$tmp"

        # Write small runner script inside tmp so perf record invokes it cleanly
        cat > "$tmp/run.sh" << RUNEOF
#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
cc="$cc"
tmp="$tmp"
nreps="$nreps"
case "$c" in
    sqlite3)  for i in \$(seq 1 "\$nreps"); do "\$cc" -w -c "-I\$CORPUS/sqlite" "\$CORPUS/sqlite/sqlite3.c" -o "\$tmp/o.o"; done ;;
    shell)    for i in \$(seq 1 "\$nreps"); do "\$cc" -w -c "-I\$CORPUS/sqlite" "\$CORPUS/sqlite/shell.c" -o "\$tmp/o.o"; done ;;
    lua33)    mapfile -t f < "\$LUA_LIST"; cd "\$tmp"; for i in \$(seq 1 "\$nreps"); do "\$cc" "\${LUA_FLAGS[@]}" "\${f[@]}"; done ;;
    musl1336) mapfile -t f < "\$MUSL_LIST"; cd "\$tmp"; for i in \$(seq 1 "\$nreps"); do "\$cc" "\${MUSL_FLAGS[@]}" "\${f[@]}"; done ;;
    radbin)   cd "\$RAD_BUILD"; for i in \$(seq 1 "\$nreps"); do "\$cc" "\${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "\$tmp/o.o"; done ;;
    lnk)      cd "\$RAD_BUILD"; for i in \$(seq 1 "\$nreps"); do "\$cc" "\${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "\$tmp/o.o"; done ;;
    raddbg)   cd "\$RAD_BUILD"; for i in \$(seq 1 "\$nreps"); do "\$cc" "\${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "\$tmp/o.o"; done ;;
esac
RUNEOF
        chmod +x "$tmp/run.sh"

        # Warmup once
        compile_corpus_one "$cc" "$c" "$tmp"

        rec_ev() {
            local tag="$1"; local ev="$2"; local per="$3"; local want_ann="$4"
            local pd="$tmp/${tag}.perf.data"
            taskset -c 2 perf record -q -e "$ev" -c "$per" -o "$pd" -- "$tmp/run.sh"
            local thr
            thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
            echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/part1/rec/${c}_${tag}_throttle.txt"
            perf report -i "$pd" --stdio --no-children --percent-limit 0.05 -n > "$OUT/part1/rec/${c}_${tag}_report.txt" 2>/dev/null
            perf script -i "$pd" -F comm,ip,sym 2>/dev/null | awk "\$1~/buster-wf-cc/ {cnt[\$2]++} END {for (k in cnt) printf \"%s %d\\n\", k, cnt[k]}" | sort -k2 -nr > "$OUT/part1/rec/${c}_${tag}_ip_hist.txt"
            if [ "$want_ann" = "1" ]; then
                for fn in wf_encode_flush wf_encode_flush_sib_cold wf_flush_and_patch_tile wf_lower_function wf_lower_function_body_fast wf_eval_expr; do
                    perf annotate -i "$pd" --stdio --symbol="$fn" --no-source 2>/dev/null > "$OUT/part1/annotate/${c}_${tag}_${fn}.txt" || true
                done
            fi
            rm -f "$pd"
        }

        rec_ev "cyc"  "cycles:u"                  200003 "$do_extra"
        rec_ev "ins"  "instructions:u"            400009 "$do_extra"
        rec_ev "rdx"  "l2_request_g1.rd_blk_x:u" "$rdx_per" "$do_extra"
        if [ "$do_extra" = "1" ]; then
            rec_ev "ibs1" "ibs_op/cnt_ctl=1/"     200003 0
        fi
        rm -rf "$tmp"
    ' _ "$c" "$nreps" "$rdx_per" "$do_extra"
done

echo "=== THROTTLE CHECK ==="
grep . "$OUT/part1/rec/"*_throttle.txt
echo "PART1B_COMPLETE"

#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"

RDIR="$ROOT/results/part1_ibs_lbr"
rm -rf "$RDIR"
mkdir -p "$RDIR" "$SHM_ROOT/p1il_out" "$SHM_ROOT/p1il_data"

BUCKET_D_SYMS=(
    wf_pp_parse_macro_body_cold
    wf_pp_compile_tmpl_complex_cold
    wf_pp_compile_tmpl_cold
    wf_pp_exec_mac_soa
    wf_pp_collect_args_soa
    wf_pp_exec_tmpl_slow_cold
    wf_pp_expand_stream_local
    wf_pp_tag7_burst_cold
    wf_pp_tag8_patch_fast
    wf_pp_phase2_slow_stop_cold
    wf_pp_phase2_case_e_cold
    wf_pp_expand_xlist_soa_cold
    wf_pp_exec_xlist1_cold
    wf_pp_expand_range_soa
    wf_pp_exec_paste_bc_cold
    wf_pp_paste_pair_fast
    wf_pp_stringify_soa_cold
    wf_pp_hs_union_two
    wf_pp_expand_raw_to_tile
)

run_ibs_lbr_one() {
    local c="$1"
    local reps="$2"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1il_out/$c"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/$c"
    mkdir -p "$cdir"
    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$ROOT/bin/buster-wf-cc-stock-g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi
    local runner="$SHM_ROOT/p1il_data/run_${c}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<%s;i++)); do' "$reps"
        for arg in "${STAT_CMD[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"

    local p_ibs0="$SHM_ROOT/p1il_data/ibs0_${c}.perf.data"
    local p_ibs1="$SHM_ROOT/p1il_data/ibs1_${c}.perf.data"
    local p_lbrc="$SHM_ROOT/p1il_data/lbr_cyc_${c}.perf.data"
    local p_lbrb="$SHM_ROOT/p1il_data/lbr_bm_${c}.perf.data"

    run_locked "Census #5489 IBS0+IBS1+LBR ($c)" 150 bash -c '
        set -euo pipefail
        P0="$1"; P1="$2"; PC="$3"; PB="$4"; RUNNER="$5"; CDIR="$6"
        { echo "=== IBS/LBR BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/ibs_lbr.meta"
        rm -f "$P0" "$P1" "$PC" "$PB"
        taskset -c 2 perf record -e "ibs_op/cnt_ctl=0/" -c 200003 -o "$P0" -- "$RUNNER" 2> "$CDIR/ibs0.err"
        taskset -c 2 perf record -e "ibs_op/cnt_ctl=1/" -c 100003 -o "$P1" -- "$RUNNER" 2> "$CDIR/ibs1.err"
        taskset -c 2 perf record -j any,u -e "cycles:u" -c 300007 -o "$PC" -- "$RUNNER" 2> "$CDIR/lbr_cyc.err"
        taskset -c 2 perf record -j any,u -e "branch-misses:u" -c 3001 -o "$PB" -- "$RUNNER" 2> "$CDIR/lbr_bm.err"
        { echo "=== IBS/LBR AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/ibs_lbr.meta"
    ' _ "$p_ibs0" "$p_ibs1" "$p_lbrc" "$p_lbrb" "$runner" "$cdir"

    # Verify THROTTLE==0 on all 4; retry individual capture if needed
    check_or_retry() {
        local tag="$1"; local pd="$2"; local flags="$3"; local per="$4"
        local thr
        thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        local att=0
        while [ "$thr" != "0" ] && [ "$att" -lt 3 ]; do
            att=$((att + 1))
            per=$((per * 2 + 1))
            echo "RETRY_IL $c $tag thr=$thr -> per=$per" >&2
            run_locked "Census #5489 retry $tag ($c)" 90 bash -c "
                set -euo pipefail
                rm -f '$pd'
                taskset -c 2 perf record $flags -c $per -o '$pd' -- '$runner'
            " 2> "$cdir/${tag}.err"
            thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        done
        echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/${tag}.throttle"
        if [ "$thr" != "0" ]; then echo "ERROR throttle=$thr for $c $tag" >&2; exit 1; fi
    }
    check_or_retry ibs0    "$p_ibs0" '-e ibs_op/cnt_ctl=0/' 200003
    check_or_retry ibs1    "$p_ibs1" '-e ibs_op/cnt_ctl=1/' 100003
    check_or_retry lbr_cyc "$p_lbrc" '-j any,u -e cycles:u' 300007
    check_or_retry lbr_bm  "$p_lbrb" '-j any,u -e branch-misses:u' 3001

    # IBS0 & IBS1 symbol reports (filter to buster-wf-cc-stock-g in analysis; keep full report)
    perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.001 -g none -i "$p_ibs0" > "$cdir/report_ibs0.txt" 2>/dev/null || true
    perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.001 -g none -i "$p_ibs1" > "$cdir/report_ibs1.txt" 2>/dev/null || true

    # LBR zero-skid mispredict PCs from both cycles:u (unbiased) and branch-misses:u (entry 0 exact trigger + full stack)
    perf script -i "$p_lbrc" -F brstack 2>/dev/null | tr ' ' '\n' | awk -F/ 'NF>=3 && $1 ~ /^0x/ { t[$1]++; if ($3=="M") m[$1]++ } END { for (a in m) printf "%d\t%d\t%.2f\t%s\n", m[a], t[a], 100.0*m[a]/t[a], a }' | sort -rn > "$cdir/lbr_cyc_bmiss_by_pc.tsv"
    perf script -i "$p_lbrb" -F brstack 2>/dev/null | awk '{
        for (i=1; i<=NF; i++) {
            n = split($i, a, "/");
            if (n >= 3 && a[1] ~ /^0x/) {
                t[a[1]]++;
                if (a[3] == "M") {
                    m[a[1]]++;
                    if (i == 1) topm[a[1]]++;
                }
            }
        }
    } END {
        for (k in m) printf "%d\t%d\t%d\t%.2f\t%s\n", topm[k]+0, m[k], t[k], 100.0*m[k]/t[k], k
    }' | sort -rn > "$cdir/lbr_bm_bmiss_by_pc.tsv"

    if [ "$c" = "sqlite3" ] || [ "$c" = "raddbg" ] || [ "$c" = "lua" ] || [ "$c" = "musl" ]; then
        for sym in "${BUCKET_D_SYMS[@]}"; do
            if grep -qE "[[:space:]]${sym}([[:space:]]|$)" "$cdir/report_ibs0.txt"; then
                perf annotate --stdio -l --percent-limit=0.05 -i "$p_ibs0" "$sym" > "$cdir/ann_ibs0_${sym}.txt" 2>/dev/null || true
            fi
            if grep -qE "[[:space:]]${sym}([[:space:]]|$)" "$cdir/report_ibs1.txt"; then
                perf annotate --stdio -l --percent-limit=0.05 -i "$p_ibs1" "$sym" > "$cdir/ann_ibs1_${sym}.txt" 2>/dev/null || true
            fi
        done
    fi

    rm -f "$p_ibs0" "$p_ibs1" "$p_lbrc" "$p_lbrb"
    rm -rf "$outdir"
    echo "IBS_LBR_DONE $c"
}

run_ibs_lbr_one sqlite3 40
run_ibs_lbr_one raddbg  15
run_ibs_lbr_one lua     35
run_ibs_lbr_one musl    15
run_ibs_lbr_one radbin  25
run_ibs_lbr_one lnk     25
run_ibs_lbr_one shell   50

echo "ALL_PART1_IBS_LBR_DONE"

#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"

RDIR="$ROOT/results/part2_records"
rm -rf "$RDIR"
mkdir -p "$RDIR" "$SHM_ROOT/p2rec_out" "$SHM_ROOT/p2rec_data"

PP_INTERN_SYMS=(
    wf_pp_expand_raw_to_tile
    wf_pp_expand_tile
    wf_pp_phase2_slow_stop_cold
    wf_pp_exec_mac_soa
    wf_pp_exec_tmpl_slow_cold
    wf_pp_tag8_patch_fast
    wf_pp_tag7_burst_cold
    wf_pp_expand_xlist_soa_cold
    wf_pp_phase2_case_e_cold
    wf_pp_expand_stream_cold
    wf_pp_detach_tail_cold
    wf_pp_eval_if_cold
    wf_pp_handle_include_impl_cold
    wf_handle_directive
    wf_hdr_apply_replay_cold
    wf_hdr_cont_advance_cold
    wf_intern_tile
    wf_intern_tile_batch_mac_cold
    wf_intern_block_scan
    wf_intern_batch_t1s_4w
    wf_intern_batch_t1_2w
    wf_intern_batch_t1l
    wf_intern_l2
    wf_parse_ints_batch
    wf_lex_tile_core
    wf_structure_tile
)

run_flat_corpus() {
    local tag="$1"
    local c="$2"
    local bin="$3"
    local reps="$4"
    local do_oc="$5"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p2rec_out/$tag"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/$tag"
    mkdir -p "$cdir"

    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$bin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi

    local runner="$SHM_ROOT/p2rec_data/run_${tag}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        echo 'N="$1"'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<N;i++)); do'
        for arg in "${STAT_CMD[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"

    local ev_tags=(cycles insns bmiss l1d l2dc)
    local ev_names=("cycles:u" "instructions:u" "branch-misses:u" "L1-dcache-load-misses:u" "cpu/event=0x64,umask=0x08/u")
    local ev_pers=(300007 800011 3001 10007 2003)
    if [ "$do_oc" = "1" ]; then
        ev_tags+=(ocmiss)
        ev_names+=("op_cache_hit_miss.op_cache_miss:u")
        ev_pers+=(20011)
    fi

    # Record in 1 locked hold (~4-10s)
    run_locked "Census #5483 V3.5-B flat perf record ($tag)" 120 bash -c '
        set -euo pipefail
        CDIR="$1"; PPREFIX="$2"; REPS="$3"; RUNNER="$4"; DO_OC="$5"
        taskset -c 2 "$RUNNER" 1
        rec_one() {
            local t="$1"; local ev="$2"; local per="$3"
            local pd="${PPREFIX}_${t}.perf.data"
            { echo "=== REC BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/rec_${t}.meta"
            rm -f "$pd"
            taskset -c 2 perf record -e "$ev" -c "$per" -o "$pd" -- "$RUNNER" "$REPS" 2> "$CDIR/rec_${t}.err"
            { echo "=== REC AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/rec_${t}.meta"
        }
        rec_one cycles "cycles:u" 300007
        rec_one insns  "instructions:u" 800011
        rec_one bmiss  "branch-misses:u" 3001
        rec_one l1d    "L1-dcache-load-misses:u" 10007
        rec_one l2dc   "cpu/event=0x64,umask=0x08/u" 2003
        if [ "$DO_OC" = "1" ]; then
            rec_one ocmiss "op_cache_hit_miss.op_cache_miss:u" 20011
        fi
    ' _ "$cdir" "$SHM_ROOT/p2rec_data/${tag}" "$reps" "$runner" "$do_oc" 2> "$cdir/rec_batch.err"

    # Offline (NO lock): verify THROTTLE==0 (retry single event if nonzero) + reports + annotations
    for idx in "${!ev_tags[@]}"; do
        local t="${ev_tags[$idx]}"
        local ev="${ev_names[$idx]}"
        local per="${ev_pers[$idx]}"
        local pd="$SHM_ROOT/p2rec_data/${tag}_${t}.perf.data"
        local thr
        thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        local att=0
        while [ "$thr" != "0" ] && [ "$att" -lt 3 ]; do
            att=$((att + 1))
            per=$((per * 2 + 1))
            echo "RETRY_FLAT $tag $t thr=$thr -> per=$per" >&2
            run_locked "Census #5483 V3.5-B retry $t ($tag)" 90 bash -c '
                set -euo pipefail
                META="$1"; PD="$2"; EV="$3"; PER="$4"; REPS="$5"; RUNNER="$6"
                { echo "=== RETRY BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
                rm -f "$PD"
                taskset -c 2 "$RUNNER" 1
                taskset -c 2 perf record -e "$EV" -c "$PER" -o "$PD" -- "$RUNNER" "$REPS"
                { echo "=== RETRY AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            ' _ "$cdir/rec_${t}.meta" "$pd" "$ev" "$per" "$reps" "$runner" 2> "$cdir/rec_${t}.err"
            thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        done
        echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/rec_${t}.throttle"
        if [ "$thr" != "0" ]; then echo "ERROR throttle=$thr for $tag $t" >&2; exit 1; fi

        perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.01 -g none -i "$pd" > "$cdir/report_${t}.txt" 2>/dev/null
        if [ "$tag" = "sqlite3" ] || [ "$tag" = "raddbg" ] || [ "$tag" = "raddbg_shift15" ] || [ "$tag" = "musl" ]; then
            for sym in "${PP_INTERN_SYMS[@]}"; do
                if grep -qE "[[:space:]]${sym}([[:space:]]|$)" "$cdir/report_${t}.txt"; then
                    perf annotate --stdio -l --percent-limit=0.05 -i "$pd" "$sym" > "$cdir/ann_${t}_${sym}.txt" 2>/dev/null || true
                fi
            done
        fi
        rm -f "$pd"
    done
    rm -rf "$outdir"
    echo "FLAT_DONE $tag"
}

run_dwarf_cg() {
    local tag="$1"
    local c="$2"
    local bin="$3"
    local reps="$4"
    local ev_tag="$5"
    local ev="$6"
    local per="$7"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p2rec_out/cg_${tag}_${ev_tag}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/cg_${tag}"
    mkdir -p "$cdir"
    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$bin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi
    local runner="$SHM_ROOT/p2rec_data/run_cg_${tag}_${ev_tag}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<%s;i++)); do' "$reps"
        for arg in "${STAT_CMD[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"
    local pd="$SHM_ROOT/p2rec_data/cg_${tag}_${ev_tag}.perf.data"

    run_locked "Census #5483 V3.5-B DWARF CG ($tag $ev_tag)" 120 bash -c '
        set -euo pipefail
        PD="$1"; RUNNER="$2"; EV="$3"; PER="$4"; META="$5"
        { echo "=== CG BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
        rm -f "$PD"
        taskset -c 2 perf record -e "$EV" -c "$PER" --call-graph dwarf,4096 -o "$PD" -- "$RUNNER"
        { echo "=== CG AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
    ' _ "$pd" "$runner" "$ev" "$per" "$cdir/cg_${ev_tag}.meta" 2> "$cdir/cg_${ev_tag}.err"

    local thr
    thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
    echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/cg_${ev_tag}.throttle"
    perf report --stdio --children --sort=dso,symbol -n --percent-limit=0.05 -g graph,0.2,callee -i "$pd" > "$cdir/cg_${ev_tag}_inclusive.txt" 2>/dev/null || true
    for sym in wf_pp_expand_raw_to_tile wf_pp_phase2_slow_stop_cold wf_pp_exec_mac_soa wf_pp_tag8_patch_fast wf_pp_tag7_burst_cold wf_pp_expand_xlist_soa_cold wf_pp_eval_if_cold wf_pp_handle_include_impl_cold wf_handle_directive wf_intern_tile wf_intern_block_scan wf_intern_batch_t1s_4w wf_intern_batch_t1_2w wf_intern_l2; do
        perf report --stdio --no-children -n -G -g graph,0.1,caller --symbol-filter="$sym" --percent-limit=0.01 -i "$pd" > "$cdir/cg_${ev_tag}_${sym}_callers.txt" 2>/dev/null || true
    done
    rm -f "$pd"
    rm -rf "$outdir"
    echo "CG_DONE $tag $ev_tag thr=$thr"
}

run_lbr_ibs() {
    local tag="$1"
    local c="$2"
    local bin="$3"
    local reps="$4"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p2rec_out/lbr_${tag}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/lbr_ibs_${tag}"
    mkdir -p "$cdir"
    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$bin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi
    local runner="$SHM_ROOT/p2rec_data/run_lbr_${tag}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<%s;i++)); do' "$reps"
        for arg in "${STAT_CMD[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"

    local pd_lbr="$SHM_ROOT/p2rec_data/lbr_${tag}.perf.data"
    local pd_ibs="$SHM_ROOT/p2rec_data/ibs_${tag}.perf.data"
    run_locked "Census #5483 V3.5-B LBR+IBS ($tag)" 120 bash -c '
        set -euo pipefail
        PD_LBR="$1"; PD_IBS="$2"; RUNNER="$3"; CDIR="$4"
        { echo "=== LBR/IBS BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/lbr_ibs.meta"
        rm -f "$PD_LBR" "$PD_IBS"
        taskset -c 2 perf record -b -e cycles:u -c 300007 -o "$PD_LBR" -- "$RUNNER" 2> "$CDIR/lbr.err"
        taskset -c 2 perf record -e ibs_op/cnt_ctl=1/ -c 50021 -o "$PD_IBS" -- "$RUNNER" 2> "$CDIR/ibs.err"
        { echo "=== LBR/IBS AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/lbr_ibs.meta"
    ' _ "$pd_lbr" "$pd_ibs" "$runner" "$cdir"

    echo "throttle_events=$(perf report -D -i "$pd_lbr" 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)" > "$cdir/lbr.throttle"
    echo "throttle_events=$(perf report -D -i "$pd_ibs" 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)" > "$cdir/ibs.throttle"

    # Extract per-branch LBR mispredict counts across PP & INTERN symbols
    perf script -i "$pd_lbr" -F brstack 2>/dev/null | tr ' ' '\n' | awk -F/ 'NF>=3 && $1 ~ /^0x/ { t[$1]++; if ($3=="M") m[$1]++ } END { for (a in m) printf "%d\t%d\t%s\n", m[a], t[a], a }' | sort -rn > "$cdir/lbr_bmiss_by_pc.tsv"
    perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.01 -g none -i "$pd_ibs" > "$cdir/report_ibs_op.txt" 2>/dev/null || true
    for sym in wf_pp_expand_raw_to_tile wf_pp_exec_mac_soa wf_pp_tag8_patch_fast wf_pp_tag7_burst_cold wf_pp_expand_xlist_soa_cold wf_intern_block_scan wf_intern_batch_t1s_4w wf_intern_batch_t1_2w; do
        if grep -qE "[[:space:]]${sym}([[:space:]]|$)" "$cdir/report_ibs_op.txt"; then
            perf annotate --stdio -l --percent-limit=0.05 -i "$pd_ibs" "$sym" > "$cdir/ann_ibs_${sym}.txt" 2>/dev/null || true
        fi
    done
    rm -f "$pd_lbr" "$pd_ibs"
    rm -rf "$outdir"
    echo "LBR_IBS_DONE $tag"
}

STOCK="$ROOT/bin/buster-wf-cc-stock-g"
S15="$ROOT/bin/buster-wf-cc-shift15-g"

# Flat 5/6-event records across all 7 corpora + shift15 raddbg
run_flat_corpus sqlite3 sqlite3 "$STOCK" 60 1
run_flat_corpus raddbg  raddbg  "$STOCK" 25 1
run_flat_corpus raddbg_shift15 raddbg "$S15" 25 1
run_flat_corpus shell   shell   "$STOCK" 80 0
run_flat_corpus lua     lua     "$STOCK" 50 0
run_flat_corpus musl    musl    "$STOCK" 25 1
run_flat_corpus radbin  radbin  "$STOCK" 40 0
run_flat_corpus lnk     lnk     "$STOCK" 35 0

# DWARF call-graphs on sqlite3, raddbg, raddbg_shift15, musl, lua
run_dwarf_cg sqlite3 sqlite3 "$STOCK" 40 cycles "cycles:u" 500009
run_dwarf_cg sqlite3 sqlite3 "$STOCK" 40 bmiss  "branch-misses:u" 4001
run_dwarf_cg sqlite3 sqlite3 "$STOCK" 40 l1d    "L1-dcache-load-misses:u" 15013
run_dwarf_cg sqlite3 sqlite3 "$STOCK" 40 l2dc   "cpu/event=0x64,umask=0x08/u" 3001

run_dwarf_cg raddbg  raddbg  "$STOCK" 15 cycles "cycles:u" 500009
run_dwarf_cg raddbg  raddbg  "$STOCK" 15 bmiss  "branch-misses:u" 4001
run_dwarf_cg raddbg  raddbg  "$STOCK" 15 l1d    "L1-dcache-load-misses:u" 15013
run_dwarf_cg raddbg  raddbg  "$STOCK" 15 l2dc   "cpu/event=0x64,umask=0x08/u" 3001

run_dwarf_cg raddbg_shift15 raddbg "$S15" 15 l1d  "L1-dcache-load-misses:u" 15013
run_dwarf_cg raddbg_shift15 raddbg "$S15" 15 l2dc "cpu/event=0x64,umask=0x08/u" 3001

run_dwarf_cg musl    musl    "$STOCK" 15 cycles "cycles:u" 500009
run_dwarf_cg musl    musl    "$STOCK" 15 l2dc   "cpu/event=0x64,umask=0x08/u" 3001

# Zero-skid LBR + IBS Op on sqlite3 and raddbg
run_lbr_ibs sqlite3 sqlite3 "$STOCK" 40
run_lbr_ibs raddbg  raddbg  "$STOCK" 15

echo "ALL_PART2_RECORDS_DONE"

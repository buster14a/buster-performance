#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"

RDIR="$ROOT/results/part1_records"
rm -rf "$RDIR"
mkdir -p "$RDIR" "$SHM_ROOT/p1rec_out" "$SHM_ROOT/p1rec_data"

BUCKET_D_SYMS=(
    wf_pp_parse_macro_body_cold
    wf_pp_compile_tmpl_complex_cold
    wf_pp_compile_tmpl_cold
    wf_pp_exec_mac_soa
    wf_pp_collect_args_soa
    wf_pp_exec_tmpl_slow_cold
    wf_pp_expand_stream_local
    wf_pp_expand_stream_cold
    wf_pp_expand_stream_deep_cold
    wf_pp_tag7_burst_cold
    wf_pp_tag8_patch_fast
    wf_pp_phase2_slow_stop_cold
    wf_pp_phase2_case_e_cold
    wf_pp_expand_xlist_soa_cold
    wf_pp_exec_xlist1_cold
    wf_pp_expand_range_soa
    wf_pp_exec_paste_bc_cold
    wf_pp_paste_pair_fast
    wf_pp_paste_pair_cold
    wf_pp_stringify_soa_cold
    wf_pp_stringify_cold
    wf_pp_hs_union_two
    wf_pp_hs_union_add
    wf_pp_hs_intersect_add
    wf_pp_spill_run_cold
    wf_pp_finish_defer_cold
    wf_pp_lex_buffer_cold
    wf_pp_expand_raw_to_tile
    wf_pp_expand_tile
    wf_pp_batch_tmpl_lookup_cold
    wf_pp_batch_tmpl_store_cold
    wf_pp_batch_pmac_lookup_cold
    wf_pp_batch_pmac_store_cold
    wf_pp_plan_revalidate_cold
    wf_pp_save_plan_deps_cold
    wf_pp_replay_flat_deps_cold
)

run_flat_corpus() {
    local c="$1"
    local reps="$2"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1rec_out/$c"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/$c"
    mkdir -p "$cdir"

    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$ROOT/bin/buster-wf-cc-stock-g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi

    local runner="$SHM_ROOT/p1rec_data/run_${c}.sh"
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

    local ev_tags=(cycles insns bmiss l1d l2dc ocmiss)
    local ev_names=("cycles:u" "instructions:u" "branch-misses:u" "L1-dcache-load-misses:u" "cpu/event=0x64,umask=0x08/u" "op_cache_hit_miss.op_cache_miss:u")
    local ev_pers=(300007 800011 3001 10007 2003 20011)

    run_locked "Census #5489 flat 6-event perf record ($c)" 150 bash -c '
        set -euo pipefail
        CDIR="$1"; PPREFIX="$2"; REPS="$3"; RUNNER="$4"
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
        rec_one ocmiss "op_cache_hit_miss.op_cache_miss:u" 20011
    ' _ "$cdir" "$SHM_ROOT/p1rec_data/${c}" "$reps" "$runner" 2> "$cdir/rec_batch.err"

    for idx in "${!ev_tags[@]}"; do
        local t="${ev_tags[$idx]}"
        local ev="${ev_names[$idx]}"
        local per="${ev_pers[$idx]}"
        local pd="$SHM_ROOT/p1rec_data/${c}_${t}.perf.data"
        local thr
        thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        local att=0
        while [ "$thr" != "0" ] && [ "$att" -lt 3 ]; do
            att=$((att + 1))
            per=$((per * 2 + 1))
            echo "RETRY_FLAT $c $t thr=$thr -> per=$per" >&2
            run_locked "Census #5489 retry flat $t ($c)" 90 bash -c '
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
        if [ "$thr" != "0" ]; then echo "ERROR throttle=$thr for $c $t" >&2; exit 1; fi

        perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.001 -g none -i "$pd" > "$cdir/report_${t}.txt" 2>/dev/null
        if [ "$c" = "sqlite3" ] || [ "$c" = "raddbg" ] || [ "$c" = "lua" ] || [ "$c" = "musl" ]; then
            if [ "$t" = "cycles" ] || [ "$t" = "bmiss" ] || [ "$t" = "l2dc" ] || [ "$t" = "ocmiss" ]; then
                for sym in "${BUCKET_D_SYMS[@]}"; do
                    if grep -qE "[[:space:]]${sym}([[:space:]]|$)" "$cdir/report_${t}.txt"; then
                        perf annotate --stdio -l --percent-limit=0.05 -i "$pd" "$sym" > "$cdir/ann_${t}_${sym}.txt" 2>/dev/null || true
                    fi
                done
            fi
        fi
        rm -f "$pd"
    done
    rm -rf "$outdir"
    echo "FLAT_DONE $c"
}

run_dwarf_cg() {
    local c="$1"
    local reps="$2"
    local ev_tag="$3"
    local ev="$4"
    local per="$5"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1rec_out/cg_${c}_${ev_tag}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/cg_${c}"
    mkdir -p "$cdir"
    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$ROOT/bin/buster-wf-cc-stock-g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi
    local runner="$SHM_ROOT/p1rec_data/run_cg_${c}_${ev_tag}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<%s;i++)); do' "$reps"
        for arg in "${STAT_CMD[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"
    local pd="$SHM_ROOT/p1rec_data/cg_${c}_${ev_tag}.perf.data"

    local att=0
    local thr=1
    while [ "$thr" != "0" ] && [ "$att" -lt 4 ]; do
        att=$((att + 1))
        run_locked "Census #5489 DWARF CG ($c $ev_tag)" 120 bash -c '
            set -euo pipefail
            PD="$1"; RUNNER="$2"; EV="$3"; PER="$4"; META="$5"
            { echo "=== CG BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            rm -f "$PD"
            taskset -c 2 perf record -e "$EV" -c "$PER" --call-graph dwarf,4096 -o "$PD" -- "$RUNNER"
            { echo "=== CG AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
        ' _ "$pd" "$runner" "$ev" "$per" "$cdir/cg_${ev_tag}.meta" 2> "$cdir/cg_${ev_tag}.err"
        thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        if [ "$thr" != "0" ]; then
            per=$((per * 2 + 1))
            echo "RETRY_CG $c $ev_tag thr=$thr -> per=$per" >&2
        fi
    done
    echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/cg_${ev_tag}.throttle"
    if [ "$thr" != "0" ]; then echo "ERROR CG throttle=$thr for $c $ev_tag" >&2; exit 1; fi

    perf script -i "$pd" -F period,ip,sym 2>/dev/null | python3 "$ROOT/scripts/parse_cg.py" "$cdir/cg_${ev_tag}_stage_split.tsv"
    perf report --stdio --children --sort=dso,symbol -n --percent-limit=0.05 -g graph,0.2,callee -i "$pd" > "$cdir/cg_${ev_tag}_inclusive.txt" 2>/dev/null || true
    rm -f "$pd"
    rm -rf "$outdir"
    echo "CG_DONE $c $ev_tag thr=$thr"
}

# Flat 6-event records across all 7 corpora
run_flat_corpus sqlite3 60
run_flat_corpus raddbg  25
run_flat_corpus shell   80
run_flat_corpus lua     50
run_flat_corpus musl    25
run_flat_corpus radbin  40
run_flat_corpus lnk     35

# DWARF call-graph stage-ownership split: cycles across all 7 corpora, plus bmiss/l2dc/ocmiss on sqlite3/raddbg/lua/musl
run_dwarf_cg sqlite3 40 cycles "cycles:u" 500009
run_dwarf_cg sqlite3 40 bmiss  "branch-misses:u" 4001
run_dwarf_cg sqlite3 40 l2dc   "cpu/event=0x64,umask=0x08/u" 3001
run_dwarf_cg sqlite3 40 ocmiss "op_cache_hit_miss.op_cache_miss:u" 30011

run_dwarf_cg raddbg  15 cycles "cycles:u" 500009
run_dwarf_cg raddbg  15 bmiss  "branch-misses:u" 4001
run_dwarf_cg raddbg  15 l2dc   "cpu/event=0x64,umask=0x08/u" 3001
run_dwarf_cg raddbg  15 ocmiss "op_cache_hit_miss.op_cache_miss:u" 30011

run_dwarf_cg lua     35 cycles "cycles:u" 500009
run_dwarf_cg lua     35 bmiss  "branch-misses:u" 4001
run_dwarf_cg lua     35 l2dc   "cpu/event=0x64,umask=0x08/u" 3001

run_dwarf_cg musl    15 cycles "cycles:u" 500009
run_dwarf_cg musl    15 bmiss  "branch-misses:u" 4001
run_dwarf_cg musl    15 l2dc   "cpu/event=0x64,umask=0x08/u" 3001

run_dwarf_cg shell   50 cycles "cycles:u" 500009
run_dwarf_cg radbin  25 cycles "cycles:u" 500009
run_dwarf_cg lnk     25 cycles "cycles:u" 500009

echo "ALL_PART1_FLAT_AND_CG_DONE"

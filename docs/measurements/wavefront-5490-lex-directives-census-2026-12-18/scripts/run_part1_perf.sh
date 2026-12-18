#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5490-lex-directives/scripts/common.sh"

BIN_G="$ROOT/bin/buster-wf-cc-stock-g"
BIN_S="$ROOT/bin/buster-wf-cc-stock"
PDIR="$ROOT/results/part1"
mkdir -p "$PDIR" "$SHM_ROOT/p1_out" "$SHM_ROOT/p1_data"

DIR_ANN_SYMS=(
    wf_handle_directive
    wf_handle_directive_slow_cold
    wf_warp_directive_line
    wf_skip_dir_line_end_fast
    wf_pp_tail_is_ws_or_comment
    wf_register_define
    wf_register_define_empty
    wf_pp_define_full_cold
    wf_prefetch_define_burst_leaf
    wf_unregister_define
    wf_try_eval_if_flat
    wf_pp_eval_if_cold
    wf_pp_if_name_value
    wf_ifx_expand
    wf_is_macro_defined_src
    wf_pp_handle_include_impl_cold
    wf_pp_handle_include_cold
    wf_pp_push_cached_hdr_cold
    wf_pp_push_fd_cold
    wf_pp_open_or_vfs_cold
    wf_hdr_guard_note_cold
    wf_pp_detect_guard_cold
    wf_cond_hdr_try_cold
    wf_hdr_try_match_cold
    wf_hdr_rec_mac_eff_cold
    wf_pre_note_tested_cold
)

run_corpus_perf() {
    local c="$1" reps="$2" cyc_p="$3" ins_p="$4" l1d_p="$5" l1i_p="$6" bm_p="$7" lbr_p="$8" ibs0_p="$9"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1_out/$c"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/$c"
    rm -rf "$cdir" && mkdir -p "$cdir"

    local STAT_CWD="$CORP_CWD"
    local STAT_CMD_G=("$BIN_G" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    local STAT_CMD_S=("$BIN_S" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then
        STAT_CMD_G+=(-o "$outdir/${c}.o")
        STAT_CMD_S+=(-o "$outdir/${c}_s.o")
    else
        STAT_CWD="$outdir"
    fi

    local runner="$SHM_ROOT/p1_data/run_${c}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        echo 'N="$1"'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<N;i++)); do'
        for arg in "${STAT_CMD_G[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"

    # Hold A: Direct perf stat 3 passes (strictly <= 4 PMCs/pass, 100.00% running share) + stock non-g check
    run_locked "Census #5490 perf stat ($c)" 90 bash -c '
        set -euo pipefail
        CWD="$1"; CDIR="$2"; shift 2
        cd "$CWD"
        taskset -c 2 "$@"
        { echo "=== STAT BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/stat.meta"
        taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat1.json" -e cycles:u,instructions:u,branches:u,branch-misses:u -- "$@"
        taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat2.json" -e L1-dcache-loads:u,L1-dcache-load-misses:u,L1-icache-load-misses:u,dTLB-load-misses:u -- "$@"
        taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat3.json" -e op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,cpu/event=0x64,umask=0x08/u -- "$@"
        { echo "=== STAT AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/stat.meta"
    ' _ "$STAT_CWD" "$cdir" "${STAT_CMD_G[@]}" 2> "$cdir/stat.err"

    # Hold B: perf record cycles, instructions, bmiss, l1d, l1i
    run_locked "Census #5490 perf record PMCs ($c)" 120 bash -c '
        set -euo pipefail
        CDIR="$1"; PPRE="$2"; REPS="$3"; RUNNER="$4"
        CYC_P="$5"; INS_P="$6"; L1D_P="$7"; L1I_P="$8"; BM_P="$9"
        taskset -c 2 "$RUNNER" 1
        rec_one() {
            local tag="$1"; local ev="$2"; local per="$3"
            local pdata="${PPRE}_${tag}.perf.data"
            { echo "=== REC BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/rec_${tag}.meta"
            rm -f "$pdata"
            taskset -c 2 perf record -e "$ev" -c "$per" -o "$pdata" -- "$RUNNER" "$REPS" 2> "$CDIR/rec_${tag}.err"
            { echo "=== REC AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/rec_${tag}.meta"
        }
        rec_one cycles "cycles:u" "$CYC_P"
        rec_one insns  "instructions:u" "$INS_P"
        rec_one l1d    "L1-dcache-load-misses:u" "$L1D_P"
        rec_one l1i    "L1-icache-load-misses:u" "$L1I_P"
        rec_one bmiss  "branch-misses:u" "$BM_P"
    ' _ "$cdir" "$SHM_ROOT/p1_data/${c}" "$reps" "$runner" "$cyc_p" "$ins_p" "$l1d_p" "$l1i_p" "$bm_p" 2> "$cdir/rec_pmcs.err"

    # Hold C: perf record zero-skid LBR (-j any,u) + IBS Op (cnt_ctl=0)
    run_locked "Census #5490 perf record LBR+IBS0 ($c)" 120 bash -c '
        set -euo pipefail
        CDIR="$1"; PPRE="$2"; REPS="$3"; RUNNER="$4"
        LBR_P="$5"; IBS0_P="$6"
        taskset -c 2 "$RUNNER" 1
        rec_one() {
            local tag="$1"; local ev="$2"; local per="$3"; local extra="${4:-}"
            local pdata="${PPRE}_${tag}.perf.data"
            { echo "=== REC BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/rec_${tag}.meta"
            rm -f "$pdata"
            if [ -n "$extra" ]; then
                taskset -c 2 perf record $extra -e "$ev" -c "$per" -o "$pdata" -- "$RUNNER" "$REPS" 2> "$CDIR/rec_${tag}.err"
            else
                taskset -c 2 perf record -e "$ev" -c "$per" -o "$pdata" -- "$RUNNER" "$REPS" 2> "$CDIR/rec_${tag}.err"
            fi
            { echo "=== REC AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/rec_${tag}.meta"
        }
        rec_one lbr  "cycles:u" "$LBR_P" "-j any,u"
        rec_one ibs0 "ibs_op/cnt_ctl=0/" "$IBS0_P" ""
    ' _ "$cdir" "$SHM_ROOT/p1_data/${c}" "$reps" "$runner" "$lbr_p" "$ibs0_p" 2> "$cdir/rec_lbr_ibs.err"

    # Offline (no lock): verify THROTTLE == 0 (retry if needed), extract reports, annotate directive PCs, parse LBR
    local tags=(cycles insns l1d l1i bmiss lbr ibs0)
    local evs=("cycles:u" "instructions:u" "L1-dcache-load-misses:u" "L1-icache-load-misses:u" "branch-misses:u" "cycles:u" "ibs_op/cnt_ctl=0/")
    local pers=("$cyc_p" "$ins_p" "$l1d_p" "$l1i_p" "$bm_p" "$lbr_p" "$ibs0_p")
    local exts=("" "" "" "" "" "-j any,u" "")

    for idx in "${!tags[@]}"; do
        local tag="${tags[$idx]}" ev="${evs[$idx]}" per="${pers[$idx]}" ext="${exts[$idx]}"
        local pdata="$SHM_ROOT/p1_data/${c}_${tag}.perf.data"
        local thr
        thr=$(perf report -D -i "$pdata" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        local att=0
        while [ "$thr" != "0" ] && [ "$att" -lt 4 ]; do
            att=$((att + 1))
            per=$((per * 2 + 1))
            echo "RETRY $c $tag thr=$thr -> per=$per" >&2
            run_locked "Census #5490 retry $tag ($c)" 90 bash -c '
                set -euo pipefail
                PDATA="$1"; EV="$2"; PER="$3"; REPS="$4"; RUNNER="$5"; EXT="$6"
                rm -f "$PDATA"
                taskset -c 2 "$RUNNER" 1
                if [ -n "$EXT" ]; then
                    taskset -c 2 perf record $EXT -e "$EV" -c "$PER" -o "$PDATA" -- "$RUNNER" "$REPS"
                else
                    taskset -c 2 perf record -e "$EV" -c "$PER" -o "$PDATA" -- "$RUNNER" "$REPS"
                fi
            ' _ "$pdata" "$ev" "$per" "$reps" "$runner" "$ext" 2> "$cdir/rec_${tag}.err"
            thr=$(perf report -D -i "$pdata" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        done
        echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/rec_${tag}.throttle"
        if [ "$thr" != "0" ]; then
            echo "FATAL: $c $tag THROTTLE=$thr" >&2
            exit 1
        fi

        if [ "$tag" = "lbr" ]; then
            python3 "$ROOT/scripts/parse_lbr.py" "$BIN_G" "$pdata" "$cdir/lbr_all.tsv" "$cdir/lbr_lex.tsv" "$cdir/lbr_dir.tsv"
        else
            perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.01 -g none -i "$pdata" > "$cdir/report_${tag}.txt" 2>/dev/null
            if [ "$tag" = "cycles" ] || [ "$tag" = "ibs0" ] || [ "$tag" = "bmiss" ] || [ "$tag" = "insns" ]; then
                mkdir -p "$cdir/ann_${tag}"
                for sym in "${DIR_ANN_SYMS[@]}"; do
                    if grep -qw "$sym" "$cdir/report_${tag}.txt"; then
                        perf annotate --stdio -l --percent-limit=0.05 --symbol="$sym" -i "$pdata" > "$cdir/ann_${tag}/${sym}.txt" 2>/dev/null || true
                    fi
                done
            fi
        fi
        rm -f "$pdata"
    done
    rm -rf "$outdir" "$runner"
    echo "DONE_PERF $c"
}

run_corpus_perf sqlite3 25 150007 300007  3001 1009 2003 250007 150007
run_corpus_perf shell   50 150007 300007  2003 1009 2003 250007 150007
run_corpus_perf lua     20 150007 300007  4001 2003 2003 250007 150007
run_corpus_perf musl    10 150007 300007 20011 4001 3001 250007 150007
run_corpus_perf radbin  20 150007 300007  4001 2003 2003 250007 150007
run_corpus_perf lnk     15 150007 300007  5003 2003 2003 250007 150007
run_corpus_perf raddbg  10 150007 300007 12007 4001 4001 250007 150007

echo "PART1_ALL_DONE"

#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"

BIN="$ROOT/bin/buster-wf-cc-stock-g"
WF="$ROOT/bin/buster-wf-stock"
PDIR="$ROOT/results/perf_uninst"
rm -rf "$PDIR"
mkdir -p "$PDIR" "$SHM_ROOT/perf_out" "$SHM_ROOT/perf_data"

run_one_corpus() {
    local c="$1"
    local reps="$2"
    local cyc_p="$3"
    local ins_p="$4"
    local l1d_p="$5"
    local l2d_p="$6"
    local bm_p="$7"

    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/perf_out/$c"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/$c"
    mkdir -p "$cdir"

    # Build direct command array for perf stat (ZERO bash wrapper inside perf stat!)
    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then
        STAT_CMD+=(-o "$outdir/${c}.o")
    else
        STAT_CWD="$outdir"
    fi

    # Helper runner script ONLY for multi-rep perf record (bash starts once for N compiles => <0.05%)
    local runner="$SHM_ROOT/perf_data/run_${c}.sh"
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

    # Hold A (~2s): Direct perf stat Pass 1 & Pass 2 (strictly 4 HW PMCs each, ZERO wrapper overhead)
    run_locked "Census #5271/#5243/#5233 perf stat1+2 ($c)" 90 bash -c '
        set -euo pipefail
        CWD="$1"; META1="$2"; JSON1="$3"; META2="$4"; JSON2="$5"; shift 5
        cd "$CWD"
        taskset -c 2 "$@"
        { echo "=== STAT1 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META1"
        taskset -c 2 perf stat -j -r 5 -o "$JSON1" -e cycles:u,instructions:u,branches:u,branch-misses:u -- "$@"
        { echo "=== STAT1 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META1"
        { echo "=== STAT2 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META2"
        taskset -c 2 perf stat -j -r 5 -o "$JSON2" -e L1-dcache-loads:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,l2_cache_req_stat.ic_dc_miss_in_l2:u -- "$@"
        { echo "=== STAT2 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META2"
    ' _ "$STAT_CWD" "$cdir/stat1.meta" "$cdir/stat1.json" "$cdir/stat2.meta" "$cdir/stat2.json" "${STAT_CMD[@]}" 2> "$cdir/stat12.err"

    # Hold B (~3-8s): 5 single-event perf records (1 PMC each => 100.00% running share)
    run_locked "Census #5271/#5243/#5233 perf record 5x ($c)" 120 bash -c '
        set -euo pipefail
        CDIR="$1"; PPREFIX="$2"; REPS="$3"; RUNNER="$4"
        CYC_P="$5"; INS_P="$6"; L1D_P="$7"; L2D_P="$8"; BM_P="$9"
        taskset -c 2 "$RUNNER" 1
        rec_one() {
            local tag="$1"; local ev="$2"; local per="$3"
            local pdata="${PPREFIX}_${tag}.perf.data"
            { echo "=== REC BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/rec_${tag}.meta"
            rm -f "$pdata"
            taskset -c 2 perf record -e "$ev" -c "$per" -o "$pdata" -- "$RUNNER" "$REPS" 2> "$CDIR/rec_${tag}.err"
            { echo "=== REC AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/rec_${tag}.meta"
        }
        rec_one cycles "cycles:u" "$CYC_P"
        rec_one insns  "instructions:u" "$INS_P"
        rec_one l1d    "L1-dcache-load-misses:u" "$L1D_P"
        rec_one l2dc   "cpu/event=0x64,umask=0x08/u" "$L2D_P"
        rec_one bmiss  "branch-misses:u" "$BM_P"
    ' _ "$cdir" "$SHM_ROOT/perf_data/${c}" "$reps" "$runner" "$cyc_p" "$ins_p" "$l1d_p" "$l2d_p" "$bm_p" 2> "$cdir/rec_batch.err"

    # Offline (NO lock held): verify THROTTLE == 0 (retry single event if needed), extract reports + annotations
    local ev_tags=(cycles insns l1d l2dc bmiss)
    local ev_names=("cycles:u" "instructions:u" "L1-dcache-load-misses:u" "cpu/event=0x64,umask=0x08/u" "branch-misses:u")
    local ev_pers=("$cyc_p" "$ins_p" "$l1d_p" "$l2d_p" "$bm_p")

    for idx in 0 1 2 3 4; do
        local tag="${ev_tags[$idx]}"
        local ev="${ev_names[$idx]}"
        local per="${ev_pers[$idx]}"
        local pdata="$SHM_ROOT/perf_data/${c}_${tag}.perf.data"
        local thr
        thr=$(perf report -D -i "$pdata" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        local attempt=0
        while [ "$thr" != "0" ] && [ "$attempt" -lt 3 ]; do
            attempt=$((attempt + 1))
            per=$((per * 2 + 1))
            echo "RETRY: $c $tag THROTTLE=$thr -> new period=$per" >&2
            run_locked "Census #5271/#5243/#5233 retry $tag ($c)" 90 bash -c '
                set -euo pipefail
                META="$1"; PDATA="$2"; EV="$3"; PER="$4"; REPS="$5"; RUNNER="$6"
                { echo "=== REC RETRY BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
                rm -f "$PDATA"
                taskset -c 2 "$RUNNER" 1
                taskset -c 2 perf record -e "$EV" -c "$PER" -o "$PDATA" -- "$RUNNER" "$REPS"
                { echo "=== REC RETRY AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            ' _ "$cdir/rec_${tag}.meta" "$pdata" "$ev" "$per" "$reps" "$runner" 2> "$cdir/rec_${tag}.err"
            thr=$(perf report -D -i "$pdata" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        done
        echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/rec_${tag}.throttle"
        if [ "$thr" != "0" ]; then
            echo "ERROR: $c $tag still had THROTTLE=$thr" >&2
            exit 1
        fi

        perf report --stdio --no-children --sort=dso,symbol -n --percent-limit=0.01 -g none -i "$pdata" > "$cdir/report_${tag}.txt" 2>/dev/null

        local syms=()
        if [ "$tag" = "cycles" ] || [ "$tag" = "l1d" ] || [ "$tag" = "l2dc" ]; then
            syms=(wf_handle_directive wf_register_define wf_register_define_empty wf_pp_define_full_cold wf_intern_batch_t1s_4w wf_intern_batch_t1l wf_intern_l2 wf_intern_block wf_parse_ints_batch wf_intern_mark_batch_macros_cold)
        else
            syms=(wf_intern_batch_t1s_4w wf_intern_block wf_parse_ints_batch)
        fi
        for sym in "${syms[@]}"; do
            if grep -qE "[[:space:]]${sym}([[:space:]]|$)" "$cdir/report_${tag}.txt"; then
                perf annotate --stdio -l --percent-limit=0.05 -i "$pdata" "$sym" > "$cdir/ann_${tag}_${sym}.txt" 2>/dev/null || true
            fi
        done
        rm -f "$pdata"
    done

    # Hold C (~2-4s): --perf-stages 5 for single-TU corpora
    if [ "$CORP_SINGLE" = "1" ]; then
        run_locked "Census #5271/#5243/#5233 perf-stages ($c)" 120 bash -c '
            set -euo pipefail
            CWD="$1"; WF="$2"; IN="$3"; OUT="$4"; META="$5"; LOG="$6"; shift 6
            { echo "=== STAGES BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            cd "$CWD"
            taskset -c 2 "$WF" --perf-stages 5 "$IN" "$OUT" "$@" > "$LOG"
            { echo "=== STAGES AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
        ' _ "$CORP_CWD" "$WF" "${CORP_FILES[0]}" "$outdir/${c}_stages.o" "$cdir/stages.meta" "$cdir/stages.txt" "${CORP_FLAGS[@]}" 2> "$cdir/stages.err"
    fi

    rm -rf "$outdir"
    echo "DONE corpus=$c $(date -u +%Y-%m-%dT%H:%M:%SZ)"
}

# Safe periods (<20 kHz, well below max_sample_rate=63300 => THROTTLE == 0)
run_one_corpus sqlite3  60 300007 800011 10007 2003 3001
run_one_corpus shell   100 300007 800011 10007 2003 3001
run_one_corpus lua      60 300007 800011 10007 2003 3001
run_one_corpus musl     30 300007 800011 10007 2003 3001
run_one_corpus radbin   50 300007 800011 10007 2003 3001
run_one_corpus lnk      45 300007 800011 10007 2003 3001
run_one_corpus raddbg   25 300007 800011 10007 2003 3001
echo "ALL_UNINST_PERF_DONE"

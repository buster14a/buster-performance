#!/usr/bin/env bash
# Part 2: 9700X uninstrumented (-gline-tables-only, verified .text-identical) perf stat + perf record
# Pin CPU 2, cpu10 offline, governor performance, <=4 PMCs/pass at 100.00% running share, THROTTLE=0
set -euo pipefail
source "$HOME/buster-fast-bench/census-5484-v4a-zmm-locals/scripts/common.sh"

BIN="$ROOT/bin/buster-wf-cc-gline"
WF="$ROOT/bin/buster-wf-stock"
PDIR="$ROOT/results/part2_perf"
mkdir -p "$PDIR" "$SHM_ROOT/p2_out" "$SHM_ROOT/p2_data"

run_one_corpus() {
    local c="$1"
    local reps="$2"
    local cyc_p="$3"
    local l1d_p="$4"
    local l2d_p="$5"

    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p2_out/$c"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/$c"
    rm -rf "$cdir" && mkdir -p "$cdir"

    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then
        STAT_CMD+=(-o "$outdir/${c}.o")
    else
        STAT_CWD="$outdir"
    fi

    # Runner script ONLY for multi-rep perf record
    local runner="$SHM_ROOT/p2_data/run_${c}.sh"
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

    # Hold A: Direct perf stat Pass 1 & Pass 2 (strictly 4 HW PMCs each -> 100.00% running share)
    run_locked "V4-A #5484 Part2 perf stat ($c)" 90 bash -c '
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

    # Hold B: 3 single-event perf records (cycles:u, L1-dcache-load-misses:u, cpu/event=0x64,umask=0x08/u)
    run_locked "V4-A #5484 Part2 perf record 3x ($c)" 120 bash -c '
        set -euo pipefail
        CDIR="$1"; PPREFIX="$2"; REPS="$3"; RUNNER="$4"
        CYC_P="$5"; L1D_P="$6"; L2D_P="$7"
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
        rec_one l1d    "L1-dcache-load-misses:u" "$L1D_P"
        rec_one l2dc   "cpu/event=0x64,umask=0x08/u" "$L2D_P"
    ' _ "$cdir" "$SHM_ROOT/p2_data/${c}" "$reps" "$runner" "$cyc_p" "$l1d_p" "$l2d_p" 2> "$cdir/rec_batch.err"

    # Offline (NO lock held): verify THROTTLE == 0, export symbol report + raw IP histogram for exact DWARF line/inline attribution!
    local ev_tags=(cycles l1d l2dc)
    local ev_names=("cycles:u" "L1-dcache-load-misses:u" "cpu/event=0x64,umask=0x08/u")
    local ev_pers=("$cyc_p" "$l1d_p" "$l2d_p")

    for idx in 0 1 2; do
        local tag="${ev_tags[$idx]}"
        local ev="${ev_names[$idx]}"
        local per="${ev_pers[$idx]}"
        local pdata="$SHM_ROOT/p2_data/${c}_${tag}.perf.data"
        local thr
        thr=$(perf report -D -i "$pdata" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        local attempt=0
        while [ "$thr" != "0" ] && [ "$attempt" -lt 3 ]; do
            attempt=$((attempt + 1))
            per=$((per * 2 + 1))
            echo "RETRY: $c $tag THROTTLE=$thr -> new period=$per" >&2
            run_locked "V4-A #5484 Part2 retry $tag ($c)" 90 bash -c '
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
        # Compact IP sample histogram for buster-wf-cc-gline (for exact inline-aware DWARF line + objdump instruction attribution!)
        perf script -F comm,ip,sym -i "$pdata" 2>/dev/null \
            | awk '$1 ~ /^buster-wf-cc/ {cnt[$2 "\t" $3]++} END {for (k in cnt) print cnt[k] "\t" k}' \
            | sort -nr > "$cdir/ip_hist_${tag}.tsv"
        rm -f "$pdata"
    done

    # Hold C: --perf-stages 5 for single-TU corpora (filter -c/-w/-O0/-g/-mcx16 which buster-wf ignores or rejects)
    if [ "$CORP_SINGLE" = "1" ]; then
        local wf_flags=()
        local skip_next=0
        for ((fi=0; fi<${#CORP_FLAGS[@]}; fi++)); do
            local fl="${CORP_FLAGS[$fi]}"
            if [ "$skip_next" = "1" ]; then skip_next=0; continue; fi
            case "$fl" in
                -I*|-D*|-U*|-nostdinc) wf_flags+=("$fl") ;;
                -isystem)
                    if [ $((fi+1)) -lt ${#CORP_FLAGS[@]} ]; then
                        wf_flags+=("-I${CORP_FLAGS[$((fi+1))]}")
                        skip_next=1
                    fi
                    ;;
            esac
        done
        run_locked "V4-A #5484 Part2 perf-stages ($c)" 90 bash -c '
            set -euo pipefail
            CWD="$1"; WF="$2"; IN="$3"; OUT="$4"; META="$5"; LOG="$6"; shift 6
            { echo "=== STAGES BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            cd "$CWD"
            taskset -c 2 "$WF" --perf-stages 5 "$IN" "$OUT" "$@" > "$LOG" || true
            { echo "=== STAGES AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
        ' _ "$CORP_CWD" "$WF" "${CORP_FILES[0]}" "$outdir/${c}_stages.o" "$cdir/stages.meta" "$cdir/stages.txt" "${wf_flags[@]}" 2> "$cdir/stages.err"
    fi

    rm -rf "$outdir"
    echo "DONE_P2 corpus=$c $(date -u +%Y-%m-%dT%H:%M:%SZ)"
}

declare -A REPS=( [sqlite3]=60 [shell]=100 [lua]=60 [musl]=30 [radbin]=50 [lnk]=45 [raddbg]=25 )
TARGETS=("$@")
if [ ${#TARGETS[@]} -eq 0 ]; then
    TARGETS=(sqlite3 shell lua musl radbin lnk raddbg)
fi
for c in "${TARGETS[@]}"; do
    run_one_corpus "$c" "${REPS[$c]}" 300007 10007 2003
done
echo "ALL_PART2_PERF_DONE (${TARGETS[*]})"

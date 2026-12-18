#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"
RDIR="$ROOT/results/part1_records"
mkdir -p "$SHM_ROOT/p1cg_out" "$SHM_ROOT/p1cg_data"

run_dwarf_cg() {
    local c="$1"; local reps="$2"; local ev_tag="$3"; local ev="$4"; local per="$5"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1cg_out/cg_${c}_${ev_tag}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$RDIR/cg_${c}"
    mkdir -p "$cdir"
    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$ROOT/bin/buster-wf-cc-stock-g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi
    local runner="$SHM_ROOT/p1cg_data/run_cg_${c}_${ev_tag}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<%s;i++)); do' "$reps"
        for arg in "${STAT_CMD[@]}"; do printf ' %q' "$arg"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"
    local pd="$SHM_ROOT/p1cg_data/cg_${c}_${ev_tag}.perf.data"
    local att=0; local thr=1
    while [ "$thr" != "0" ] && [ "$att" -lt 4 ]; do
        att=$((att + 1))
        run_locked "Census #5489 DWARF CG stage split ($c $ev_tag)" 120 bash -c '
            set -euo pipefail
            PD="$1"; RUNNER="$2"; EV="$3"; PER="$4"; META="$5"
            { echo "=== CG BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            rm -f "$PD"
            taskset -c 2 perf record -e "$EV" -c "$PER" --call-graph dwarf,4096 -o "$PD" -- "$RUNNER"
            { echo "=== CG AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
        ' _ "$pd" "$runner" "$ev" "$per" "$cdir/cg_${ev_tag}.meta" 2> "$cdir/cg_${ev_tag}.err"
        thr=$(perf report -D -i "$pd" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
        if [ "$thr" != "0" ]; then per=$((per * 2 + 1)); fi
    done
    echo "throttle_events=$thr period=$per reps=$reps" > "$cdir/cg_${ev_tag}.throttle"
    if [ "$thr" != "0" ]; then echo "ERROR CG thr=$thr $c $ev_tag" >&2; exit 1; fi
    perf script -i "$pd" -F period,ip,sym 2>/dev/null | python3 "$ROOT/scripts/parse_cg.py" "$cdir/cg_${ev_tag}_stage_split.tsv"
    rm -f "$pd"
    rm -rf "$outdir"
    echo "CG_REFRESH_DONE $c $ev_tag thr=$thr"
}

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

python3 "$ROOT/scripts/summarize_5489.py"
echo "CG_REFRESH_ALL_DONE"

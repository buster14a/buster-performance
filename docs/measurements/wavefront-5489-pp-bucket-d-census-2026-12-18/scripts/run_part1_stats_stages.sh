#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"

PDIR="$ROOT/results/part1_stats"
rm -rf "$PDIR"
mkdir -p "$PDIR" "$SHM_ROOT/p1_out"

run_stages_one() {
    local c="$1"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1_out/stg_${c}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/stages_${c}"
    mkdir -p "$cdir"
    run_locked "Census #5489 perf-stages ($c)" 120 bash -c '
        set -euo pipefail
        CWD="$1"; WF="$2"; IN="$3"; OUT="$4"; META="$5"; LOG="$6"; shift 6
        { echo "=== STAGES BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
        cd "$CWD"
        taskset -c 2 "$WF" --perf-stages 5 "$IN" "$OUT" "$@" > "$LOG"
        { echo "=== STAGES AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
    ' _ "$CORP_CWD" "$ROOT/bin/buster-wf-stock" "${CORP_FILES[0]}" "$outdir/${c}.o" "$cdir/stages.meta" "$cdir/stages.txt" "${CORP_FLAGS[@]}" 2> "$cdir/stages.err"
    rm -rf "$outdir"
    echo "STAGES_DONE $c"
}

run_stat_one() {
    local c="$1"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p1_out/stat_${c}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/stat_${c}"
    mkdir -p "$cdir"

    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$ROOT/bin/buster-wf-cc-stock-g" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then
        STAT_CMD+=(-o "$outdir/${c}.o")
    else
        STAT_CWD="$outdir"
    fi

    run_locked "Census #5489 perf stat 3x4 ($c)" 120 bash -c '
        set -euo pipefail
        CWD="$1"; CDIR="$2"; shift 2
        cd "$CWD"
        taskset -c 2 "$@"
        { echo "=== STAT1 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/stat1.meta"
        taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat1.json" -e cycles:u,instructions:u,branches:u,branch-misses:u -- "$@"
        { echo "=== STAT1 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/stat1.meta"

        { echo "=== STAT2 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/stat2.meta"
        taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat2.json" -e L1-dcache-loads:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,l2_cache_req_stat.ic_dc_miss_in_l2:u -- "$@"
        { echo "=== STAT2 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/stat2.meta"

        { echo "=== STAT3 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/stat3.meta"
        taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat3.json" -e op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,ex_ret_ops:u -- "$@"
        { echo "=== STAT3 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/stat3.meta"
    ' _ "$STAT_CWD" "$cdir" "${STAT_CMD[@]}" 2> "$cdir/stat.err"

    rm -rf "$outdir"
    echo "STAT_DONE $c"
}

for c in sqlite3 shell radbin lnk raddbg; do
    run_stages_one "$c"
done
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    run_stat_one "$c"
done
echo "ALL_PART1_STATS_STAGES_DONE"

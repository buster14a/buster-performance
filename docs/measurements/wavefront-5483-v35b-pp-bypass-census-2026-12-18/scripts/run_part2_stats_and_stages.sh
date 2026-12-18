#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"

PDIR="$ROOT/results/part2_stats"
rm -rf "$PDIR"
mkdir -p "$PDIR" "$SHM_ROOT/p2_out"

run_stages_one() {
    local tag="$1"
    local c="$2"
    local wf_bin="$3"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p2_out/stg_${tag}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/stages_${tag}"
    mkdir -p "$cdir"
    run_locked "Census #5483 V3.5-B perf-stages ($tag)" 120 bash -c '
        set -euo pipefail
        CWD="$1"; WF="$2"; IN="$3"; OUT="$4"; META="$5"; LOG="$6"; shift 6
        { echo "=== STAGES BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
        cd "$CWD"
        taskset -c 2 "$WF" --perf-stages 5 "$IN" "$OUT" "$@" > "$LOG"
        { echo "=== STAGES AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
    ' _ "$CORP_CWD" "$wf_bin" "${CORP_FILES[0]}" "$outdir/${c}.o" "$cdir/stages.meta" "$cdir/stages.txt" "${CORP_FLAGS[@]}" 2> "$cdir/stages.err"
    rm -rf "$outdir"
    echo "STAGES_DONE $tag"
}

run_stat_one() {
    local tag="$1"
    local c="$2"
    local bin="$3"
    setup_corpus_vars "$c"
    local outdir="$SHM_ROOT/p2_out/stat_${tag}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    local cdir="$PDIR/stat_${tag}"
    mkdir -p "$cdir"

    local STAT_CWD="$CORP_CWD"
    local STAT_CMD=("$bin" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then
        STAT_CMD+=(-o "$outdir/${c}.o")
    else
        STAT_CWD="$outdir"
    fi

    run_locked "Census #5483 V3.5-B perf stat 3x4 ($tag)" 120 bash -c '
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
    echo "STAT_DONE $tag"
}

for c in sqlite3 shell radbin lnk raddbg; do
    run_stages_one "$c" "$c" "$ROOT/bin/buster-wf-stock"
done
for c in radbin lnk raddbg; do
    run_stages_one "${c}_shift15" "$c" "$ROOT/bin/buster-wf-shift15"
done

for c in sqlite3 shell lua musl radbin lnk raddbg; do
    run_stat_one "$c" "$c" "$ROOT/bin/buster-wf-cc-stock-g"
done
for c in radbin lnk raddbg; do
    run_stat_one "${c}_shift15" "$c" "$ROOT/bin/buster-wf-cc-shift15-g"
done

echo "ALL_PART2_STATS_AND_STAGES_DONE"

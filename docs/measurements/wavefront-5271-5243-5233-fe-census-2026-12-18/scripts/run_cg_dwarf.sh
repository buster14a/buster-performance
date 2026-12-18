#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
BIN="$ROOT/bin/buster-wf-cc-stock-g"
CGDIR="$ROOT/results/lbr_cg"
mkdir -p "$CGDIR" "$SHM_ROOT/cg_out"
rm -f "$CGDIR"/*.err "$CGDIR"/*.txt "$CGDIR"/*.throttle

for spec in "musl:20:cycles" "musl:20:l2dc" "raddbg:15:cycles" "raddbg:15:l2dc" "sqlite3:40:cycles" "lua:40:cycles" "radbin:30:cycles" "lnk:30:cycles"; do
    IFS=: read -r c reps ev <<< "$spec"
    setup_corpus_vars "$c"
    outdir="$SHM_ROOT/cg_out/${c}_${ev}"
    rm -rf "$outdir" && mkdir -p "$outdir"
    STAT_CWD="$CORP_CWD"
    STAT_CMD=("$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    if [ "$CORP_SINGLE" = "1" ]; then STAT_CMD+=(-o "$outdir/${c}.o"); else STAT_CWD="$outdir"; fi
    runner="$SHM_ROOT/cg_out/run_${c}_${ev}.sh"
    {
        echo '#!/usr/bin/env bash'
        echo 'set -euo pipefail'
        printf 'cd %q\n' "$STAT_CWD"
        printf 'for ((i=0;i<%s;i++)); do' "$reps"
        for a in "${STAT_CMD[@]}"; do printf ' %q' "$a"; done
        printf '; done\n'
    } > "$runner"
    chmod +x "$runner"
    pdata="$SHM_ROOT/cg_out/${c}_${ev}_dwarf.perf.data"
    if [ "$ev" = "cycles" ]; then
        EV_SPEC="cycles:u"
        PER="500009"
    else
        EV_SPEC="cpu/event=0x64,umask=0x08/u"
        PER="3001"
    fi

    run_locked "Census #5271/#5233 DWARF callgraph ($c $ev)" 90 bash -c '
        set -euo pipefail
        PDATA="$1"; RUNNER="$2"; EV_SPEC="$3"; PER="$4"
        rm -f "$PDATA"
        taskset -c 2 perf record -e "$EV_SPEC" -c "$PER" --call-graph dwarf,4096 -o "$PDATA" -- "$RUNNER"
    ' _ "$pdata" "$runner" "$EV_SPEC" "$PER" 2> "$CGDIR/${c}_${ev}.err"

    thr=$(perf report -D -i "$pdata" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
    echo "throttle_events=$thr" > "$CGDIR/${c}_${ev}.throttle"
    for sym in wf_t1_intern_24_entry_cold wf_t1s_intern_8_cold wf_intern_l2 wf_register_define wf_pp_define_full_cold; do
        perf report --stdio --no-children -n -G -g graph,0.1,caller --symbol-filter="$sym" --percent-limit=0.01 -i "$pdata" > "$CGDIR/${c}_${ev}_${sym}_callers.txt" 2>/dev/null || true
    done
    rm -f "$pdata"
    rm -rf "$outdir"
    echo "DONE_CG $c $ev throttle=$thr"
done
echo "DWARF_CG_DONE"

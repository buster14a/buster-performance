#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5290-5258/common.sh

WDIR="$ROOT/corpora/rad/raddebugger/build"
BIN_IO="$ROOT/bin/bench_inc_io"
BIN_RUN="$ROOT/bin/run_io_bench"
OUT_TSV="$ROOT/part_b/out/io_bench_results.tsv"

printf "label\tfiles\tbytes\treads\tmmaps\touter_med_ms\touter_min_ms\touter_max_ms\tproc_med_ms\tio_med_ms\ttsc_io_M\ttsc_spawn_M\ttsc_work_M\ttsc_join_M\tcyc_u_M\tcyc_k_M\tins_u_M\tmin_flt\tmaj_flt\tperf_run_pct\n" > "$OUT_TSV"

# 1. Empty control 1T (CPU 2) — ~0.3s hold
echo ">>> Batch 1/6: empty 1T <<<" >&2
run_locked_cpu2 bash -ec '
    BIN_RUN="$1"; BIN_IO="$2"; WDIR="$3"; OUT="$4"
    for thp in on off; do
        "$BIN_RUN" "empty_1T_thp-${thp}" 21 5 -- "$BIN_IO" "$WDIR" "/dev/null" 1 "$thp" empty 0 0 | tee -a "$OUT"
    done
' -- "$BIN_RUN" "$BIN_IO" "$WDIR" "$OUT_TSV"

# 2. Empty control 8T (cores 0-7) — ~0.4s hold
echo ">>> Batch 2/6: empty 8T <<<" >&2
run_locked_cores07 bash -ec '
    BIN_RUN="$1"; BIN_IO="$2"; WDIR="$3"; OUT="$4"
    for thp in on off; do
        "$BIN_RUN" "empty_8T_thp-${thp}" 21 5 -- "$BIN_IO" "$WDIR" "/dev/null" 8 "$thp" empty 0 0 | tee -a "$OUT"
    done
' -- "$BIN_RUN" "$BIN_IO" "$WDIR" "$OUT_TSV"

# 3. raddbg 1T (CPU 2) — ~2.5s hold
echo ">>> Batch 3/6: raddbg 1T <<<" >&2
run_locked_cpu2 bash -ec '
    BIN_RUN="$1"; BIN_IO="$2"; WDIR="$3"; OUT="$4"; LST="$5"
    for mode in read_all read_split hybrid_touch hybrid_notouch; do
        kf=0
        if [ "$mode" = "hybrid_touch" ] || [ "$mode" = "hybrid_notouch" ]; then kf=1; fi
        for thp in on off; do
            "$BIN_RUN" "raddbg_${mode}_1T_thp-${thp}" 15 5 -- "$BIN_IO" "$WDIR" "$LST" 1 "$thp" "$mode" "$kf" 0 | tee -a "$OUT"
        done
    done
    for mode in read_all read_split; do
        for thp in on off; do
            "$BIN_RUN" "raddbg_${mode}_lpt1_kf1_1T_thp-${thp}" 15 5 -- "$BIN_IO" "$WDIR" "$LST" 1 "$thp" "$mode" 1 1 | tee -a "$OUT"
        done
    done
' -- "$BIN_RUN" "$BIN_IO" "$WDIR" "$OUT_TSV" "$ROOT/part_b/lists/raddbg_files.tsv"

# 4. raddbg 8T (cores 0-7) — ~2.5s hold
echo ">>> Batch 4/6: raddbg 8T <<<" >&2
run_locked_cores07 bash -ec '
    BIN_RUN="$1"; BIN_IO="$2"; WDIR="$3"; OUT="$4"; LST="$5"
    for mode in read_all read_split hybrid_touch hybrid_notouch; do
        kf=0
        if [ "$mode" = "hybrid_touch" ] || [ "$mode" = "hybrid_notouch" ]; then kf=1; fi
        for thp in on off; do
            "$BIN_RUN" "raddbg_${mode}_8T_thp-${thp}" 15 5 -- "$BIN_IO" "$WDIR" "$LST" 8 "$thp" "$mode" "$kf" 0 | tee -a "$OUT"
        done
    done
    for mode in read_all read_split; do
        for thp in on off; do
            "$BIN_RUN" "raddbg_${mode}_lpt1_kf1_8T_thp-${thp}" 15 5 -- "$BIN_IO" "$WDIR" "$LST" 8 "$thp" "$mode" 1 1 | tee -a "$OUT"
        done
    done
' -- "$BIN_RUN" "$BIN_IO" "$WDIR" "$OUT_TSV" "$ROOT/part_b/lists/raddbg_files.tsv"

# 5. radbin + lnk 1T (CPU 2) — ~2s hold
echo ">>> Batch 5/6: radbin+lnk 1T <<<" >&2
run_locked_cpu2 bash -ec '
    BIN_RUN="$1"; BIN_IO="$2"; WDIR="$3"; OUT="$4"; ROOT="$5"
    for corpus in radbin lnk; do
        LST="$ROOT/part_b/lists/${corpus}_files.tsv"
        for mode in read_all read_split hybrid_touch hybrid_notouch; do
            kf=0
            if [ "$mode" = "hybrid_touch" ] || [ "$mode" = "hybrid_notouch" ]; then kf=1; fi
            for thp in on off; do
                "$BIN_RUN" "${corpus}_${mode}_1T_thp-${thp}" 15 5 -- "$BIN_IO" "$WDIR" "$LST" 1 "$thp" "$mode" "$kf" 0 | tee -a "$OUT"
            done
        done
    done
' -- "$BIN_RUN" "$BIN_IO" "$WDIR" "$OUT_TSV" "$ROOT"

# 6. radbin + lnk 8T (cores 0-7) — ~2s hold
echo ">>> Batch 6/6: radbin+lnk 8T <<<" >&2
run_locked_cores07 bash -ec '
    BIN_RUN="$1"; BIN_IO="$2"; WDIR="$3"; OUT="$4"; ROOT="$5"
    for corpus in radbin lnk; do
        LST="$ROOT/part_b/lists/${corpus}_files.tsv"
        for mode in read_all read_split hybrid_touch hybrid_notouch; do
            kf=0
            if [ "$mode" = "hybrid_touch" ] || [ "$mode" = "hybrid_notouch" ]; then kf=1; fi
            for thp in on off; do
                "$BIN_RUN" "${corpus}_${mode}_8T_thp-${thp}" 15 5 -- "$BIN_IO" "$WDIR" "$LST" 8 "$thp" "$mode" "$kf" 0 | tee -a "$OUT"
            done
        done
    done
' -- "$BIN_RUN" "$BIN_IO" "$WDIR" "$OUT_TSV" "$ROOT"

echo "ALL PART B COMPLETE!" >&2

#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/5221-neon/scripts/common.sh"

COLD_CSV="$ROOT/results/cold_cc/cold_perf_stat.tsv"
printf "corpus\tpad\tvariant\tpass\trep\tcycles_u\tinsns_u\tbranches_u\tbmiss_u\tstq_u\tstdisp_u\tstli_u\tmin_run_pct\n" > "$COLD_CSV"

for pad in 0 1040 2080; do
    for spec in "musl1336:4" "lua33:4" "sqlite3:6" "raddbg:4"; do
        c="${spec%%:*}"
        r="${spec##*:}"
        logf="$ROOT/logs/cold_cc/${c}_p${pad}.log"
        : > "$logf"
        run_locked "Wavefront #5221 9700X cold perf stat ${c} p${pad}" 120 "$logf" \
            "$ROOT/scripts/cold_pair_worker.sh" "$c" "$pad" "$r" "$logf"
    done
done

for spec in "shell:6" "radbin:6" "lnk:6" "dense_punct:6" "mixed_density:6"; do
    c="${spec%%:*}"
    r="${spec##*:}"
    logf="$ROOT/logs/cold_cc/${c}_p0.log"
    : > "$logf"
    run_locked "Wavefront #5221 9700X cold perf stat ${c} p0" 120 "$logf" \
        "$ROOT/scripts/cold_pair_worker.sh" "$c" 0 "$r" "$logf"
done

echo "COLD_CC_DONE"

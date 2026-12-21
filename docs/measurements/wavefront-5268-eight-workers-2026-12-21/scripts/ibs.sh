#!/bin/bash
# ibs.sh LABEL: one warm cohort (m.*: the eight on one file; pm.*: a copy of the file a worker; 600 compiles in one
# process a worker) under IBS op sampling with data sources and latencies on its CPUs (every 300,007 ops), inside one
# hold of the lock. Writes the driver's loads by the level that served them (count, latency percentiles in cycles) and
# the functions whose loads were served from L3 and from memory. The samples themselves are removed.
set -u
cd "$(dirname "$0")"
. ./common.sh
label=${1:?a label}
reps=600
out=results/ibs
mkdir -p "$out" "$SHM"
status=0
hold_notes "$out" "before $label"
cpus=$(cpus_of "$label") || exit 1
policy=${label#p}
prefix=$(thp_prefix "$policy") || exit 1
source="$sqlite/sqlite3.c"
[[ $label == pm.* ]] && source="$W/copies/sqlite3.w%w.c"
command=("$BIN/allcore" cohort --cpus "$cpus" --loops 1 --label "$label" --out "$out/$label.rows.tsv" -- "$BIN/buster-wf" --bench-warm "$reps" "$source" "$SHM/i.$label.w%w.o" "${SQLITE_OPTIONS[@]}")
perf record -q -a -C "$cpus" -e ibs_op/cnt_ctl=1/ -c 300007 -d -W -o "$SHM/ibs.$label.data" -- $prefix "${command[@]}" > "$out/$label.record.txt" 2>&1 || status=1
perf report -i "$SHM/ibs.$label.data" --stats 2>&1 | grep -iE "sample|throttle|lost" > "$out/$label.stats.txt"
workers=$(awk -F, '{ print NF }' <<< "$cpus")
perf script -i "$SHM/ibs.$label.data" -F comm,ip,sym,weight,data_src 2> /dev/null | awk -v compiles=$((workers * (reps + 1))) -v period=300007 -v rawfile="$out/$label.raw-lines.txt" '
$1 == "buster-wf" && /OP LOAD/ {
    level = "other"
    if ($0 ~ /LVL L1 hit/) level = "L1"; else if ($0 ~ /LVL LFB/) level = "fill buffer"; else if ($0 ~ /LVL L2 hit/) level = "L2"; else if ($0 ~ /LVL L3 hit/) level = "L3"; else if ($0 ~ /RAM hit/) level = "memory"
    # fields: comm, data source (number), its text, weight (latency in cycles), ip, symbol
    weight = $(NF - 2) + 0
    sym = $NF
    if (raw < 5) { raw += 1; print $0 > rawfile }
    n[level] += 1; w[level, n[level]] = weight; total[level] += weight
    if (level == "memory" || level == "L3") { f[level, sym] += 1; fw[level, sym] += weight; syms[sym] = 1 }
    loads += 1
}
END {
    printf "load samples %d; one sample is %.1f loads a compile (%d compiles, a sample every %d ops)\n", loads, period / compiles, compiles, period
    printf "%-12s %12s %10s %8s %8s %8s %8s %10s\n", "level", "loads/compile", "mean", "p10", "p50", "p90", "p99", "over 1000"
    split("L1,fill buffer,L2,L3,memory,other", order, ",")
    for (k = 1; k <= 6; k += 1) {
        level = order[k]; m = n[level]; if (m == 0) continue
        delete a; over = 0
        for (i = 1; i <= m; i += 1) { a[i] = w[level, i] + 0; if (a[i] > 1000) over += 1 }
        asort(a)
        printf "%-12s %12.0f %10.1f %8d %8d %8d %8d %9.1f%%\n", level, m * period / compiles, total[level] / m, a[int(m * 0.10) + 1], a[int(m * 0.50) + 1], a[int(m * 0.90) + 1], a[int(m * 0.99) + 1], 100 * over / m
    }
    for (k = 4; k <= 5; k += 1) {
        level = order[k]
        printf "\nfunctions whose loads were served from %s: loads a compile, mean latency\n", level
        for (s in syms) { if (f[level, s] > 0) printf "%10.0f %8.0f %s\n", f[level, s] * period / compiles, fw[level, s] / f[level, s], s | "sort -rn | head -25" }
        close("sort -rn | head -25")
    }
}' > "$out/$label.levels.txt" || status=1
rm -f "$SHM/ibs.$label.data"
hold_notes "$out" "after $label"
if ((status == 0)); then date -u +%FT%TZ > "$out/$label.done"; fi
exit $status

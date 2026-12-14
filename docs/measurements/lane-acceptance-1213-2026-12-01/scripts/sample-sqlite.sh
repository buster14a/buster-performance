#!/usr/bin/env bash
# sample-sqlite.sh OUT SAMPLE BUILD...: one hold of the lock: sqlite3.c by -c on one lane (CPU 2), three times for each
# build in an order rotated by sample, each run under perf stat around bin/rusage, with /proc/vmstat's compaction and
# huge page counters read before and after it (the whole host's). Rows to OUT/rows.tsv: sample, build, rep, rusage's
# fields, user and kernel cycles, user instructions, then the counters' deltas; the host's memory to OUT/host.txt.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1 sample=$2; shift 2
builds=("$@")
n=${#builds[@]}
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
copts=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
work=/dev/shm/1213-claude/sample
mkdir -p "$out" "$work"
keys='compact_stall|compact_success|pgmigrate_success|thp_fault_alloc|thp_fault_fallback|allocstall_normal'
snap() { grep -E "^($keys) " /proc/vmstat | sort | awk '{ printf "%s ", $2 }'; }
{ echo "sample $sample $(date -u +%FT%TZ)"; free -m | sed -n 2,3p; grep Normal /proc/buddyinfo; cat /proc/loadavg; } >> "$out/host.txt"
for ((k = 0; k < n; k += 1)); do
    b=${builds[$(( (k + sample) % n ))]}
    for r in 1 2 3; do
        rm -rf "$work/o" "$work/ru.txt"; mkdir -p "$work/o"
        before=$(snap)
        (cd "$work/o" && perf stat -x, -e cycles:u,cycles:k,instructions:u -o "$work/perf.csv" -- \
            $D/bin/rusage "$work/ru.txt" -- taskset -c 2 "$D/bin/$b" --lanes 1 -c "${copts[@]}" "$corpus/sqlite/sqlite3.c" > /dev/null 2>&1)
        after=$(snap)
        deltas=$(paste <(tr ' ' '\n' <<< "$before") <(tr ' ' '\n' <<< "$after") | awk 'NF == 2 { printf "%d\t", $2 - $1 }')
        perf=$(awk -F, '$3 ~ /^cycles:u/ { u = $1 } $3 ~ /^cycles:k/ { k = $1 } $3 ~ /^instructions:u/ { i = $1 } END { printf "%s\t%s\t%s", u, k, i }' "$work/perf.csv")
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$sample" "$b" "$r" "$(cat "$work/ru.txt" 2> /dev/null || echo -)" "$perf" "$deltas" >> "$out/rows.tsv"
    done
done
rm -rf "$work"

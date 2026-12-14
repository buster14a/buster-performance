#!/bin/bash
# Medians of the measured rounds (round 0, the warm-up, left out): summary.tsv.
set -uo pipefail
. "$(dirname "$0")/common.sh"
median() { sort -g | awk '{ v[NR] = $1 } END { if (NR % 2) print v[(NR + 1) / 2]; else print (v[NR / 2] + v[NR / 2 + 1]) / 2 }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
{
    printf 'compile\tpath\truns\ttask-clock ms\tcycles:u\tinstructions:u\tcycles:k\n'
    for corpus in sqlite lua musl empty sqliteplain; do
        for path in $(configs_of $corpus); do
            files=$(ls "$R/results/compile/$corpus/$path".perf.* | grep -v '\.perf\.0$')
            printf '%s\t%s\t%s' "$corpus" "$path" "$(echo "$files" | wc -l)"
            for event in task-clock cycles:u instructions:u cycles:k; do
                printf '\t%s' "$(for f in $files; do field "$event" "$f"; done | median)"
            done
            printf '\n'
        done
    done
    printf '\nrun\tpath\truns\ttask-clock ms\tcycles:u\tinstructions:u\n'
    for p in speedtest1 musl arithmetic calls closures strings tables; do
        for path in full tape; do
            files=$(ls "$R/results/runtime/$p/$path".*.perf 2>/dev/null | grep -v '\.0\.perf$')
            [ -n "$files" ] || continue
            printf '%s\t%s\t%s' "$p" "$path" "$(echo "$files" | wc -l)"
            for event in task-clock cycles:u instructions:u; do
                printf '\t%s' "$(for f in $files; do field "$event" "$f"; done | median)"
            done
            printf '\n'
        done
    done
} > $R/results/summary.tsv
cat $R/results/summary.tsv

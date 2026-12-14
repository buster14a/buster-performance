#!/bin/bash
# The medians of results/: each corpus's compile (task-clock ms, user cycles, user instructions, kernel cycles) and
# each program's run (task-clock ms, user cycles, user instructions), by path, rounds 1 and up (round 0 is a warm-up).
set -euo pipefail
R=$(cd "$(dirname "$0")/../results" && pwd)
median() { sort -g | awk '{ v[NR] = $1 } END { if (NR % 2) print v[(NR + 1) / 2]; else print (v[NR / 2] + v[NR / 2 + 1]) / 2 }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
printf 'compile\tpath\truns\ttask-clock ms\tcycles:u\tinstructions:u\tcycles:k\n'
for corpus in sqlite lua musl empty; do
    for path in direct tape; do
        files=$(ls "$R/compile/$corpus/$path".perf.* | grep -v '\.perf\.0$')
        printf '%s\t%s\t%s' "$corpus" "$path" "$(echo "$files" | wc -l)"
        for event in task-clock cycles:u instructions:u cycles:k; do
            printf '\t%s' "$(for f in $files; do field "$event" "$f"; done | median)"
        done
        printf '\n'
    done
done
printf '\nrun\tpath\truns\ttask-clock ms\tcycles:u\tinstructions:u\n'
for program in speedtest1 arithmetic calls closures strings tables musl; do
    for path in direct tape; do
        files=$(ls "$R/runtime/$program/$path".*.perf | grep -v "/$path\.0\.perf$")
        printf '%s\t%s\t%s' "$program" "$path" "$(echo "$files" | wc -l)"
        for event in task-clock cycles:u instructions:u; do
            printf '\t%s' "$(for f in $files; do field "$event" "$f"; done | median)"
        done
        printf '\n'
    done
done

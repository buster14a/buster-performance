#!/bin/bash
# The medians of results/heap-probe/ (heap-probe.sh; or the directory given, with VARIANTS for small-probe.sh's): each corpus's compile by each variant (task-clock ms, user and
# kernel cycles, user instructions, page faults), rounds 1 and up (round 0 is a warm-up).
set -euo pipefail
R=${1:-$(cd "$(dirname "$0")/../results/heap-probe" && pwd)}
median() { sort -g | awk '{ v[NR] = $1 } END { m = NR % 2 ? v[(NR + 1) / 2] : (v[NR / 2] + v[NR / 2 + 1]) / 2; if (m >= 1000) printf "%.0f\n", m; else printf "%.2f\n", m }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
printf 'corpus\tvariant\truns\ttask-clock ms\tcycles:u\tcycles:k\tinstructions:u\tpage-faults\n'
for corpus in empty lua; do
    for variant in ${VARIANTS:-direct tape0 tape1 tape2}; do
        files=$(ls "$R/$corpus.$variant".[0-9]* | grep -v "\.$variant\.0$")
        printf '%s\t%s\t%s' "$corpus" "$variant" "$(echo "$files" | wc -l)"
        for event in task-clock cycles:u cycles:k instructions:u page-faults; do
            printf '\t%s' "$(for f in $files; do field "$event" "$f"; done | median)"
        done
        printf '\n'
    done
done

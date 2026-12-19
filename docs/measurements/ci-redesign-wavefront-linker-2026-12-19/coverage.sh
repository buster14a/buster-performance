#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Did each configuration of each sampled run execute every heading of the
# inventory at the commit it tested, once?
#   coverage.sh HEADINGS RUNS BUSTER_CHECKOUT > coverage/headings.tsv
# HEADINGS is runlogs.sh's headings table (cohort, run, job, row, item,
# status, title). Runs is the record's runs.tsv (run and sha columns).
set -euo pipefail
headings=${1:?HEADINGS} runs=${2:?RUNS} checkout=${3:?BUSTER_CHECKOUT}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
if [[ "$headings" == *.xz ]]; then xz -dc "$headings"; else cat "$headings"; fi |
    awk -F'\t' '$4 == "vector" || $4 == "native" {
        config = $4 == "native" ? "native" : (substr($5, 1, 1) == "n" ? "none" : substr($5, 1, 1) == "a" ? "address" : substr($5, 1, 1) == "t" ? "thread" : substr($5, 1, 1) == "m" ? "memory" : "?")
        print $2 "\t" $1 "\t" config "\t" $7
    }' > "$work/reported"
awk -F'\t' 'NR == 1 { for (i = 1; i <= NF; i++) if ($i == "run") r = i; else if ($i == "sha") s = i; next }
    { print $r "\t" $s }' "$runs" > "$work/shas"
printf 'run\tcohort\tsha\tconfig\tinventory\texecuted\tdistinct\tmissing\textra\trepeated\n'
cut -f1 "$work/reported" | sort -u | while IFS= read -r run; do
    sha=$(awk -F'\t' -v run="$run" '$1 == run { print $2; exit }' "$work/shas")
    cohort=$(awk -F'\t' -v run="$run" '$1 == run { print $2; exit }' "$work/reported")
    if ! git -C "$checkout" show "$sha:tools/ci/correctness.tests" 2> /dev/null | sed -n 's/^== //p' | sed -E 's/ \[[0-9]+ CPUs?\]$//' | sort > "$work/inventory"; then
        printf '%s\t%s\t%s\tall\tunresolved\t-\t-\t-\t-\t-\n' "$run" "$cohort" "$sha"
        continue
    fi
    for config in native none address thread memory; do
        awk -F'\t' -v run="$run" -v config="$config" '$1 == run && $3 == config { print $4 }' "$work/reported" | sort > "$work/executed"
        [[ -s "$work/executed" ]] || continue
        sort -u "$work/executed" > "$work/distinct"
        printf '%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\n' "$run" "$cohort" "$sha" "$config" \
            "$(wc -l < "$work/inventory")" "$(wc -l < "$work/executed")" "$(wc -l < "$work/distinct")" \
            "$(comm -23 "$work/inventory" "$work/distinct" | wc -l)" "$(comm -13 "$work/inventory" "$work/distinct" | wc -l)" \
            "$(uniq -d "$work/executed" | wc -l)"
    done
done

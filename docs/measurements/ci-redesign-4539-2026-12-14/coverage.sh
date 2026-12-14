#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Did each configuration of each sampled queue run execute every heading of the
# inventory at the commit it tested, once?
#
#   coverage.sh RAW HEADINGS BUSTER_CHECKOUT > coverage.tsv
#
# HEADINGS is runlogs.sh's headings table (headerless, xz or plain). For each
# run and configuration (native none; vector none, address, thread, memory) it
# compares the titles the parallel runner reported across the configuration's
# shards with tools/ci/correctness.tests's "== " headings at the run's commit,
# both without their "[N CPUs]" budgets. Columns:
#   run sha config inventory executed distinct missing extra repeated
# where missing counts inventory headings no shard reported, extra reported
# titles the inventory lacks and repeated titles reported more than once.
set -euo pipefail
raw=${1:?RAW} headings=${2:?HEADINGS} checkout=${3:?BUSTER_CHECKOUT}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
if [[ "$headings" == *.xz ]]; then xz -dc "$headings"; else cat "$headings"; fi |
    awk -F'\t' '$4 == "vector" || $4 == "native" {
        config = $4 == "native" ? "native" : (substr($5, 1, 1) == "n" ? "none" : substr($5, 1, 1) == "a" ? "address" : substr($5, 1, 1) == "t" ? "thread" : substr($5, 1, 1) == "m" ? "memory" : "?")
        print $2 "\t" config "\t" $7
    }' > "$work/reported"
cat "$raw"/*/runs-9700x.yml-merge_group.json | jq -r '.[] | [.id, .head_sha] | @tsv' | sort -u > "$work/shas"
printf 'run\tsha\tconfig\tinventory\texecuted\tdistinct\tmissing\textra\trepeated\n'
cut -f1 "$work/reported" | sort -u | while IFS= read -r run; do
    sha=$(awk -F'\t' -v run="$run" '$1 == run { print $2; exit }' "$work/shas")
    if ! git -C "$checkout" show "$sha:tools/ci/correctness.tests" 2> /dev/null | sed -n 's/^== //p' | sed -E 's/ \[[0-9]+ CPUs?\]$//' | sort > "$work/inventory"; then
        printf '%s\t%s\tall\tunresolved\t-\t-\t-\t-\t-\n' "$run" "$sha"
        continue
    fi
    for config in native none address thread memory; do
        awk -F'\t' -v run="$run" -v config="$config" '$1 == run && $2 == config { print $3 }' "$work/reported" | sort > "$work/executed"
        sort -u "$work/executed" > "$work/distinct"
        printf '%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\n' "$run" "$sha" "$config" \
            "$(wc -l < "$work/inventory")" "$(wc -l < "$work/executed")" "$(wc -l < "$work/distinct")" \
            "$(comm -23 "$work/inventory" "$work/distinct" | wc -l)" "$(comm -13 "$work/inventory" "$work/distinct" | wc -l)" \
            "$(uniq -d "$work/executed" | wc -l)"
    done
done

#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042: the campaign's cost and queue impact from its receipts, beside the reader's own `costs`.
#   impact.sh ROOT REPORT.json > impact.txt
# Lease, measurement and queue spans come from the reader's report (one per attempt); the settle waits and the other
# CPUs' load per capture from attempts/*/sentinels.tsv; whom each hold delayed from waiters-before/after
# (scripts/waiters.sh): a waiter present at the release was delayed by up to the whole hold.
set -euo pipefail
export LC_ALL=C
root=$1 report=$2
stats()
{
    sort -g | awk -v label="$1" '{v[NR] = $1; s += $1} END {
        if (NR == 0) {printf "%s: none\n", label; exit}
        printf "%s: n %d, total %.1f, mean %.2f, median %.2f, p90 %.2f, max %.2f\n", label, NR, s, s / NR,
            v[int((NR + 1) / 2)], v[int(0.9 * (NR - 1)) + 1], v[NR]}'
}
jq -r '.attempts[] | select(.lease_ms != null) | .lease_ms / 1000' "$report" | stats "lease (s)"
jq -r '.attempts[] | select(.measurement_ms != null) | .measurement_ms / 1000' "$report" | stats "measurement (s)"
jq -r '.attempts[] | select(.queue_ms != null) | .queue_ms / 1000' "$report" | stats "queue wait (s)"
for s in sqlite-object lua-unit-object lua-arithmetic; do
    cat "$root"/attempts/*/sentinels.tsv | awk -v s="$s" '$1 == s && $2 != "null" {print $2 / 1000}' | stats "$s capture (s)"
    cat "$root"/attempts/*/sentinels.tsv | awk -v s="$s" '$1 == s && $3 != "null" {print $3}' | stats "$s other CPUs busy"
    cat "$root"/attempts/*/sentinels.tsv | awk -v s="$s" '$1 == s && $5 != "" && $5 != "null" {print $5}' | stats "$s settle (s)"
done
cat "$root"/attempts/*/sentinels.tsv | awk '$3 != "null" && $3 >= 0.25' | wc -l | sed 's/^/captures at 0.25 busy CPUs or more: /'
bash "$(dirname -- "${BASH_SOURCE[0]}")/waiters.sh" "$root" > "$root/waiters.tsv.tmp"
holds=$(ls -d "$root"/attempts/*/ | wc -l)
awk -F '\t' -v holds="$holds" 'NR > 1 && $5 != "canary" {
        n[$2]++; held[$2 "\t" $1] = 1; who[$5 "\t" $6] = 1; kinds[$2 "\t" $5]++
    }
    END {
        for (k in held) {split(k, a, "\t"); with[a[1]]++}
        printf "holds: %d; with someone waiting when taken: %d (%d waiters); at release: %d (%d waiters)\n",
            holds, with["before"], n["before"], with["after"], n["after"]
        printf "waiters at release by kind: session %d, ci %d\n", kinds["after\tsession"], kinds["after\tci"]
        for (k in who) distinct++
        printf "distinct waiting commands: %d\n", distinct
    }' "$root/waiters.tsv.tmp"
# The delay each hold imposed: a waiter at the release had waited min(its wait, the hold) for this hold.
for attempt in "$root"/attempts/*/; do
    [[ -f "$attempt/wrapper.tsv" && -f "$attempt/acquired_ns" && -f "$attempt/waiters-after" ]] || continue
    released=$(awk -F '\t' '$1 == "released_ns" {print $2}' "$attempt/wrapper.tsv")
    acquired=$(cat "$attempt/acquired_ns")
    awk -F '\t' -v hold="$(awk -v a="$acquired" -v b="$released" 'BEGIN {print (b - a) / 1e9}')" \
        '$3 !~ /2042-claude/ {print ($1 < hold ? $1 : hold)}' "$attempt/waiters-after"
done | stats "delay imposed on waiters at release (s)"
rm -f "$root/waiters.tsv.tmp"

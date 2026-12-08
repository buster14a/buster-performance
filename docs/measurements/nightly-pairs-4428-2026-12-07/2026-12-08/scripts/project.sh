#!/bin/bash
# The 9 December cycle after 8 December's snapshot failed: the window's plan by main's planner and by buster#4475's,
# then the pair the rule dispatches completing with no moves. TOOL_MAIN and TOOL_RULE are `nightly` built from buster's
# tools/ci/nightly.c at 4c15876a2 (main at 03:40 UTC on 8 December) and 1db17f38d (#4475's head).
# INPUTS has the coordinator dry run's states.tsv, facts.tsv and ledger.tsv, uncompressed.
set -euo pipefail
main=$1 rule=$2 in=$3 out=$4
t() { date -u -d "$1" +%s; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
# The dry run appended its own cycle line for the date, which a second cycle line would duplicate, and the facts hold
# a backlog run still in flight at 03:40 UTC (47980454879), which leaves the window's plan nothing to dispatch.
grep -v $'^cycle\t2026-12-09\t' "$in/ledger.tsv" > "$work/ledger.tsv"
grep -v $'^run\t47980454879\t' "$in/facts.tsv" > "$work/facts.tsv"
cp "$in/states.tsv" "$work/states.tsv"
: > "$work/empty.tsv"
pin=$(awk -F'\t' '$1=="state" {s=$2} END {print s}' "$work/states.tsv")
parent=$(awk -F'\t' -v p="$pin" '$1=="state" && $2==p {print $3}' "$work/states.tsv")
host='9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3'
protocol=5c5ef51e811561633ecfd7c0d736398eedb82003
cycle=$(printf 'cycle\t2026-12-09\t%s\t99000000002\t%s' "$pin" "$(t 2026-12-08T21:00Z)")
deferred=$(printf 'run\t99000000004\t1\t%s\tworkflow_dispatch\tsnapshot\t20261209.99000000002.1.defer\t%s\t%s\tok\tskip\tfull\tdeferred\t-\t-\t%s\t-\t-' \
    "$pin" "$(t 2026-12-08T21:05Z)" "$(t 2026-12-08T21:50Z)" "$protocol")
paired=$(printf 'run\t99000000003\t1\t%s\tworkflow_dispatch\tsnapshot\t20261209.99000000002.10001.admit\t%s\t%s\tnone\tadmit\tfull\tcomplete\t-\t%s\t%s\t-\t%s' \
    "$pin" "$(t 2026-12-09T01:05Z)" "$(t 2026-12-09T01:40Z)" "$host" "$protocol" "$parent")
plan()
{
    local tool=$1 ledger=$2 now=$3 name=$4
    "$tool" plan --states "$work/states.tsv" --ledger "$ledger" --facts "$work/facts.tsv" --now "$(t "$now")" --main "$pin" \
        --mode dry-run --coordinator 99000000002 --sequence 10001 --pending "$work/empty.tsv" --refs "$work/empty.tsv" \
        --report "$out/report-$name.md" --override '' --earlier 0 --preparations 3 --refused "$work/empty.tsv" > "$out/plan-$name.tsv"
}
# The window at 02:05 Madrid: the cycle pinned at main's head, its snapshot's hosted preparation done.
{ cat "$work/ledger.tsv"; printf '%s\n%s\n' "$cycle" "$deferred"; } > "$work/window.tsv"
plan "$main" "$work/window.tsv" 2026-12-09T01:05Z window-main
plan "$rule" "$work/window.tsv" 2026-12-09T01:05Z window-rule
# The rule's dispatch names no base, so the worker records the snapshot's first parent; the pair moves nothing.
{ cat "$work/window.tsv"; printf '%s\n' "$paired"; } > "$work/pair.tsv"
plan "$rule" "$work/pair.tsv" 2026-12-09T07:30Z pair-rule
printf 'pin %s parent %s\n' "$pin" "$parent"
grep -h '^would-dispatch' "$out"/plan-window-*.tsv

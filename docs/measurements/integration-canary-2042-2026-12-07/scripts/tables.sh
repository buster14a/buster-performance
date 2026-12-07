#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042: the calibration tables of README.md from a `paired canary` report and its summary.tsv, and the
# detectable effects from power.jq.
#   tables.sh REPORT.json SUMMARY.tsv
set -euo pipefail
export LC_ALL=C
report=$1 summary=$2
jq -r '
    def pct: (. * 10000 | round) / 100;
    .calibration as $c
    | "| Trials | Planned | Valid | Acceptable | Regression | Inconclusive | Invalid or missing | Rate | Bound (one-sided, \($c.one_sided_tail * 10000 | round / 100)% tail) |",
      "| --- | --- | --- | --- | --- | --- | --- | --- | --- |",
      ($c.aa | "| A/A (false alerts) | \(.planned) | \(.valid) | \(.acceptable) | \(.regressions) | \(.inconclusive) | \(.invalid + .missing) | \(if .rate == null then "–" else (.rate | pct | tostring) + "%" end) | ≤ \(if .bound == null then "–" else (.bound | pct | tostring) + "%" end) |"),
      ($c.slowdowns[] | .sentinel as $s | .trials | "| 3% slowdown of `\($s)` (detections) | \(.planned) | \(.valid) | \(.acceptable) | \(.regressions) | \(.inconclusive) | \(.invalid + .missing) | \(if .rate == null then "–" else (.rate | pct | tostring) + "%" end) | ≥ \(if .bound == null then "–" else (.bound | pct | tostring) + "%" end) |")
' "$report"
echo
jq -r '"Reader: verdict `\(.verdict)`, candidate `\(.candidate_verdict)`, calibration complete \(.calibration_complete), statistical targets met \(.statistical_targets_met), scope complete \(.scope_complete), costs complete \(.costs_complete); decision `\(.decision)`."' "$report"
echo
printf '| Sentinel | Role | Comparisons | Verdicts | Effect, median [min, max] | Half-width, median (max) | Lowest lower bound | Control reach, max |\n| --- | --- | --- | --- | --- | --- | --- | --- |\n'
awk -F '\t' 'NR > 1 {printf "| `%s` | %s | %s | %s | %+.2f%% [%+.2f, %+.2f] | %.2f%% (%.2f) | %+.2f%% | %.2f%% |\n", $1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $12}' "$summary"
echo
printf '| Sentinel | Unchanged comparisons | Effect detected in 50%% / 90%% / all | Largest effect passing in 90%% / 50%% |\n| --- | --- | --- | --- |\n'
jq -r -f "$(dirname -- "${BASH_SOURCE[0]}")/power.jq" "$report" \
    | awk -F '\t' '{printf "| `%s` | %s | %.2f%% / %.2f%% / %.2f%% | %.2f%% / %.2f%% |\n", $1, $2, $3, $4, $5, $6, $7}'

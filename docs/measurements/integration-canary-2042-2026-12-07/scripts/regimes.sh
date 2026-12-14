#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042, exploratory and after the fact: the reader's per-sentinel verdicts split by whether the trial's processes
# got their transparent huge pages (thp.sh). A trial is in the `fallback` regime when more than a tenth of its huge-page
# faults fell back to small pages, else `huge`. The frozen experiment declared no such split; its verdict is the
# reader's alone.
#   regimes.sh REPORT.json THP.tsv
# columns: regime, sentinel, role, comparisons, verdicts, half-width median and max (log-ratio percent), control reach max
set -euo pipefail
export LC_ALL=C
report=$1 thp=$2
printf 'regime\tsentinel\trole\tcomparisons\tverdicts\thalf_width_median_pct\thalf_width_max_pct\tcontrol_reach_max_pct\n'
jq -r --rawfile thp "$thp" '
    def q($p): sort | .[((length - 1) * $p | floor)];
    def ratio: expm1 * 100;
    def r: . * 100 | round / 100;
    def role($a; $s): if $a.kind == "aa" then "aa" elif $a.kind == "candidate" then "candidate"
                      elif $a.target == $s then "slowdown-target" else "slowdown-other" end;
    ($thp | split("\n") | .[1:] | map(select(length > 0) | split("\t"))
        | map({key: ("lease-2042-" + .[0]),
               value: (if ((.[3] | tonumber) * 10 > ((.[2] | tonumber) + (.[3] | tonumber))) then "fallback" else "huge" end)})
        | from_entries) as $regime
    | [.attempts[] as $a | $a.results[] | select(.evidence_valid) | . as $res
        | ($res.paired.metrics[] | select(.primary)) as $m
        | {regime: ($regime[$a.lease_id] // "unknown"), sentinel: $res.sentinel, role: role($a; $res.sentinel),
           status: $res.status,
           half: (($m.candidate.interval_log[1] - $m.candidate.interval_log[0]) / 2 * 100),
           reach: ([($m.aa.interval_log[1] | ratio), ($m.aa.interval_log[0] | -. | ratio)] | max)}]
    | group_by(.regime, .sentinel, .role)[]
    | [.[0].regime, .[0].sentinel, .[0].role, length,
       (group_by(.status) | map("\(.[0].status)=\(length)") | join(",")),
       (map(.half) | q(0.5) | r), (map(.half) | max | r), (map(.reach) | max | r)]
    | @tsv' "$report"

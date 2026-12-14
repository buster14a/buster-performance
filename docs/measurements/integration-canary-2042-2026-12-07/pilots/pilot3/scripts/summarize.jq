# buster#2042: per-sentinel summary of a `paired canary` report (jq -r -f summarize.jq report.json).
# For each sentinel and role in the trial (A/A, its own slowdown, another sentinel's slowdown, candidate), over the
# results whose evidence the reader accepted: the count, the reader's verdicts, and the wall effect and interval
# half-width of head against main (mean paired log ratio, in percent), with the main-again control's half-width.
def pct: . * 100;
def q($p): sort | .[((length - 1) * $p | floor)];
def role($a; $s): if $a.kind == "aa" then "aa" elif $a.kind == "candidate" then "candidate"
                  elif $a.target == $s then "slowdown-target" else "slowdown-other" end;
[.attempts[] as $a | $a.results[] | select(.evidence_valid) | . as $r
  | ($r.paired.metrics[] | select(.primary)) as $m
  | {sentinel: $r.sentinel, role: role($a; $r.sentinel), status: $r.status,
     effect: ($m.candidate.mean_log_ratio | pct),
     half: (($m.candidate.interval_log[1] - $m.candidate.interval_log[0]) / 2 | pct),
     lower: ($m.candidate.interval_log[0] | pct),
     aa_half: (($m.aa.interval_log[1] - $m.aa.interval_log[0]) / 2 | pct),
     aa_reach: ([($m.aa.interval_log[0] | fabs), ($m.aa.interval_log[1] | fabs)] | max | pct)}]
| group_by(.sentinel, .role)[]
| {sentinel: .[0].sentinel, role: .[0].role, n: length,
   verdicts: (group_by(.status) | map("\(.[0].status)=\(length)") | join(",")),
   effect_median: (map(.effect) | q(0.5)), effect_min: (map(.effect) | min), effect_max: (map(.effect) | max),
   half_median: (map(.half) | q(0.5)), half_max: (map(.half) | max), lower_min: (map(.lower) | min),
   aa_half_median: (map(.aa_half) | q(0.5)), aa_reach_max: (map(.aa_reach) | max)}
| [.sentinel, .role, .n, .verdicts] + ([.effect_median, .effect_min, .effect_max, .half_median, .half_max, .lower_min,
   .aa_half_median, .aa_reach_max] | map(. * 100 | round / 100))
| @tsv

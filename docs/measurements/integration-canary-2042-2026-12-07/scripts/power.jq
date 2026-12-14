# buster#2042: what effect each sentinel would detect, from its unchanged comparisons (jq -r -f power.jq report.json).
# A/A trials and other sentinels' slowdown trials compare `main` with itself. Adding a true proportional effect r to
# such a comparison (estimate e, interval half-width h, both in log ratio) moves its interval to
# [e - h + log(1 + r), e + h + log(1 + r)]. The reader flags a regression when exp(lower) > 1 + budget and passes the
# head when exp(upper) <= 1 + budget, so the comparison would read regression for r > exp(log(1 + budget) + h - e) - 1
# and pass its head for r < exp(log(1 + budget) - e - h) - 1. Over these comparisons this gives, per sentinel, the
# effect detected in half, 90% and all of them and the largest effect that still passes in 90% and half of them, in
# percent: an empirical power curve that assumes an effect shifts the log ratio and nothing else. The main-again
# control, which also decides a pass, is left as measured.
#   columns: sentinel, comparisons, detect_50, detect_90, detect_all, pass_90, pass_50
def q($p): sort | .[((length - 1) * $p | floor)];
def r: . * 100 | round / 100;
[.attempts[] as $a | $a.results[] | select(.evidence_valid)
    | select($a.kind == "aa" or ($a.kind == "slowdown" and $a.target != .sentinel)) | . as $res
    | ($res.paired.metrics[] | select(.primary)) as $m
    | ((1 + $m.budget_pct / 100) | log) as $b
    | ($m.candidate.mean_log_ratio) as $e
    | (($m.candidate.interval_log[1] - $m.candidate.interval_log[0]) / 2) as $h
    | {sentinel: $res.sentinel, detect: (($b + $h - $e) | expm1 * 100), pass: (($b - $e - $h) | expm1 * 100)}]
| group_by(.sentinel)[]
| [.[0].sentinel, length, (map(.detect) | q(0.5) | r), (map(.detect) | q(0.9) | r), (map(.detect) | max | r),
   (map(.pass) | q(0.1) | r), (map(.pass) | q(0.5) | r)]
| @tsv

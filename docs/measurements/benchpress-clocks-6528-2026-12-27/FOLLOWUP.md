# What a revision change tells us about stale work

**A change to the base or head can flag work for review. Only the submitter knows when it became
obsolete.** [The December 27 trace](https://github.com/buster14a/buster-performance/tree/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27)
and the next published results give two concrete tests for
[buster#6528](https://github.com/buster14a/buster/issues/6528). The first comparison was repeated
on a newer base. The second changed head without changing compiler code.

## A base moved while the controller was waiting

[PR #6552](https://github.com/buster14a/buster/pull/6552) merged at 17:19:53 UTC, about 1,779.12 s
into the trace. The optimized comparison `49de802e9c4b0725` for #6506 had already published 29 of
64 receipts. Its [next request](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/live/holds.tsv)
was blocked. The latest estimated attempt was at 1,643.31 s and the earliest grant was at 1,851.28
s. Even moving the external timestamp by a minute in either direction leaves the merge inside the
wait.

| Turns in the first trace | Published cells | Logged inner s | Owner interval s |
| --- | ---: | ---: | ---: |
| 22, 27, 32, 38 before the merge | 29 | 309.88 | 312.25 |
| 43, 49, 54, 60, 67 after the merge | 35 | 421.94 | 424.80 |
| Entire comparison | 64 | 731.82 | 737.05 |

To reproduce, select that manifest in [accounts.tsv](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/live/accounts.tsv)
and sum `raw`, `inner_s` and `owner_s` by turn as shown. The inner times come from
hundredth-second logs. The last five sum to 421.94 s with up to 0.025 s of rounding uncertainty.
The 424.80 s include 2.84 s of settling. [Both readers](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/live/evidence.tsv)
accepted all 64 original receipts. The final one arrived at 3,194.79 s, before
[#6558](https://github.com/buster14a/buster/pull/6558) merged at 17:43:54 UTC to form the later
base.

[The submitter](https://github.com/buster14a/buster/issues/6506#issuecomment-8128951436) preserved
the original comparison and [ran the rebased tree](https://github.com/buster14a/buster-performance/tree/88398ce1da78783071ee57e80c09eace2032cbdb/docs/measurements/wavefront-6506-phase2-rebased-2026-12-27).
The new opt manifest `451dab847e897c6f` logged 950.42 s of admission and
[729.64 s in nine turns](https://github.com/buster14a/buster-performance/blob/88398ce1da78783071ee57e80c09eace2032cbdb/docs/measurements/wavefront-6506-phase2-rebased-2026-12-27/opt/run.log).
**421.94 s is exposure to a base change.** A hypothetical decision at the merge could, at most,
avoid those five later turns of original inner work. I found no marker from the submitter. Neither the
29 earlier cells nor the repeat belongs in that upper bound. The two manifests have separate
receipts.

## A head moved while the controller waited for admission

In [#6559](https://github.com/buster14a/buster/pull/6559#issuecomment-8126719394) the submitter
explicitly retained the pending comparison against `a458bc71e`. Tests, documentation and module
inventory changed. The compiler source was unchanged at `5a032a78c`.
[The class request](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/live/requests.tsv)
for `f56e4ac69a7a540e` entered around 17:28 UTC. The public head had changed by 17:53.
The controller gained admission around 18:31:51 after 3,831.08 s. The
[published result](https://github.com/buster14a/buster-performance/tree/5738bd92157259a88798134e6eb2c16415177e49/docs/measurements/wavefront-self-tail-recursion-6538-2026-12-27)
shows all 64 cells within the gate. Summing the nine `sweep: held` lines gives **725.63 s** that a
head-only rule would have mislabeled. The receipts remain specific to the measured manifest.

## Two submissions, one piece of evidence

The front-end comparison `356cd801ce866beb` had two
[admission segments](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/live/admission.tsv).
[Turn 122](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/live/accounts.tsv)
took 0.793 s of owner time, including 0.788 s of settling, and published nothing. The
[later log](https://github.com/buster14a/buster-performance/blob/88398ce1da78783071ee57e80c09eace2032cbdb/docs/measurements/wavefront-6506-phase2-rebased-2026-12-27/cc/run.log)
reports 504.71 s in admission, 261.85 s in three turns and 67 cells including three full retests.
It gives one completed comparison. A second controller, a wait or a retest earns no additional
credit. Later completions do not change the first 6,120 s denominator or numerator.

## Later receipt replay

The [offline reproduction](analysis/reproduce.sh) reads three [pinned comparisons](archive/after-sources.tsv) published after 18:32:14 UTC. [Both readers](archive/after-readers.tsv) agree on the printed result, status and accepted samples. The unchanged budget reproduces [all 21 logged turns](archive/after-model.tsv) with no boundary differences and none over 120 s. The maximum logged inner interval was 98.62 s. The empty machine call in the earlier trace is absent from the later log.

| Manifest | Driver | Cells | Full retests | Logged turns | Inner s | Slowest ratio |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `356cd801ce866beb` | cc | 67 | 3 | 3 | 261.85 | 1.0084 |
| `451dab847e897c6f` | opt | 64 | 0 | 9 | 729.64 | 1.0079 |
| `f56e4ac69a7a540e` | opt | 64 | 0 | 9 | 725.63 | 1.0058 |

These are 195 additional cell decisions. The first-pass ratios over the limit in the cc run required complete 25-round, eight-copy retests. All three final reports are within 1%. A log line saying that a controller waited supplies no wait duration. None of these later results affects the [live rates](live/rates.tsv) or the separate 18-comparison archive estimate.

## Decision

Ask participating submitters to **record the time they consider a comparison obsolete** with the
optional [clocks](https://github.com/buster14a/buster/pull/6561). Keep an in-progress indivisible
cell separate. The examples above support measuring that signal before estimating a retirement
benefit. There are zero confirmed stale seconds in these events. The true amount remains unknown.

The best directly measured candidate for a separate experiment remains the **per-cell input
SHA-256 implementation**. Keep the checks and the portable path. In the
[64 fresh pairs](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/probe/cost.tsv)
the sum of `A_total_ns − B_total_ns` was 4.546690 s. Omitting each eight-corpus position in turn
and multiplying each remaining sum by 8/7 gives **4.5404–4.5552 s** per full pass. This checks
sensitivity to a single block within one run. It gives no confidence interval across machines or
days. The [archived projection](https://github.com/buster14a/buster-performance/blob/fa2906ef4604878079754f9d38af227b2d73d876/docs/measurements/benchpress-clocks-6528-2026-12-27/archive/README.md)
is 0.82% of inner time. A new complete comparison under the usual wrapper is needed to show a gain
in evidence per machine-hour. None of these calculations modifies lock, scheduling, retirement or
qualification behavior.

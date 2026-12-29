# Stopping a 9700X compiler sweep at the 1% limit

[Issue #5640](https://github.com/buster14a/buster/issues/5640) · 29 December 2026 · offline advisory study · C compiler, one attempt against a frozen base

**Recommendation.** Keep today's procedure in place. For a future change that needs the same verdict, stop a cell as soon as every completion of its 25 rounds gives the same answer. On 113 archived C sweeps this would have saved **1,973 seconds of timed launches (16.1%)** with zero changed retest requests or final decisions. It preserves today's statistical errors too.

For a decision about a *true* slowdown, the cheapest qualifying design I found uses **one to seven scored rounds per balanced block**, chosen by workload, and sequential sign tests. In the held-out model a full clean sweep cost **173 s vs 254 s** today. One SQLite placement slowed by 1.01% passed **4.48% vs 72.51%** of the time. The price was **95.43% inconclusive** for that case. These rates require fresh, conditionally fair observations. Repeating one in five blocks raised false passes to **9.45%**. Requiring positive evidence for the copy controls cost **252 s** even on a clean sweep and left **40.54%** open. **The archive cannot certify a cheaper replacement with those controls.** Keep the statistical design for calibration only.

[Derivation, assumptions and reproduction](METHOD.md) · [Sign test schedule](tables/rule.tsv) · [Receipt replay](tables/replay.tsv) · [Error and machine-time scenarios](tables/current.tsv)

## What the limit means

A cell is one workload at one pad. Today the [sweep reader and retest policy](https://github.com/buster14a/buster/blob/a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556/src/buster/tools/dev/bench_sweep.c) use the ratio of sums of per-file `state=self` wall medians, head over base. Every requested workload runs at all eight pads. The default covers SQLite and shell (16 cells). The full family covers eight workloads (64 cells). A first ratio **above** 1.01 requires a fresh retest of that cell with twice as many copies. Its ratio replaces the first. Any final ratio above 1.01 fails the sweep. Equality is allowed.

I kept the same threshold **at every placement**. For error rates, a false pass accepts the family when even one true multiplier exceeds 1.01. A false alarm flags any in-budget cell, including one at exactly 1.01. Detection requires flagging an affected, over-limit cell. An open result cannot pass. I chose 5% per direction per attempt, a 90% clean family pass floor and 80% detection for an isolated +1.5% slowdown in each workload under the pooled model. These are [study choices](PLAN.md), independent of the 1% limit.

## Earliest whole round with a guaranteed decision

At the end of **each** round `n = 13…25`, sort the self times of each file, indexing from 1. Its final median must lie between `x[n−12]` and `x[13]`. Sum the lower endpoints for head and divide by the sum of upper endpoints for base to get `L`. Swap endpoints to get `U`.

* `U ≤ 1.01` clears the cell.
* `L > 1.01` requests the usual retest, or flags the cell if already retesting.
* Otherwise take another whole round. At 25 the bounds coincide.

Both endpoints can be attained by filling each file's remaining samples with sufficiently low or high times. Before round 13 the remaining samples can determine the median outright. Thus an earlier decision in this class could change an answer. Today's first-pass shortcut already implies `U < 1.0075`, so missing suffixes on valid short receipts cannot change this comparison. The proof holds for fixed potential samples, completion of all cells and a decision-only report. Rescheduling subsequent work on a live machine could change samples.

| Archived C families | Sweeps | Retests | Today's launches, s | Earliest, s |
|---|---:|---:|---:|---:|
| Default, 16 cells | 64 | 5 | 1,938.81 | 1,633.23 |
| Other subsets, 24–40 cells | 17 | 10 | 1,935.95 | 1,632.19 |
| Full, 64 cells | 32 | 24 | 8,386.35 | 7,022.68 |
| **All** | **113** | **39** | **12,261.11** | **10,288.10** |

[Per-sweep totals](tables/sweeps.tsv) include first launches, warmups and both predecessor states. Launch count fell from 1,181,776 to 983,376. Of 3,696 first cells, 39 triggered retests, 27 cleared on retest and 12 remained over in four sweeps. Older data include longer runs. Their combined as-recorded time of 14,446.85 s across the 113 sweeps would overstate savings against today. Retaining the 1.0075 margin at odd first looks while dropping the precision check cost 11,259.45 s. Checking the 1.01 bounds only on odd rounds in both stages cost 10,539.39 s.

The saving held up in the 71 sweeps that already contained shortened first receipts (6,062.08 to 5,099.28 s) and the 42 that recorded all 25 rounds (6,199.04 to 5,188.82 s).

The shortened receipt would need a versioned reader, stored bounds, actual round counts and an audit of every raw consumer. A shorter point estimate, spread or copy diagnostic can differ. Keep today's sampling whenever that precision is required. No production reader, gate, baseline or hardware setting changed here.

## What the statistical rule buys

A balanced block uses four fresh files in randomized ABBA or BAAB order. Score the sign of the block ratio against 1.01 once. A tie supports neither direction. Revisit an active cell in a separate hold. Use the [minimum number of blocks by dissent count](tables/rule.tsv) for that workload, freezing the first decision. For example, SQLite clears on six straight below-limit signs, or nine blocks with one dissent. Twelve straight above-limit signs flag it. Stop open at the cap or once neither decision is reachable. Pass requires every cell to clear. An alarm needs one flagged cell. Missing evidence, failed controls or unresolved order effects bar qualification.

The rule spends at most 5% on a cell pass and 5% / 64 on a cell alarm across **all** looks. A false family pass requires passing a particular bad cell. Any false alarm is bounded by the sum across in-budget cells. This argument allows dependence across workloads. It depends on each wrong-direction sign having conditional probability at most one half given prior blocks. The data cannot establish that condition.

The first [uniform search](tables/grid.tsv) failed validation. Its cheapest fit used three rounds but minimum detection fell from 82% to 52% on two held-out sweeps and 17% projecting from one full identical-binary sweep. I froze a [second search](FOLLOWUP.md) before opening five more archived sweeps, treating all earlier pools as development data. The schedule below minimizes expected launch and setup time for a clean sweep in that [restricted search](tables/second-grid.tsv). The held-out check uses the five new panels, drawing noise across pads within a workload. No further tuning.

| Workload | Rounds per block | Block cap | Pass at +1.01% | Detect at +1.50% |
|---|---:|---:|---:|---:|
| SQLite | 1 | 40 | 4.15% | 94.79% |
| shell | 1 | 32 | 4.63% | 86.14% |
| Lua33 | 1 | 26 | 3.66% | 93.10% |
| musl1336 | 3 | 40 | 3.38% | 99.59% |
| ctest220 | 5 | 40 | 3.96% | 99.90% |
| raddbg | 1 | 26 | 4.62% | 99.01% |
| radbin | 7 | 40 | 4.999% | 99.79% |
| lnk | 5 | 40 | 3.78% | 96.07% |

These are [enumerated cell probabilities](tables/rates.tsv). The next comparison draws **whole sweeps** together within each wave, including shared noise, and prices holds. Each row uses 8,192 simulated 64-cell families per procedure, with a persistent multiplicative change in the named cells. The earliest whole-round rule has today's verdicts throughout.

| True change | Today pass / alarm | Sequential pass / alarm / open | Today / earliest / sequential, mean machine s |
|---|---:|---:|---:|
| None | 100 / 0% | 100 / 0 / 0% | 254 / 216 / 173 |
| One SQLite pad +0.50% | 100 / 0% | 99.68 / 0 / 0.32% | 255 / 216 / 174 |
| One +0.90% | 92.33 / 7.67% | 21.88 / 0 / 78.13% | 257 / 219 / 184 |
| One +1.00% | 75.55 / 24.45% | 5.09 / 0.06 / 94.85% | 259 / 220 / 183 |
| One +1.01% | 72.51 / 27.49% | 4.48 / 0.09 / 95.43% | 259 / 220 / 183 |
| One +1.50% | 5.82 / 94.18% | 0 / 94.58 / 5.42% | 263 / 221 / 183 |
| One +2.00% | 0 / 100% | 0 / 99.96 / 0.04% | 263 / 220 / 178 |
| All SQLite pads +1.01% | 5.77 / 94.23% | 0 / 0.72 / 99.28% | 295 / 250 / 208 |
| All 64 +0.90% | 6.48 / 93.52% | 0 / 0.12 / 99.88% | 536 / 469 / 588 |
| All 64 +1.00% | 1.39 / 98.61% | 0 / 4.79 / 95.21% | 721 / 652 / 551 |

Zeros are observed counts in the simulation. For one SQLite pad at +1.01%, the family passed in 5,940 trials today. The sign test gave 367 passes, 7 alarms and 7,818 open results. Exactly at the permitted boundary an independent symmetric screen and retest would both exceed the limit in 25% of trials. That explains today's abrupt tradeoff around 1%. The sign test controls errors mainly by withholding decisions.

### Time and control costs

| Clean 64-cell model | Launch s | Setup s | Holds | Mean s | p95 s | Pass |
|---|---:|---:|---:|---:|---:|---:|
| Today | 249.47 | 2.31 | 3.00 | 254.02 | 263.47 | 100% |
| Earliest whole round | 211.39 | 2.31 | 3.00 | 215.95 | 222.84 | 100% |
| Workload sign tests | 151.70 | 12.82 | 10.97 | 172.75 | 181.54 | 100% |
| Also qualify both copy controls | 206.99 | 19.53 | 33.34 | 251.51 | 274.99 | 59.46% |

Estimates include 0.75 s per hold, exclude builds, transfers and queue delay, and price one attempt. On the clean **16-cell** default the corresponding means are **29.39 / 25.46 / 23.61 / 35.08 s**. With one SQLite pad at +1.01%, the statistical rule takes 34.34 s against 34.41 s today. The copy-control variant detects just 57.45% of isolated +1.5% SQLite changes in the full family. That misses both the clean pass and detection targets.

These times credit the current fast input check. A [comparison with 17 recent logs](tables/observed.tsv) supports the adjustment. Using the older check and simpler packing instead gives [259 / 220 / 199 / 286 s](tables/holds.tsv) for a clean full sweep. With current costs, just 0.083 s more per hold would erase the 2.51 s saving with controls. Extra holds could also increase elapsed queue time.

### Limits on a decision

* Only **three** genuine C sweeps have byte-identical arms at every pad. They yielded zero final false alarms across 96 cells. Two raw copy contrasts left the reciprocal 1% band. Scaling the observed head times by 1.0101 leaves 88 of 96 first decisions unresolved without missing tails. Real PR verdicts cannot label truth.
* Across resamples of the five reserved panels, the middle 95% of the single-cell SQLite +1.01% pass estimates span **71.10–73.22% today** and **3.44–4.99% sequentially**. Those [ranges](tables/panels.tsv) measure sensitivity to this pool only. Holding noise specific to each pad puts **9 of 64** detection estimates below 80%, with a low of **19.27%**. A persistent 0.1% bias favoring head raises false passes to **15–28%**. See [stress tests](tables/stress.tsv).
* Of 114 sweeps including the separate optimizer control, only two show matched movement for all seven audited symbols in adjacent build logs. The rest can inform archive arithmetic or within-build noise. They cannot qualify placement. [Layout audit](tables/layout.tsv) and [matched subset](tables/matched.tsv).
* Before using the sign rule for a decision, establish fresh randomized holds, verified placement, both orders, passing controls, sibling and output evidence, independent known slowdowns and capacity under a separate approved protocol. Keep hosted correctness and generated-code quality independent. The [method note](METHOD.md) covers the earlier review, fixtures and missing evidence. The broader issue stays open.

# CI phase and capacity accounting

Snapshot epoch: 1797686821. Observed 11 workflow runs, 11 attempts and 599 jobs. All outcomes and available attempts are retained.

No before/after split was supplied; the `all` cohort is a baseline, not an improvement claim.
## Feedback, completion and consumption

One sample per workflow run, with every collected attempt charged to it. Quantiles use available observations across **all outcomes**, not just successful runs; `known / runs` exposes missing feedback and censored tails. p50 is the median and p95 is nearest rank.

First useful feedback is the first observed completed correctness/measurement step, or an actionable step/job failure. Checkout and successful setup alone do not count. Completion is the last allocated job's completion in a fully observed terminal latest attempt: a **job-completion proxy**, never the mutable run `updated_at`.

| Workflow | Event | Cohort | Metric | Known / runs | p50 (s) | p95 (s) |
| --- | --- | --- | --- | ---: | ---: | ---: |
| 9700x.yml | queue | all | first useful feedback | 4 / 4 | 14.5 | 19 |
| 9700x.yml | queue | all | completion proxy | 4 / 4 | 274.5 | 292 |
| 9700x.yml | queue | all | longest job queue wait | 4 / 4 | 8.0 | 9 |
| 9700x.yml | pr | all | first useful feedback | 7 / 7 | 17.0 | 19 |
| 9700x.yml | pr | all | completion proxy | 7 / 7 | 247.0 | 265 |
| 9700x.yml | pr | all | longest job queue wait | 7 / 7 | 7.0 | 11 |

| Workflow | Event | Cohort | Runs | Attempts seen / expected | Complete resource records | Available runner-min | Hosted runner-min | Retry runner-min | Distinct head SHAs | Runner-min / sampled SHA |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9700x.yml | queue | all | 4 | 4 / 4 | 4 / 4 | 118.333 | 118.333 | 0.000 | 4 | 29.583 |
| 9700x.yml | pr | all | 7 | 7 / 7 | 7 / 7 | 68.200 | 68.200 | 0.000 | 7 | 9.743 |

Available resource totals include elapsed and step-only lower bounds; missing jobs/attempts are **not zero cost**. Retry work is the observed work of attempts greater than one, already included in the total. Per-SHA ratios describe the sampled head SHAs, not unobserved revisions or marginal change cost. Before/after cohorts must have comparable workflow/event/CPU coverage; bounded latest-run samples do not establish an arrival rate or a causal speedup.

| Workflow | Event | Cohort | Latest outcome | Runs |
| --- | --- | --- | --- | ---: |
| 9700x.yml | queue | all | success | 4 |
| 9700x.yml | pr | all | success | 7 |

## Reconciled job phases

Each allocated job is partitioned once. Step spans are clipped to its observed execution interval; conflicting spans go to `overlap`. Missing steps and gaps go to `unclassified`. Skipped steps and unallocated/skipped jobs consume no reported execution. Setup/build is the sum of actual setup/build spans and does not depend on a native-test endpoint. `Compare`, `Time` and `Gauge` count with `Benchmark`, `Measure`, `Attribute`, `Profile` and the two Zen 5 sample reproduction steps.

Classification uses whole step names. A combined build-and-qualify step stays in one bucket; these are administrative phase groups, not instrumentation of commands inside a step. Unknown/new names remain unclassified.

| Runner class | Cohort | Observation | Jobs | Execution (s) | setup/build | correctness | measurement | uploads/reporting | other overhead | lock wait | unclassified | overlap | Residual (s) |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hosted | all | complete interval | 309 | 11192 | 4809 | 3072 | 0 | 841 | 786 | 0 | 1684 | 0 | 0 |

Unknown execution: 0 allocated/possibly allocated jobs. Unallocated/skipped jobs: 290. Missing step intervals: 0; unavailable step lists: 0; currently running step intervals: 0. These counts remain visible even when an available total reconciles.

Lock-log observations: wait 0 s in 0 jobs; hold 0 s in 0 jobs. A missing log/acquisition/release is unknown. Hold is an overlapping occupation metric, **not added** to execution phases. Whole-second logs and API timestamps can differ at the boundaries; the additive wait is clipped to the job.

## Observed runner classes and CPUs

CPU model comes from a job's log when available. Runner labels, CPU models and observed peak are not the account's configured concurrency limit. Unknown CPU/model/class stays explicit.

| Class | Labels | CPU model | Cohort | Jobs | Complete intervals | Available runner-min |
| --- | --- | --- | --- | ---: | ---: | ---: |
| hosted | ubuntu-26.04 | unknown | all | 309 | 309 | 186.533 |

## Merge queue, discarded work and finite capacity

Queue fate and test outcome are independent. A successful candidate may still be live. `invalidated` requires a deleted/moved candidate branch **and** an observed commit not on main; an unreadable API gives `unknown`. Invalidated work is discarded validation (rebuild/drop), not proof that a failure caused a rebuild.

| Fate | Queue runs | Available hosted runner-min | Available total runner-min |
| --- | ---: | ---: | ---: |
| merged | 4 | 118.333 | 118.333 |

All sampled queue work / observed merged candidates: 29.583 hosted runner-min per merge (4 observed merges). This window ratio includes discarded work and retries; incomplete or unmatched cohorts make it a lower-bound accounting ratio, not an isolated candidate cost.

Potential supersession: 0 cancelled older PR runs have newer same-PR/workflow observations, consuming 0.000 available runner-min. Cancellation cause is not in the Actions snapshot, so **confirmed superseded waste is unknown**. Failure-attributed rebuild work is also unknown without queue lifecycle evidence; discarded candidate work and observed retry work are reported separately above.

Observed peak simultaneous hosted jobs: **35**, a lower bound on capacity exercised by this bounded repository sample, not the organization/account limit.

Actual configured account hosted concurrency: **unknown**. Published plan defaults and observed runner peaks are not an administrator's record. Supply the verified limit and its dated source before recommending numeric admission changes.

For `C_available` eligible runner slots, `W` hosted runner-minutes per candidate, `T` candidate critical-path/completion minutes, and `K` in-flight candidates, a necessary ceiling is `min(60*C_available/W, 60*K/T)` candidates/hour. Stability requires arrival rate below that ceiling **with headroom**. `C_available` must subtract simultaneous PR, nightly, preparation, reporting and other-repository demand; this latest-run sample is not an exhaustive account utilization window. Per-workflow `max-parallel` does not reserve account slots.

The 4 fully observed terminal candidates with known runner classes average W = 29.583 hosted runner-min and T = 4.604 min (all outcomes). The corresponding **sample-based upper-bound model**, not a safe admission setting, is `min(2.0282 * C_available, 13.0317 * K)` candidates/hour. Successful and failed candidates can have very different work; rerun this comparison by matched cohort before tuning.

Rebuild sensitivity: if a failed entry invalidates `d` later entries, budget the failed entry's consumed work **plus** the measured work discarded by those `d` entries and the replacement validations. `0 <= d <= K-1` bounds concurrent downstream exposure; do not multiply observed successful work by an invented failure rate. Keep integration concurrency bounded, choose shard fan-out jointly with account headroom and feedback latency, and admit optional preparation only within the residual budget using existing controls. This report changes no validation, cancellation, coalescing or coverage policy.

## Run receipts and critical-path indicators

The last completing job and the longest observed job help locate bottlenecks; neither proves the dependency DAG's critical path. `Any runner` is the union of observed allocated job intervals across attempts, so it does not double-count concurrent jobs. Where every interval is known, wall time = any-runner occupation + outside-execution time; the latter includes admission, dependency waits and retry gaps and is not all runner queueing.

| Run | Cohort | Outcome / fate | Complete resources | Available runner-min | Feedback (s) | Completion proxy (s) | Any runner (s) | Outside execution (s) | Last completing job | Longest observed job |
| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| [50490344310](https://github.com/buster14a/buster/actions/runs/50490344310) | all | success / merged | yes | 30.617 | 19 | 268 | 245 | 23 | [155792704648](https://github.com/buster14a/buster/actions/runs/50490344310/job/155792704648) Coverage record | [155791528952](https://github.com/buster14a/buster/actions/runs/50490344310/job/155791528952) CI glue fixtures (185 s) |
| [50489875263](https://github.com/buster14a/buster/actions/runs/50489875263) | all | success / na | yes | 10.583 | 14 | 265 | 238 | 27 | [155791077346](https://github.com/buster14a/buster/actions/runs/50489875263/job/155791077346) Coverage record | [155790336745](https://github.com/buster14a/buster/actions/runs/50489875263/job/155790336745) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 2, candidate 4 (Clang 23, none, O3) (122 s) |
| [50488868774](https://github.com/buster14a/buster/actions/runs/50488868774) | all | success / merged | yes | 31.033 | 17 | 292 | 272 | 20 | [155788167279](https://github.com/buster14a/buster/actions/runs/50488868774/job/155788167279) Coverage record | [155786994077](https://github.com/buster14a/buster/actions/runs/50488868774/job/155786994077) CI glue fixtures (174 s) |
| [50489025815](https://github.com/buster14a/buster/actions/runs/50489025815) | all | success / na | yes | 8.600 | 17 | 257 | 230 | 27 | [155788489108](https://github.com/buster14a/buster/actions/runs/50489025815/job/155788489108) Coverage record | [155787665584](https://github.com/buster14a/buster/actions/runs/50489025815/job/155787665584) Wavefront gates / Vector draw 1, candidate 2 (wavefront) (135 s) |
| [50481808188](https://github.com/buster14a/buster/actions/runs/50481808188) | all | success / merged | yes | 27.583 | 12 | 264 | 245 | 19 | [155766471346](https://github.com/buster14a/buster/actions/runs/50481808188/job/155766471346) Coverage record | [155765606246](https://github.com/buster14a/buster/actions/runs/50481808188/job/155765606246) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 2 (fuzz) (139 s) |
| [50488465899](https://github.com/buster14a/buster/actions/runs/50488465899) | all | success / na | yes | 11.683 | 15 | 251 | 232 | 19 | [155786788583](https://github.com/buster14a/buster/actions/runs/50488465899/job/155786788583) Coverage record | [155785761002](https://github.com/buster14a/buster/actions/runs/50488465899/job/155785761002) CI glue fixtures (186 s) |
| [50481210069](https://github.com/buster14a/buster/actions/runs/50481210069) | all | success / merged | yes | 29.100 | 11 | 281 | 254 | 27 | [155764691313](https://github.com/buster14a/buster/actions/runs/50481210069/job/155764691313) Coverage record | [155763689671](https://github.com/buster14a/buster/actions/runs/50481210069/job/155763689671) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 1 (Clang 23, none address thread memory, O3) (174 s) |
| [50486318988](https://github.com/buster14a/buster/actions/runs/50486318988) | all | success / na | yes | 11.517 | 18 | 247 | 227 | 20 | [155780115603](https://github.com/buster14a/buster/actions/runs/50486318988/job/155780115603) Coverage record | [155779129584](https://github.com/buster14a/buster/actions/runs/50486318988/job/155779129584) CI glue fixtures (148 s) |
| [50481473017](https://github.com/buster14a/buster/actions/runs/50481473017) | all | success / na | yes | 8.417 | 17 | 227 | 204 | 23 | [155765224188](https://github.com/buster14a/buster/actions/runs/50481473017/job/155765224188) Coverage record | [155764520429](https://github.com/buster14a/buster/actions/runs/50481473017/job/155764520429) Wavefront gates / Vector draw 1, candidate 1 (wavefront) (121 s) |
| [50481043113](https://github.com/buster14a/buster/actions/runs/50481043113) | all | success / na | yes | 8.617 | 11 | 226 | 204 | 22 | [155763957500](https://github.com/buster14a/buster/actions/runs/50481043113/job/155763957500) Coverage record | [155763259934](https://github.com/buster14a/buster/actions/runs/50481043113/job/155763259934) Wavefront gates / Vector draw 1, candidate 1 (wavefront) (110 s) |
| [50480844259](https://github.com/buster14a/buster/actions/runs/50480844259) | all | success / na | yes | 8.783 | 19 | 235 | 214 | 21 | [155763364432](https://github.com/buster14a/buster/actions/runs/50480844259/job/155763364432) Coverage record | [155762634596](https://github.com/buster14a/buster/actions/runs/50480844259/job/155762634596) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (120 s) |

## Collection limits and existing backlog reporting

The collector's raw API responses and normalized facts preserve the sampled run links, attempts, cohorts and incomplete reads. A missing/expired/unreadable page or log is unknown, never a successful zero. The report reader refuses malformed, duplicate or over-capacity facts instead of silently truncating.

- 9700x.yml/pull\_request/all: Sample: latest 7 of 7 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/all: Sample: latest 4 of 4 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/all: Sample: latest 0 of 0 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/all: Sample: latest 0 of 0 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- 9700x.yml/push/all: Sample: latest 0 of 0 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- build.yml/all/all: Sample: latest 0 of 0 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/all: Sample: latest 0 of 0 runs returned, limit 100, created filter 2026-12-19T11:12:58Z to 2026-12-19T13:30:00Z; jobs and attempts have their own completeness flags.
- nightly: Existing #1439 report, as of cycle 2026-12-20: https://github.com/buster14a/buster-performance/blob/nightly-ledger/nightly/reports/2026-12-20.md
- collection: At most 100 runs per workflow/event/time window; all reported conclusions retained. API attempts 24/10000, unavailable responses 0; log reads 0/0. Unread CPU/lock values remain unknown.

Main backlog age and coverage remain owned by [#1439](https://github.com/buster14a/buster/issues/1439) and the [existing nightly ledger reports](https://github.com/buster14a/buster-performance/tree/nightly-ledger/nightly/reports). This is not another nightly ledger. Main pushes currently run no checks; historical main-push observations remain a separate cohort.

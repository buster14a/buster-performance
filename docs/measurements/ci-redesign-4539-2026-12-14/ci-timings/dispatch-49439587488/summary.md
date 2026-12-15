# CI phase and capacity accounting

Snapshot epoch: 1797298581. Observed 856 workflow runs, 857 attempts and 6450 jobs. All outcomes and available attempts are retained.

Before/after split epoch: 1796755800 (run creation, not job completion). Cohorts are reported separately.
## Feedback, completion and consumption

One sample per workflow run, with every collected attempt charged to it. Quantiles use available observations across **all outcomes**, not just successful runs; `known / runs` exposes missing feedback and censored tails. p50 is the median and p95 is nearest rank.

First useful feedback is the first observed completed correctness/measurement step, or an actionable step/job failure. Checkout and successful setup alone do not count. Completion is the last allocated job's completion in a fully observed terminal latest attempt: a **job-completion proxy**, never the mutable run `updated_at`.

| Workflow | Event | Cohort | Metric | Known / runs | p50 (s) | p95 (s) |
| --- | --- | --- | --- | ---: | ---: | ---: |
| 9700x.yml | full | before | first useful feedback | 12 / 13 | 42.5 | 2731 |
| 9700x.yml | full | before | completion proxy | 13 / 13 | 3321.0 | 8659 |
| 9700x.yml | full | before | longest job queue wait | 13 / 13 | 430.0 | 2728 |
| 9700x.yml | main | before | first useful feedback | 39 / 39 | 20.0 | 43 |
| 9700x.yml | main | before | completion proxy | 39 / 39 | 821.0 | 944 |
| 9700x.yml | main | before | longest job queue wait | 39 / 39 | 3.0 | 3 |
| 9700x.yml | other | before | first useful feedback | 0 / 1 | unknown | unknown |
| 9700x.yml | other | before | completion proxy | 0 / 1 | unknown | unknown |
| 9700x.yml | other | before | longest job queue wait | 0 / 1 | unknown | unknown |
| 9700x.yml | targeted | before | first useful feedback | 38 / 38 | 23.0 | 30 |
| 9700x.yml | targeted | before | completion proxy | 38 / 38 | 447.0 | 555 |
| 9700x.yml | targeted | before | longest job queue wait | 38 / 38 | 2.0 | 3 |
| 9700x.yml | queue | before | first useful feedback | 27 / 40 | 48.0 | 58 |
| 9700x.yml | queue | before | completion proxy | 25 / 40 | 1140.0 | 1892 |
| 9700x.yml | queue | before | longest job queue wait | 27 / 40 | 4.0 | 8 |
| 9700x.yml | pr | before | first useful feedback | 14 / 40 | 65.5 | 85 |
| 9700x.yml | pr | before | completion proxy | 14 / 40 | 699.0 | 756 |
| 9700x.yml | pr | before | longest job queue wait | 14 / 40 | 3.0 | 3 |
| 9700x.yml | targeted | after | first useful feedback | 0 / 20 | unknown | unknown |
| 9700x.yml | targeted | after | completion proxy | 0 / 20 | unknown | unknown |
| 9700x.yml | targeted | after | longest job queue wait | 0 / 20 | unknown | unknown |
| 9700x.yml | full | after | first useful feedback | 0 / 20 | unknown | unknown |
| 9700x.yml | full | after | completion proxy | 0 / 20 | unknown | unknown |
| 9700x.yml | full | after | longest job queue wait | 0 / 20 | unknown | unknown |
| 9700x.yml | queue | after | first useful feedback | 0 / 40 | unknown | unknown |
| 9700x.yml | queue | after | completion proxy | 0 / 40 | unknown | unknown |
| 9700x.yml | queue | after | longest job queue wait | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | after | first useful feedback | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | after | completion proxy | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | after | longest job queue wait | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | after | first useful feedback | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | after | completion proxy | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | after | longest job queue wait | 0 / 40 | unknown | unknown |
| build.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| build.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| build.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| build.yml | pr | after | first useful feedback | 0 / 40 | unknown | unknown |
| build.yml | pr | after | completion proxy | 0 / 40 | unknown | unknown |
| build.yml | pr | after | longest job queue wait | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | after | first useful feedback | 0 / 16 | unknown | unknown |
| ci-timings.yml | reporting | after | completion proxy | 0 / 16 | unknown | unknown |
| ci-timings.yml | reporting | after | longest job queue wait | 0 / 16 | unknown | unknown |
| hosted-inputs-drill.yml | pr | before | first useful feedback | 0 / 36 | unknown | unknown |
| hosted-inputs-drill.yml | pr | before | completion proxy | 0 / 36 | unknown | unknown |
| hosted-inputs-drill.yml | pr | before | longest job queue wait | 0 / 36 | unknown | unknown |
| hosted-inputs-drill.yml | full | before | first useful feedback | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | full | before | completion proxy | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | full | before | longest job queue wait | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | pr | after | first useful feedback | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | pr | after | completion proxy | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | pr | after | longest job queue wait | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | full | after | first useful feedback | 0 / 1 | unknown | unknown |
| hosted-inputs-drill.yml | full | after | completion proxy | 0 / 1 | unknown | unknown |
| hosted-inputs-drill.yml | full | after | longest job queue wait | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | before | first useful feedback | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | before | completion proxy | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | before | longest job queue wait | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | after | first useful feedback | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | after | completion proxy | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | after | longest job queue wait | 0 / 1 | unknown | unknown |
| nightly-backfill.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | after | first useful feedback | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | after | completion proxy | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | after | longest job queue wait | 0 / 40 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | before | first useful feedback | 0 / 2 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | before | completion proxy | 0 / 2 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | before | longest job queue wait | 0 / 2 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | after | first useful feedback | 0 / 2 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | after | completion proxy | 0 / 2 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | after | longest job queue wait | 0 / 2 | unknown | unknown |
| rerun.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | first useful feedback | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | completion proxy | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | longest job queue wait | 0 / 40 | unknown | unknown |
| selfhost.yml | pr | before | first useful feedback | 0 / 39 | unknown | unknown |
| selfhost.yml | pr | before | completion proxy | 0 / 39 | unknown | unknown |
| selfhost.yml | pr | before | longest job queue wait | 0 / 39 | unknown | unknown |
| selfhost.yml | full | before | first useful feedback | 0 / 1 | unknown | unknown |
| selfhost.yml | full | before | completion proxy | 0 / 1 | unknown | unknown |
| selfhost.yml | full | before | longest job queue wait | 0 / 1 | unknown | unknown |
| selfhost.yml | full | after | first useful feedback | 0 / 3 | unknown | unknown |
| selfhost.yml | full | after | completion proxy | 0 / 3 | unknown | unknown |
| selfhost.yml | full | after | longest job queue wait | 0 / 3 | unknown | unknown |
| selfhost.yml | pr | after | first useful feedback | 0 / 37 | unknown | unknown |
| selfhost.yml | pr | after | completion proxy | 0 / 37 | unknown | unknown |
| selfhost.yml | pr | after | longest job queue wait | 0 / 37 | unknown | unknown |
| vector-claim-race.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | after | first useful feedback | 0 / 18 | unknown | unknown |
| vector-claim-race.yml | pr | after | completion proxy | 0 / 18 | unknown | unknown |
| vector-claim-race.yml | pr | after | longest job queue wait | 0 / 18 | unknown | unknown |

| Workflow | Event | Cohort | Runs | Attempts seen / expected | Complete resource records | Available runner-min | Hosted runner-min | Retry runner-min | Distinct head SHAs | Runner-min / sampled SHA |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9700x.yml | full | before | 13 | 13 / 13 | 13 / 13 | 3753.217 | 3620.500 | 0.000 | 12 | 312.768 |
| 9700x.yml | main | before | 39 | 39 / 39 | 39 / 39 | 2583.133 | 2583.133 | 0.000 | 39 | 66.234 |
| 9700x.yml | other | before | 1 | 1 / 1 | 1 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| 9700x.yml | targeted | before | 38 | 38 / 38 | 38 / 38 | 304.133 | 49.850 | 0.000 | 38 | 8.004 |
| 9700x.yml | queue | before | 40 | 41 / 41 | 25 / 40 | 7996.267 | 7996.267 | 0.000 | 40 | 199.907 |
| 9700x.yml | pr | before | 40 | 40 / 40 | 14 / 40 | 688.833 | 688.833 | 0.000 | 39 | 17.662 |
| 9700x.yml | targeted | after | 20 | 20 / 20 | 0 / 20 | 0.000 | 0.000 | 0.000 | 20 | 0.000 |
| 9700x.yml | full | after | 20 | 20 / 20 | 0 / 20 | 0.000 | 0.000 | 0.000 | 14 | 0.000 |
| 9700x.yml | queue | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| 9700x.yml | pr | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build-pgo.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build-pgo.yml | pr | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build.yml | pr | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| ci-timings.yml | reporting | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| ci-timings.yml | reporting | after | 16 | 16 / 16 | 0 / 16 | 0.000 | 0.000 | 0.000 | 15 | 0.000 |
| hosted-inputs-drill.yml | pr | before | 36 | 36 / 36 | 0 / 36 | 0.000 | 0.000 | 0.000 | 36 | 0.000 |
| hosted-inputs-drill.yml | full | before | 4 | 4 / 4 | 0 / 4 | 0.000 | 0.000 | 0.000 | 4 | 0.000 |
| hosted-inputs-drill.yml | pr | after | 4 | 4 / 4 | 0 / 4 | 0.000 | 0.000 | 0.000 | 4 | 0.000 |
| hosted-inputs-drill.yml | full | after | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| hotfix.yml | pr | before | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| hotfix.yml | pr | after | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| nightly-backfill.yml | reporting | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 36 | 0.000 |
| nightly-backfill.yml | reporting | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 30 | 0.000 |
| publish-hosted-inputs.yml | preparation | before | 2 | 2 / 2 | 0 / 2 | 0.000 | 0.000 | 0.000 | 2 | 0.000 |
| publish-hosted-inputs.yml | preparation | after | 2 | 2 / 2 | 0 / 2 | 0.000 | 0.000 | 0.000 | 2 | 0.000 |
| rerun.yml | reporting | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 8 | 0.000 |
| rerun.yml | reporting | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 6 | 0.000 |
| selfhost.yml | pr | before | 39 | 39 / 39 | 0 / 39 | 0.000 | 0.000 | 0.000 | 39 | 0.000 |
| selfhost.yml | full | before | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| selfhost.yml | full | after | 3 | 3 / 3 | 0 / 3 | 0.000 | 0.000 | 0.000 | 3 | 0.000 |
| selfhost.yml | pr | after | 37 | 37 / 37 | 0 / 37 | 0.000 | 0.000 | 0.000 | 37 | 0.000 |
| vector-claim-race.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| vector-claim-race.yml | pr | after | 18 | 18 / 18 | 0 / 18 | 0.000 | 0.000 | 0.000 | 18 | 0.000 |

Available resource totals include elapsed and step-only lower bounds; missing jobs/attempts are **not zero cost**. Retry work is the observed work of attempts greater than one, already included in the total. Per-SHA ratios describe the sampled head SHAs, not unobserved revisions or marginal change cost. Before/after cohorts must have comparable workflow/event/CPU coverage; bounded latest-run samples do not establish an arrival rate or a causal speedup.

| Workflow | Event | Cohort | Latest outcome | Runs |
| --- | --- | --- | --- | ---: |
| 9700x.yml | full | before | success | 8 |
| 9700x.yml | full | before | failure | 3 |
| 9700x.yml | full | before | cancelled | 2 |
| 9700x.yml | main | before | success | 39 |
| 9700x.yml | other | before | failure | 1 |
| 9700x.yml | targeted | before | success | 37 |
| 9700x.yml | targeted | before | failure | 1 |
| 9700x.yml | queue | before | success | 23 |
| 9700x.yml | queue | before | cancelled | 17 |
| 9700x.yml | pr | before | success | 35 |
| 9700x.yml | pr | before | failure | 5 |
| 9700x.yml | targeted | after | success | 20 |
| 9700x.yml | full | after | success | 5 |
| 9700x.yml | full | after | failure | 12 |
| 9700x.yml | full | after | cancelled | 3 |
| 9700x.yml | queue | after | success | 34 |
| 9700x.yml | queue | after | cancelled | 4 |
| 9700x.yml | queue | after | partial | 2 |
| 9700x.yml | pr | after | success | 16 |
| 9700x.yml | pr | after | failure | 19 |
| 9700x.yml | pr | after | cancelled | 5 |
| build-pgo.yml | pr | before | success | 40 |
| build-pgo.yml | pr | after | success | 40 |
| build.yml | pr | before | success | 26 |
| build.yml | pr | before | failure | 1 |
| build.yml | pr | before | cancelled | 13 |
| build.yml | pr | after | success | 30 |
| build.yml | pr | after | cancelled | 10 |
| ci-timings.yml | reporting | before | success | 37 |
| ci-timings.yml | reporting | before | failure | 3 |
| ci-timings.yml | reporting | after | success | 14 |
| ci-timings.yml | reporting | after | partial | 2 |
| hosted-inputs-drill.yml | pr | before | success | 30 |
| hosted-inputs-drill.yml | pr | before | cancelled | 6 |
| hosted-inputs-drill.yml | full | before | success | 4 |
| hosted-inputs-drill.yml | pr | after | success | 4 |
| hosted-inputs-drill.yml | full | after | success | 1 |
| hotfix.yml | pr | before | success | 1 |
| hotfix.yml | pr | after | success | 1 |
| nightly-backfill.yml | reporting | before | success | 31 |
| nightly-backfill.yml | reporting | before | cancelled | 9 |
| nightly-backfill.yml | reporting | after | success | 39 |
| nightly-backfill.yml | reporting | after | cancelled | 1 |
| publish-hosted-inputs.yml | preparation | before | success | 2 |
| publish-hosted-inputs.yml | preparation | after | success | 2 |
| rerun.yml | reporting | before | success | 5 |
| rerun.yml | reporting | before | skipped | 35 |
| rerun.yml | reporting | after | success | 15 |
| rerun.yml | reporting | after | skipped | 25 |
| selfhost.yml | pr | before | success | 39 |
| selfhost.yml | full | before | success | 1 |
| selfhost.yml | full | after | success | 3 |
| selfhost.yml | pr | after | success | 32 |
| selfhost.yml | pr | after | cancelled | 5 |
| vector-claim-race.yml | pr | before | success | 36 |
| vector-claim-race.yml | pr | before | cancelled | 4 |
| vector-claim-race.yml | pr | after | success | 17 |
| vector-claim-race.yml | pr | after | cancelled | 1 |

## Reconciled job phases

Each allocated job is partitioned once. Step spans are clipped to its observed execution interval; conflicting spans go to `overlap`. Missing steps and gaps go to `unclassified`. Skipped steps and unallocated/skipped jobs consume no reported execution. Setup/build is the sum of actual setup/build spans and does not depend on a native-test endpoint. `Compare`, `Time` and `Gauge` count with `Benchmark`, `Measure`, `Attribute`, `Profile` and the two Zen 5 sample reproduction steps.

Classification uses whole step names. A combined build-and-qualify step stays in one bucket; these are administrative phase groups, not instrumentation of commands inside a step. Unknown/new names remain unclassified.

| Runner class | Cohort | Observation | Jobs | Execution (s) | setup/build | correctness | measurement | uploads/reporting | other overhead | lock wait | unclassified | overlap | Residual (s) |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hosted | before | complete interval | 3502 | 896315 | 346298 | 487765 | 85 | 11363 | 28416 | 0 | 22388 | 0 | 0 |
| self-hosted | before | complete interval | 56 | 23220 | 3118 | 7655 | 9657 | 165 | 1994 | 0 | 631 | 0 | 0 |

Unknown execution: 0 allocated/possibly allocated jobs. Unallocated/skipped jobs: 2892. Missing step intervals: 0; unavailable step lists: 0; currently running step intervals: 0. These counts remain visible even when an available total reconciles.

Lock-log observations: wait 0 s in 0 jobs; hold 0 s in 0 jobs. A missing log/acquisition/release is unknown. Hold is an overlapping occupation metric, **not added** to execution phases. Whole-second logs and API timestamps can differ at the boundaries; the additive wait is clipped to the job.

## Observed runner classes and CPUs

CPU model comes from a job's log when available. Runner labels, CPU models and observed peak are not the account's configured concurrency limit. Unknown CPU/model/class stays explicit.

| Class | Labels | CPU model | Cohort | Jobs | Complete intervals | Available runner-min |
| --- | --- | --- | --- | ---: | ---: | ---: |
| self-hosted | self-hosted,Linux,X64,buster-zen5,ryzen-9700x | unknown | before | 56 | 56 | 387.000 |
| hosted | ubuntu-26.04 | unknown | before | 3502 | 3502 | 14938.583 |

## Merge queue, discarded work and finite capacity

Queue fate and test outcome are independent. A successful candidate may still be live. `invalidated` requires a deleted/moved candidate branch **and** an observed commit not on main; an unreadable API gives `unknown`. Invalidated work is discarded validation (rebuild/drop), not proof that a failure caused a rebuild.

| Fate | Queue runs | Available hosted runner-min | Available total runner-min |
| --- | ---: | ---: | ---: |
| merged | 12 | 4221.967 | 4221.967 |
| invalidated | 15 | 3774.300 | 3774.300 |
| unknown | 53 | 0.000 | 0.000 |

All sampled queue work / observed merged candidates: 666.356 hosted runner-min per merge (12 observed merges). This window ratio includes discarded work and retries; incomplete or unmatched cohorts make it a lower-bound accounting ratio, not an isolated candidate cost.

Potential supersession: 44 cancelled older PR runs have newer same-PR/workflow observations, consuming 0.000 available runner-min. Cancellation cause is not in the Actions snapshot, so **confirmed superseded waste is unknown**. Failure-attributed rebuild work is also unknown without queue lifecycle evidence; discarded candidate work and observed retry work are reported separately above.

Observed peak simultaneous hosted jobs: **353**, a lower bound on capacity exercised by this bounded repository sample, not the organization/account limit.

Actual configured account hosted concurrency: **unknown**. Published plan defaults and observed runner peaks are not an administrator's record. Supply the verified limit and its dated source before recommending numeric admission changes.

For `C_available` eligible runner slots, `W` hosted runner-minutes per candidate, `T` candidate critical-path/completion minutes, and `K` in-flight candidates, a necessary ceiling is `min(60*C_available/W, 60*K/T)` candidates/hour. Stability requires arrival rate below that ceiling **with headroom**. `C_available` must subtract simultaneous PR, nightly, preparation, reporting and other-repository demand; this latest-run sample is not an exhaustive account utilization window. Per-workflow `max-parallel` does not reserve account slots.

The 25 fully observed terminal candidates with known runner classes average W = 291.360 hosted runner-min and T = 17.255 min (all outcomes). The corresponding **sample-based upper-bound model**, not a safe admission setting, is `min(0.2059 * C_available, 3.4772 * K)` candidates/hour. Successful and failed candidates can have very different work; rerun this comparison by matched cohort before tuning.

Rebuild sensitivity: if a failed entry invalidates `d` later entries, budget the failed entry's consumed work **plus** the measured work discarded by those `d` entries and the replacement validations. `0 <= d <= K-1` bounds concurrent downstream exposure; do not multiply observed successful work by an invented failure rate. Keep integration concurrency bounded, choose shard fan-out jointly with account headroom and feedback latency, and admit optional preparation only within the residual budget using existing controls. This report changes no validation, cancellation, coalescing or coverage policy.

## Run receipts and critical-path indicators

The last completing job and the longest observed job help locate bottlenecks; neither proves the dependency DAG's critical path. `Any runner` is the union of observed allocated job intervals across attempts, so it does not double-count concurrent jobs. Where every interval is known, wall time = any-runner occupation + outside-execution time; the latter includes admission, dependency waits and retry gaps and is not all runner queueing.

| Run | Cohort | Outcome / fate | Complete resources | Available runner-min | Feedback (s) | Completion proxy (s) | Any runner (s) | Outside execution (s) | Last completing job | Longest observed job |
| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| [40194090899](https://github.com/buster14a/buster/actions/runs/40194090899) | before | success / na | yes | 14.083 | 467 | 1275 | 845 | 430 | [121171101773](https://github.com/buster14a/buster/actions/runs/40194090899/job/121171101773) Build and execute on Ryzen 7 9700X | [121171101773](https://github.com/buster14a/buster/actions/runs/40194090899/job/121171101773) Build and execute on Ryzen 7 9700X (845 s) |
| [40339586081](https://github.com/buster14a/buster/actions/runs/40339586081) | before | success / na | yes | 15.133 | 537 | 1412 | 908 | 504 | [121630301793](https://github.com/buster14a/buster/actions/runs/40339586081/job/121630301793) Build and execute on Ryzen 7 9700X | [121630301793](https://github.com/buster14a/buster/actions/runs/40339586081/job/121630301793) Build and execute on Ryzen 7 9700X (908 s) |
| [40511803810](https://github.com/buster14a/buster/actions/runs/40511803810) | before | success / na | yes | 14.883 | 2731 | 3621 | 893 | 2728 | [122215379641](https://github.com/buster14a/buster/actions/runs/40511803810/job/122215379641) Build and execute on Ryzen 7 9700X | [122215379641](https://github.com/buster14a/buster/actions/runs/40511803810/job/122215379641) Build and execute on Ryzen 7 9700X (893 s) |
| [40703461771](https://github.com/buster14a/buster/actions/runs/40703461771) | before | success / na | yes | 15.500 | 5 | 932 | 930 | 2 | [122869172723](https://github.com/buster14a/buster/actions/runs/40703461771/job/122869172723) Build and execute on Ryzen 7 9700X | [122869172723](https://github.com/buster14a/buster/actions/runs/40703461771/job/122869172723) Build and execute on Ryzen 7 9700X (930 s) |
| [40892381626](https://github.com/buster14a/buster/actions/runs/40892381626) | before | success / na | yes | 47.833 | 37 | 3321 | 2020 | 1301 | [123545374033](https://github.com/buster14a/buster/actions/runs/40892381626/job/123545374033) Build and execute on Ryzen 7 9700X | [123512346739](https://github.com/buster14a/buster/actions/runs/40892381626/job/123512346739) Tests on Ubuntu 26.04 (Clang 23, x86-64) (1034 s) |
| [41071226835](https://github.com/buster14a/buster/actions/runs/41071226835) | before | failure / na | yes | 548.767 | 34 | 5367 | 5362 | 5 | [124162621060](https://github.com/buster14a/buster/actions/runs/41071226835/job/124162621060) Build and execute on Ryzen 7 9700X | [124115608250](https://github.com/buster14a/buster/actions/runs/41071226835/job/124115608250) Tests on Ubuntu 26.04 (Clang 23, x86-64, memory, O3) (5358 s) |
| [41206984756](https://github.com/buster14a/buster/actions/runs/41206984756) | before | cancelled / na | yes | 570.333 | 31 | 5436 | 5431 | 5 | [124574615560](https://github.com/buster14a/buster/actions/runs/41206984756/job/124574615560) Build and execute on Ryzen 7 9700X | [124553975769](https://github.com/buster14a/buster/actions/runs/41206984756/job/124553975769) Tests on Ubuntu 26.04 (Clang 23, native, memory, O3) (5417 s) |
| [41315931875](https://github.com/buster14a/buster/actions/runs/41315931875) | before | success / na | yes | 715.350 | 36 | 8659 | 6946 | 1713 | [124912234376](https://github.com/buster14a/buster/actions/runs/41315931875/job/124912234376) Build and execute on Ryzen 7 9700X | [124875854512](https://github.com/buster14a/buster/actions/runs/41315931875/job/124875854512) Tests on Ubuntu 26.04 (Clang 23, native, memory, O3) (5872 s) |
| [41489600921](https://github.com/buster14a/buster/actions/runs/41489600921) | before | failure / na | yes | 564.067 | 33 | 5390 | 5385 | 5 | [125477372762](https://github.com/buster14a/buster/actions/runs/41489600921/job/125477372762) Build and execute on Ryzen 7 9700X | [125428825247](https://github.com/buster14a/buster/actions/runs/41489600921/job/125428825247) Tests on Ubuntu 26.04 (Clang 23, x86-64, memory, O3) (5371 s) |
| [41663216107](https://github.com/buster14a/buster/actions/runs/41663216107) | before | cancelled / na | yes | 791.450 | 60 | 4423 | 2437 | 1986 | [126056121358](https://github.com/buster14a/buster/actions/runs/41663216107/job/126056121358) Build and execute on Ryzen 7 9700X | [126011769249](https://github.com/buster14a/buster/actions/runs/41663216107/job/126011769249) Tests on Ubuntu 26.04 (Clang 23, native, memory, O3, shard 1 of 4) (2150 s) |
| [41859445697](https://github.com/buster14a/buster/actions/runs/41859445697) | before | success / na | yes | 1.450 | unknown | 64 | 61 | 3 | [126676878891](https://github.com/buster14a/buster/actions/runs/41859445697/job/126676878891) Reuse evidence and hardware admission | [126676878891](https://github.com/buster14a/buster/actions/runs/41859445697/job/126676878891) Reuse evidence and hardware admission (61 s) |
| [43280270776](https://github.com/buster14a/buster/actions/runs/43280270776) | before | success / na | yes | 67.650 | 39 | 892 | 883 | 9 | [131408264108](https://github.com/buster14a/buster/actions/runs/43280270776/job/131408264108) Coverage record | [131399981056](https://github.com/buster14a/buster/actions/runs/43280270776/job/131399981056) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (812 s) |
| [43281215722](https://github.com/buster14a/buster/actions/runs/43281215722) | before | success / na | yes | 67.600 | 45 | 779 | 770 | 9 | [131410386884](https://github.com/buster14a/buster/actions/runs/43281215722/job/131410386884) Coverage record | [131403316326](https://github.com/buster14a/buster/actions/runs/43281215722/job/131403316326) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (698 s) |
| [43281352140](https://github.com/buster14a/buster/actions/runs/43281352140) | before | success / na | yes | 69.533 | 43 | 905 | 895 | 10 | [131412107866](https://github.com/buster14a/buster/actions/runs/43281352140/job/131412107866) Coverage record | [131403847577](https://github.com/buster14a/buster/actions/runs/43281352140/job/131403847577) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (821 s) |
| [43281638510](https://github.com/buster14a/buster/actions/runs/43281638510) | before | success / na | yes | 64.767 | 22 | 919 | 910 | 9 | [131413200814](https://github.com/buster14a/buster/actions/runs/43281638510/job/131413200814) Coverage record | [131405035944](https://github.com/buster14a/buster/actions/runs/43281638510/job/131405035944) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (816 s) |
| [43282855170](https://github.com/buster14a/buster/actions/runs/43282855170) | before | success / na | yes | 65.900 | 17 | 908 | 900 | 8 | [131417271613](https://github.com/buster14a/buster/actions/runs/43282855170/job/131417271613) Coverage record | [131409167725](https://github.com/buster14a/buster/actions/runs/43282855170/job/131409167725) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (818 s) |
| [43283174619](https://github.com/buster14a/buster/actions/runs/43283174619) | before | success / na | yes | 61.983 | 19 | 686 | 677 | 9 | [131416203325](https://github.com/buster14a/buster/actions/runs/43283174619/job/131416203325) Coverage record | [131410163123](https://github.com/buster14a/buster/actions/runs/43283174619/job/131410163123) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (609 s) |
| [43284511770](https://github.com/buster14a/buster/actions/runs/43284511770) | before | success / na | yes | 73.783 | 20 | 1042 | 1033 | 9 | [131424488441](https://github.com/buster14a/buster/actions/runs/43284511770/job/131424488441) Coverage record | [131414974933](https://github.com/buster14a/buster/actions/runs/43284511770/job/131414974933) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 3 of 4) (947 s) |
| [43288132884](https://github.com/buster14a/buster/actions/runs/43288132884) | before | success / na | yes | 68.167 | 18 | 898 | 889 | 9 | [131435711436](https://github.com/buster14a/buster/actions/runs/43288132884/job/131435711436) Coverage record | [131427482252](https://github.com/buster14a/buster/actions/runs/43288132884/job/131427482252) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (822 s) |
| [43288630997](https://github.com/buster14a/buster/actions/runs/43288630997) | before | success / na | yes | 66.133 | 18 | 825 | 816 | 9 | [131436732339](https://github.com/buster14a/buster/actions/runs/43288630997/job/131436732339) Coverage record | [131429241266](https://github.com/buster14a/buster/actions/runs/43288630997/job/131429241266) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (750 s) |
| [43290511402](https://github.com/buster14a/buster/actions/runs/43290511402) | before | success / na | yes | 66.233 | 21 | 863 | 855 | 8 | [131443600092](https://github.com/buster14a/buster/actions/runs/43290511402/job/131443600092) Coverage record | [131435963977](https://github.com/buster14a/buster/actions/runs/43290511402/job/131435963977) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (768 s) |
| [43292416323](https://github.com/buster14a/buster/actions/runs/43292416323) | before | success / na | yes | 63.233 | 18 | 717 | 706 | 11 | [131448699565](https://github.com/buster14a/buster/actions/runs/43292416323/job/131448699565) Coverage record | [131442506166](https://github.com/buster14a/buster/actions/runs/43292416323/job/131442506166) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 4 of 4) (629 s) |
| [43296049376](https://github.com/buster14a/buster/actions/runs/43296049376) | before | success / na | yes | 63.617 | 21 | 711 | 701 | 10 | [131461405673](https://github.com/buster14a/buster/actions/runs/43296049376/job/131461405673) Coverage record | [131455180392](https://github.com/buster14a/buster/actions/runs/43296049376/job/131455180392) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 4 of 4) (632 s) |
| [43298228220](https://github.com/buster14a/buster/actions/runs/43298228220) | before | success / na | yes | 69.817 | 22 | 944 | 933 | 11 | [131471227602](https://github.com/buster14a/buster/actions/runs/43298228220/job/131471227602) Coverage record | [131462942361](https://github.com/buster14a/buster/actions/runs/43298228220/job/131462942361) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (847 s) |
| [43299496063](https://github.com/buster14a/buster/actions/runs/43299496063) | before | success / na | yes | 63.950 | 20 | 779 | 770 | 9 | [131473955473](https://github.com/buster14a/buster/actions/runs/43299496063/job/131473955473) Coverage record | [131467144786](https://github.com/buster14a/buster/actions/runs/43299496063/job/131467144786) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (701 s) |
| [43300716081](https://github.com/buster14a/buster/actions/runs/43300716081) | before | success / na | yes | 62.633 | 17 | 745 | 737 | 8 | [131477886347](https://github.com/buster14a/buster/actions/runs/43300716081/job/131477886347) Coverage record | [131471454524](https://github.com/buster14a/buster/actions/runs/43300716081/job/131471454524) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (666 s) |
| [43301157670](https://github.com/buster14a/buster/actions/runs/43301157670) | before | success / na | yes | 64.533 | 21 | 710 | 700 | 10 | [131479070250](https://github.com/buster14a/buster/actions/runs/43301157670/job/131479070250) Coverage record | [131473086121](https://github.com/buster14a/buster/actions/runs/43301157670/job/131473086121) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (621 s) |
| [43302134494](https://github.com/buster14a/buster/actions/runs/43302134494) | before | success / na | yes | 63.100 | 21 | 704 | 695 | 9 | [131482347394](https://github.com/buster14a/buster/actions/runs/43302134494/job/131482347394) Coverage record | [131476418484](https://github.com/buster14a/buster/actions/runs/43302134494/job/131476418484) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (621 s) |
| [43304015166](https://github.com/buster14a/buster/actions/runs/43304015166) | before | success / na | yes | 65.033 | 19 | 787 | 777 | 10 | [131489771965](https://github.com/buster14a/buster/actions/runs/43304015166/job/131489771965) Coverage record | [131482983199](https://github.com/buster14a/buster/actions/runs/43304015166/job/131482983199) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (706 s) |
| [43305480612](https://github.com/buster14a/buster/actions/runs/43305480612) | before | success / na | yes | 67.017 | 20 | 803 | 792 | 11 | [131495226645](https://github.com/buster14a/buster/actions/runs/43305480612/job/131495226645) Coverage record | [131488240123](https://github.com/buster14a/buster/actions/runs/43305480612/job/131488240123) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (711 s) |
| [43305630945](https://github.com/buster14a/buster/actions/runs/43305630945) | before | success / na | yes | 65.100 | 20 | 802 | 793 | 9 | [131495769355](https://github.com/buster14a/buster/actions/runs/43305630945/job/131495769355) Coverage record | [131488680435](https://github.com/buster14a/buster/actions/runs/43305630945/job/131488680435) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (721 s) |
| [43310382375](https://github.com/buster14a/buster/actions/runs/43310382375) | before | success / na | yes | 64.583 | 17 | 783 | 772 | 11 | [131511845439](https://github.com/buster14a/buster/actions/runs/43310382375/job/131511845439) Coverage record | [131505247686](https://github.com/buster14a/buster/actions/runs/43310382375/job/131505247686) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (694 s) |
| [43320715039](https://github.com/buster14a/buster/actions/runs/43320715039) | before | success / na | yes | 70.067 | 18 | 903 | 895 | 8 | [131548211500](https://github.com/buster14a/buster/actions/runs/43320715039/job/131548211500) Coverage record | [131540947755](https://github.com/buster14a/buster/actions/runs/43320715039/job/131540947755) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (821 s) |
| [43321142642](https://github.com/buster14a/buster/actions/runs/43321142642) | before | success / na | yes | 65.233 | 19 | 902 | 893 | 9 | [131549608860](https://github.com/buster14a/buster/actions/runs/43321142642/job/131549608860) Coverage record | [131542465334](https://github.com/buster14a/buster/actions/runs/43321142642/job/131542465334) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (811 s) |
| [43322057491](https://github.com/buster14a/buster/actions/runs/43322057491) | before | success / na | yes | 66.367 | 19 | 897 | 887 | 10 | [131552632877](https://github.com/buster14a/buster/actions/runs/43322057491/job/131552632877) Coverage record | [131545643653](https://github.com/buster14a/buster/actions/runs/43322057491/job/131545643653) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (803 s) |
| [43322259347](https://github.com/buster14a/buster/actions/runs/43322259347) | before | success / na | yes | 63.017 | 27 | 797 | 787 | 10 | [131552478795](https://github.com/buster14a/buster/actions/runs/43322259347/job/131552478795) Coverage record | [131546324229](https://github.com/buster14a/buster/actions/runs/43322259347/job/131546324229) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (707 s) |
| [43323329136](https://github.com/buster14a/buster/actions/runs/43323329136) | before | success / na | yes | 65.233 | 18 | 771 | 763 | 8 | [131555773296](https://github.com/buster14a/buster/actions/runs/43323329136/job/131555773296) Coverage record | [131549927703](https://github.com/buster14a/buster/actions/runs/43323329136/job/131549927703) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (692 s) |
| [43390874042](https://github.com/buster14a/buster/actions/runs/43390874042) | before | success / na | yes | 66.483 | 20 | 909 | 900 | 9 | [131776572217](https://github.com/buster14a/buster/actions/runs/43390874042/job/131776572217) Coverage record | [131770693098](https://github.com/buster14a/buster/actions/runs/43390874042/job/131770693098) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (822 s) |
| [43392418175](https://github.com/buster14a/buster/actions/runs/43392418175) | before | success / na | yes | 66.333 | 21 | 806 | 797 | 9 | [131780833081](https://github.com/buster14a/buster/actions/runs/43392418175/job/131780833081) Coverage record | [131775728489](https://github.com/buster14a/buster/actions/runs/43392418175/job/131775728489) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (724 s) |
| [43394543303](https://github.com/buster14a/buster/actions/runs/43394543303) | before | success / na | yes | 68.833 | 21 | 845 | 836 | 9 | [131788110283](https://github.com/buster14a/buster/actions/runs/43394543303/job/131788110283) Coverage record | [131782635146](https://github.com/buster14a/buster/actions/runs/43394543303/job/131782635146) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (761 s) |
| [43413689371](https://github.com/buster14a/buster/actions/runs/43413689371) | before | success / na | yes | 68.617 | 18 | 845 | 837 | 8 | [131852571067](https://github.com/buster14a/buster/actions/runs/43413689371/job/131852571067) Coverage record | [131846756557](https://github.com/buster14a/buster/actions/runs/43413689371/job/131846756557) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (751 s) |
| [43413956687](https://github.com/buster14a/buster/actions/runs/43413956687) | before | success / na | yes | 64.583 | 19 | 776 | 767 | 9 | [131852972069](https://github.com/buster14a/buster/actions/runs/43413956687/job/131852972069) Coverage record | [131847516353](https://github.com/buster14a/buster/actions/runs/43413956687/job/131847516353) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (702 s) |
| [43414059620](https://github.com/buster14a/buster/actions/runs/43414059620) | before | success / na | yes | 65.200 | 32 | 807 | 798 | 9 | [131853524594](https://github.com/buster14a/buster/actions/runs/43414059620/job/131853524594) Coverage record | [131847973149](https://github.com/buster14a/buster/actions/runs/43414059620/job/131847973149) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (717 s) |
| [43414131920](https://github.com/buster14a/buster/actions/runs/43414131920) | before | success / na | yes | 62.983 | 20 | 821 | 811 | 10 | [131853852396](https://github.com/buster14a/buster/actions/runs/43414131920/job/131853852396) Coverage record | [131848129020](https://github.com/buster14a/buster/actions/runs/43414131920/job/131848129020) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (738 s) |
| [43414248419](https://github.com/buster14a/buster/actions/runs/43414248419) | before | success / na | yes | 70.217 | 20 | 935 | 929 | 6 | [131855137092](https://github.com/buster14a/buster/actions/runs/43414248419/job/131855137092) Coverage record | [131848567047](https://github.com/buster14a/buster/actions/runs/43414248419/job/131848567047) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (849 s) |
| [43414375780](https://github.com/buster14a/buster/actions/runs/43414375780) | before | success / na | yes | 64.600 | 23 | 736 | 728 | 8 | [131854039521](https://github.com/buster14a/buster/actions/runs/43414375780/job/131854039521) Coverage record | [131848952868](https://github.com/buster14a/buster/actions/runs/43414375780/job/131848952868) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (635 s) |
| [43414413100](https://github.com/buster14a/buster/actions/runs/43414413100) | before | success / na | yes | 69.533 | 19 | 911 | 901 | 10 | [131855494308](https://github.com/buster14a/buster/actions/runs/43414413100/job/131855494308) Coverage record | [131849139037](https://github.com/buster14a/buster/actions/runs/43414413100/job/131849139037) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (824 s) |
| [43419653145](https://github.com/buster14a/buster/actions/runs/43419653145) | before | success / na | yes | 64.250 | 21 | 821 | 811 | 10 | [131872071176](https://github.com/buster14a/buster/actions/runs/43419653145/job/131872071176) Coverage record | [131866683432](https://github.com/buster14a/buster/actions/runs/43419653145/job/131866683432) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (734 s) |
| [43419721952](https://github.com/buster14a/buster/actions/runs/43419721952) | before | success / na | yes | 68.083 | 18 | 902 | 892 | 10 | [131872895088](https://github.com/buster14a/buster/actions/runs/43419721952/job/131872895088) Coverage record | [131866829420](https://github.com/buster14a/buster/actions/runs/43419721952/job/131866829420) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (822 s) |
| [43460668095](https://github.com/buster14a/buster/actions/runs/43460668095) | before | success / na | yes | 69.133 | 21 | 855 | 847 | 8 | [132014661750](https://github.com/buster14a/buster/actions/runs/43460668095/job/132014661750) Coverage record | [132007509131](https://github.com/buster14a/buster/actions/runs/43460668095/job/132007509131) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (732 s) |
| [47532932813](https://github.com/buster14a/buster/actions/runs/47532932813) | before | failure / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47762829702](https://github.com/buster14a/buster/actions/runs/47762829702) | before | success / na | yes | 6.100 | 23 | 332 | 325 | 7 | [146443322532](https://github.com/buster14a/buster/actions/runs/47762829702/job/146443322532) Coverage record | [146441283251](https://github.com/buster14a/buster/actions/runs/47762829702/job/146441283251) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (289 s) |
| [47763600965](https://github.com/buster14a/buster/actions/runs/47763600965) | before | success / na | yes | 6.550 | 24 | 358 | 350 | 8 | [146445974930](https://github.com/buster14a/buster/actions/runs/47763600965/job/146445974930) Coverage record | [146443764145](https://github.com/buster14a/buster/actions/runs/47763600965/job/146443764145) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (312 s) |
| [47764455261](https://github.com/buster14a/buster/actions/runs/47764455261) | before | success / na | yes | 7.050 | 24 | 388 | 379 | 9 | [146448914798](https://github.com/buster14a/buster/actions/runs/47764455261/job/146448914798) Coverage record | [146446488682](https://github.com/buster14a/buster/actions/runs/47764455261/job/146446488682) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (341 s) |
| [47917877267](https://github.com/buster14a/buster/actions/runs/47917877267) | before | success / na | yes | 401.383 | 48 | 2764 | 2753 | 11 | [147003535746](https://github.com/buster14a/buster/actions/runs/47917877267/job/147003535746) Coverage record | [146973394434](https://github.com/buster14a/buster/actions/runs/47917877267/job/146973394434) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2669 s) |
| [47959482162](https://github.com/buster14a/buster/actions/runs/47959482162) | before | failure / na | yes | 52.983 | 55 | 3155 | 3130 | 25 | [147142711983](https://github.com/buster14a/buster/actions/runs/47959482162/job/147142711983) Coverage record | [147118126134](https://github.com/buster14a/buster/actions/runs/47959482162/job/147118126134) prepare-zen5 / prepare (993 s) |
| [47966950843](https://github.com/buster14a/buster/actions/runs/47966950843) | before | success / na | yes | 8.467 | 20 | 477 | 470 | 7 | [147146647053](https://github.com/buster14a/buster/actions/runs/47966950843/job/147146647053) Coverage record | [147143255130](https://github.com/buster14a/buster/actions/runs/47966950843/job/147143255130) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (435 s) |
| [47968138912](https://github.com/buster14a/buster/actions/runs/47968138912) | before | success / na | yes | 6.133 | 23 | 332 | 325 | 7 | [147149476640](https://github.com/buster14a/buster/actions/runs/47968138912/job/147149476640) Coverage record | [147147244073](https://github.com/buster14a/buster/actions/runs/47968138912/job/147147244073) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (289 s) |
| [47968945317](https://github.com/buster14a/buster/actions/runs/47968945317) | before | success / na | yes | 6.133 | 23 | 337 | 327 | 10 | [147152274878](https://github.com/buster14a/buster/actions/runs/47968945317/job/147152274878) Coverage record | [147150017907](https://github.com/buster14a/buster/actions/runs/47968945317/job/147150017907) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (288 s) |
| [47969753791](https://github.com/buster14a/buster/actions/runs/47969753791) | before | success / na | yes | 8.667 | 22 | 488 | 480 | 8 | [147156202053](https://github.com/buster14a/buster/actions/runs/47969753791/job/147156202053) Coverage record | [147152773828](https://github.com/buster14a/buster/actions/runs/47969753791/job/147152773828) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (442 s) |
| [47970928301](https://github.com/buster14a/buster/actions/runs/47970928301) | before | success / na | yes | 6.233 | 25 | 336 | 329 | 7 | [147158982560](https://github.com/buster14a/buster/actions/runs/47970928301/job/147158982560) Coverage record | [147156746195](https://github.com/buster14a/buster/actions/runs/47970928301/job/147156746195) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (289 s) |
| [47971739919](https://github.com/buster14a/buster/actions/runs/47971739919) | before | success / na | yes | 7.367 | 24 | 413 | 405 | 8 | [147162264150](https://github.com/buster14a/buster/actions/runs/47971739919/job/147162264150) Coverage record | [147159435328](https://github.com/buster14a/buster/actions/runs/47971739919/job/147159435328) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (373 s) |
| [47972755152](https://github.com/buster14a/buster/actions/runs/47972755152) | before | success / na | yes | 8.133 | 25 | 455 | 445 | 10 | [147165875824](https://github.com/buster14a/buster/actions/runs/47972755152/job/147165875824) Coverage record | [147162867377](https://github.com/buster14a/buster/actions/runs/47972755152/job/147162867377) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (411 s) |
| [47973811555](https://github.com/buster14a/buster/actions/runs/47973811555) | before | success / na | yes | 6.750 | 21 | 374 | 365 | 9 | [147168784064](https://github.com/buster14a/buster/actions/runs/47973811555/job/147168784064) Coverage record | [147166361190](https://github.com/buster14a/buster/actions/runs/47973811555/job/147166361190) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (330 s) |
| [47974651918](https://github.com/buster14a/buster/actions/runs/47974651918) | before | success / na | yes | 7.733 | 23 | 429 | 421 | 8 | [147171912109](https://github.com/buster14a/buster/actions/runs/47974651918/job/147171912109) Coverage record | [147169161847](https://github.com/buster14a/buster/actions/runs/47974651918/job/147169161847) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (382 s) |
| [47975634789](https://github.com/buster14a/buster/actions/runs/47975634789) | before | success / na | yes | 8.383 | 25 | 465 | 457 | 8 | [147175502921](https://github.com/buster14a/buster/actions/runs/47975634789/job/147175502921) Coverage record | [147172420186](https://github.com/buster14a/buster/actions/runs/47975634789/job/147172420186) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (412 s) |
| [47976716183](https://github.com/buster14a/buster/actions/runs/47976716183) | before | success / na | yes | 12.167 | 26 | 694 | 686 | 8 | [147180835283](https://github.com/buster14a/buster/actions/runs/47976716183/job/147180835283) Coverage record | [147175991403](https://github.com/buster14a/buster/actions/runs/47976716183/job/147175991403) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (648 s) |
| [47978337012](https://github.com/buster14a/buster/actions/runs/47978337012) | before | success / na | yes | 7.683 | 26 | 426 | 418 | 8 | [147184185593](https://github.com/buster14a/buster/actions/runs/47978337012/job/147184185593) Coverage record | [147181428730](https://github.com/buster14a/buster/actions/runs/47978337012/job/147181428730) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (380 s) |
| [47979315542](https://github.com/buster14a/buster/actions/runs/47979315542) | before | success / na | yes | 8.483 | 23 | 475 | 469 | 6 | [147187830930](https://github.com/buster14a/buster/actions/runs/47979315542/job/147187830930) Coverage record | [147184706258](https://github.com/buster14a/buster/actions/runs/47979315542/job/147184706258) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (430 s) |
| [47980454879](https://github.com/buster14a/buster/actions/runs/47980454879) | before | success / na | yes | 7.283 | 24 | 405 | 397 | 8 | [147190957329](https://github.com/buster14a/buster/actions/runs/47980454879/job/147190957329) Coverage record | [147188404951](https://github.com/buster14a/buster/actions/runs/47980454879/job/147188404951) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (361 s) |
| [47981364097](https://github.com/buster14a/buster/actions/runs/47981364097) | before | success / na | yes | 8.783 | 25 | 497 | 489 | 8 | [147194491556](https://github.com/buster14a/buster/actions/runs/47981364097/job/147194491556) Coverage record | [147191381714](https://github.com/buster14a/buster/actions/runs/47981364097/job/147191381714) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (450 s) |
| [47982445950](https://github.com/buster14a/buster/actions/runs/47982445950) | before | success / na | yes | 9.500 | 24 | 538 | 529 | 9 | [147198327455](https://github.com/buster14a/buster/actions/runs/47982445950/job/147198327455) Coverage record | [147194930550](https://github.com/buster14a/buster/actions/runs/47982445950/job/147194930550) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (491 s) |
| [47983601386](https://github.com/buster14a/buster/actions/runs/47983601386) | before | success / na | yes | 6.133 | 23 | 337 | 329 | 8 | [147200875645](https://github.com/buster14a/buster/actions/runs/47983601386/job/147200875645) Coverage record | [147198742897](https://github.com/buster14a/buster/actions/runs/47983601386/job/147198742897) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (291 s) |
| [47984385617](https://github.com/buster14a/buster/actions/runs/47984385617) | before | success / na | yes | 8.667 | 22 | 485 | 478 | 7 | [147204539794](https://github.com/buster14a/buster/actions/runs/47984385617/job/147204539794) Coverage record | [147201331736](https://github.com/buster14a/buster/actions/runs/47984385617/job/147201331736) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (441 s) |
| [47985513266](https://github.com/buster14a/buster/actions/runs/47985513266) | before | success / na | yes | 9.867 | 34 | 555 | 547 | 8 | [147208698345](https://github.com/buster14a/buster/actions/runs/47985513266/job/147208698345) Coverage record | [147205126315](https://github.com/buster14a/buster/actions/runs/47985513266/job/147205126315) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (503 s) |
| [47986751619](https://github.com/buster14a/buster/actions/runs/47986751619) | before | success / na | yes | 9.300 | 25 | 528 | 518 | 10 | [147212552419](https://github.com/buster14a/buster/actions/runs/47986751619/job/147212552419) Coverage record | [147209147792](https://github.com/buster14a/buster/actions/runs/47986751619/job/147209147792) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (478 s) |
| [47987929191](https://github.com/buster14a/buster/actions/runs/47987929191) | before | success / na | yes | 6.183 | 22 | 339 | 330 | 9 | [147215021530](https://github.com/buster14a/buster/actions/runs/47987929191/job/147215021530) Coverage record | [147212999738](https://github.com/buster14a/buster/actions/runs/47987929191/job/147212999738) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (293 s) |
| [47988669606](https://github.com/buster14a/buster/actions/runs/47988669606) | before | success / na | yes | 9.067 | 22 | 511 | 502 | 9 | [147218701538](https://github.com/buster14a/buster/actions/runs/47988669606/job/147218701538) Coverage record | [147215455805](https://github.com/buster14a/buster/actions/runs/47988669606/job/147215455805) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (466 s) |
| [47989811304](https://github.com/buster14a/buster/actions/runs/47989811304) | before | success / na | yes | 7.633 | 21 | 428 | 421 | 7 | [147221864688](https://github.com/buster14a/buster/actions/runs/47989811304/job/147221864688) Coverage record | [147219262631](https://github.com/buster14a/buster/actions/runs/47989811304/job/147219262631) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (384 s) |
| [47990737085](https://github.com/buster14a/buster/actions/runs/47990737085) | before | success / na | yes | 6.733 | 24 | 367 | 359 | 8 | [147224603979](https://github.com/buster14a/buster/actions/runs/47990737085/job/147224603979) Coverage record | [147222312142](https://github.com/buster14a/buster/actions/runs/47990737085/job/147222312142) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (319 s) |
| [47991590131](https://github.com/buster14a/buster/actions/runs/47991590131) | before | success / na | yes | 8.967 | 25 | 503 | 493 | 10 | [147228426815](https://github.com/buster14a/buster/actions/runs/47991590131/job/147228426815) Coverage record | [147225093144](https://github.com/buster14a/buster/actions/runs/47991590131/job/147225093144) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (455 s) |
| [47992741822](https://github.com/buster14a/buster/actions/runs/47992741822) | before | success / na | yes | 7.517 | 20 | 419 | 411 | 8 | [147231555423](https://github.com/buster14a/buster/actions/runs/47992741822/job/147231555423) Coverage record | [147228864835](https://github.com/buster14a/buster/actions/runs/47992741822/job/147228864835) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (374 s) |
| [47993734702](https://github.com/buster14a/buster/actions/runs/47993734702) | before | success / na | yes | 8.917 | 20 | 504 | 496 | 8 | [147235395883](https://github.com/buster14a/buster/actions/runs/47993734702/job/147235395883) Coverage record | [147232096807](https://github.com/buster14a/buster/actions/runs/47993734702/job/147232096807) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (459 s) |
| [47994853534](https://github.com/buster14a/buster/actions/runs/47994853534) | before | success / na | yes | 8.200 | 30 | 463 | 449 | 14 | [147238812098](https://github.com/buster14a/buster/actions/runs/47994853534/job/147238812098) Coverage record | [147235862361](https://github.com/buster14a/buster/actions/runs/47994853534/job/147235862361) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (411 s) |
| [47995909252](https://github.com/buster14a/buster/actions/runs/47995909252) | before | success / na | yes | 8.817 | 23 | 498 | 490 | 8 | [147242533589](https://github.com/buster14a/buster/actions/runs/47995909252/job/147242533589) Coverage record | [147239254436](https://github.com/buster14a/buster/actions/runs/47995909252/job/147239254436) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (455 s) |
| [47997023613](https://github.com/buster14a/buster/actions/runs/47997023613) | before | success / na | yes | 7.867 | 24 | 437 | 429 | 8 | [147245724043](https://github.com/buster14a/buster/actions/runs/47997023613/job/147245724043) Coverage record | [147242998513](https://github.com/buster14a/buster/actions/runs/47997023613/job/147242998513) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (387 s) |
| [47997995757](https://github.com/buster14a/buster/actions/runs/47997995757) | before | success / na | yes | 7.850 | 24 | 439 | 430 | 9 | [147248953715](https://github.com/buster14a/buster/actions/runs/47997995757/job/147248953715) Coverage record | [147246149428](https://github.com/buster14a/buster/actions/runs/47997995757/job/147246149428) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (394 s) |
| [47998982179](https://github.com/buster14a/buster/actions/runs/47998982179) | before | success / na | yes | 8.900 | 22 | 498 | 490 | 8 | [147252815280](https://github.com/buster14a/buster/actions/runs/47998982179/job/147252815280) Coverage record | [147249392601](https://github.com/buster14a/buster/actions/runs/47998982179/job/147249392601) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (454 s) |
| [48000170674](https://github.com/buster14a/buster/actions/runs/48000170674) | before | success / na | yes | 9.533 | 22 | 543 | 534 | 9 | [147257077313](https://github.com/buster14a/buster/actions/runs/48000170674/job/147257077313) Coverage record | [147253276000](https://github.com/buster14a/buster/actions/runs/48000170674/job/147253276000) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (502 s) |
| [48001512909](https://github.com/buster14a/buster/actions/runs/48001512909) | before | failure / na | yes | 7.183 | 23 | 402 | 394 | 8 | [147260453457](https://github.com/buster14a/buster/actions/runs/48001512909/job/147260453457) Coverage record | [147257691855](https://github.com/buster14a/buster/actions/runs/48001512909/job/147257691855) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (362 s) |
| [48002482450](https://github.com/buster14a/buster/actions/runs/48002482450) | before | success / na | yes | 9.200 | 20 | 524 | 515 | 9 | [147264534597](https://github.com/buster14a/buster/actions/runs/48002482450/job/147264534597) Coverage record | [147260929171](https://github.com/buster14a/buster/actions/runs/48002482450/job/147260929171) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (476 s) |
| [48062581633](https://github.com/buster14a/buster/actions/runs/48062581633) | before | success / merged | yes | 368.017 | 49 | 1330 | 1319 | 11 | [147477310344](https://github.com/buster14a/buster/actions/runs/48062581633/job/147477310344) Coverage record | [147464833199](https://github.com/buster14a/buster/actions/runs/48062581633/job/147464833199) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 4 (Clang 23, none address thread memory, O3) (1212 s) |
| [48063326295](https://github.com/buster14a/buster/actions/runs/48063326295) | before | cancelled / invalidated | yes | 271.100 | 43 | 824 | 816 | 8 | [147474797239](https://github.com/buster14a/buster/actions/runs/48063326295/job/147474797239) Coverage record | [147467349598](https://github.com/buster14a/buster/actions/runs/48063326295/job/147467349598) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 7 (fuzz) (689 s) |
| [48064606644](https://github.com/buster14a/buster/actions/runs/48064606644) | before | success / na | yes | 45.050 | 71 | 692 | 682 | 10 | [147478016546](https://github.com/buster14a/buster/actions/runs/48064606644/job/147478016546) Coverage record | [147471934288](https://github.com/buster14a/buster/actions/runs/48064606644/job/147471934288) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 9 (Clang 23, none, O3) (580 s) |
| [48064728344](https://github.com/buster14a/buster/actions/runs/48064728344) | before | cancelled / invalidated | yes | 257.083 | 50 | 787 | 779 | 8 | [147479453200](https://github.com/buster14a/buster/actions/runs/48064728344/job/147479453200) Coverage record | [147472155489](https://github.com/buster14a/buster/actions/runs/48064728344/job/147472155489) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 5 (fuzz) (657 s) |
| [48064787431](https://github.com/buster14a/buster/actions/runs/48064787431) | before | cancelled / invalidated | yes | 249.100 | 50 | 755 | 748 | 7 | [147479350102](https://github.com/buster14a/buster/actions/runs/48064787431/job/147479350102) Coverage record | [147472362707](https://github.com/buster14a/buster/actions/runs/48064787431/job/147472362707) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 8 (fuzz) (630 s) |
| [48064884587](https://github.com/buster14a/buster/actions/runs/48064884587) | before | cancelled / invalidated | yes | 257.267 | 52 | 771 | 764 | 7 | [147479838456](https://github.com/buster14a/buster/actions/runs/48064884587/job/147479838456) Coverage record | [147472720654](https://github.com/buster14a/buster/actions/runs/48064884587/job/147472720654) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 6 (fuzz) (642 s) |
| [48064978564](https://github.com/buster14a/buster/actions/runs/48064978564) | before | success / na | yes | 51.833 | 71 | 724 | 713 | 11 | [147479737998](https://github.com/buster14a/buster/actions/runs/48064978564/job/147479737998) Coverage record | [147473239211](https://github.com/buster14a/buster/actions/runs/48064978564/job/147473239211) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 3 (Clang 23, none, O3) (606 s) |
| [48065405435](https://github.com/buster14a/buster/actions/runs/48065405435) | before | success / na | yes | 50.117 | 57 | 701 | 691 | 10 | [147481124842](https://github.com/buster14a/buster/actions/runs/48065405435/job/147481124842) Coverage record | [147474672100](https://github.com/buster14a/buster/actions/runs/48065405435/job/147474672100) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 1 (Clang 23, none, O3) (600 s) |
| [48066860289](https://github.com/buster14a/buster/actions/runs/48066860289) | before | cancelled / invalidated | yes | 172.550 | 48 | 527 | 518 | 9 | [147484374797](https://github.com/buster14a/buster/actions/runs/48066860289/job/147484374797) Coverage record | [147479033838](https://github.com/buster14a/buster/actions/runs/48066860289/job/147479033838) CI glue fixtures (403 s) |
| [48066861929](https://github.com/buster14a/buster/actions/runs/48066861929) | before | success / na | yes | 51.183 | 55 | 714 | 704 | 10 | [147486324207](https://github.com/buster14a/buster/actions/runs/48066861929/job/147486324207) Coverage record | [147479651470](https://github.com/buster14a/buster/actions/runs/48066861929/job/147479651470) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 10 (Clang 23, none, O3) (611 s) |
| [48067087853](https://github.com/buster14a/buster/actions/runs/48067087853) | before | cancelled / invalidated | yes | 150.700 | 51 | 457 | 450 | 7 | [147484425814](https://github.com/buster14a/buster/actions/runs/48067087853/job/147484425814) Coverage record | [147479827967](https://github.com/buster14a/buster/actions/runs/48067087853/job/147479827967) CI glue fixtures (369 s) |
| [48067494811](https://github.com/buster14a/buster/actions/runs/48067494811) | before | cancelled / invalidated | yes | 88.717 | 63 | 319 | 311 | 8 | [147484415043](https://github.com/buster14a/buster/actions/runs/48067494811/job/147484415043) Coverage record | [147481237519](https://github.com/buster14a/buster/actions/runs/48067494811/job/147481237519) CI glue fixtures (234 s) |
| [48067720487](https://github.com/buster14a/buster/actions/runs/48067720487) | before | success / na | yes | 48.717 | 74 | 739 | 730 | 9 | [147489650403](https://github.com/buster14a/buster/actions/runs/48067720487/job/147489650403) Coverage record | [147482833387](https://github.com/buster14a/buster/actions/runs/48067720487/job/147482833387) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 1 (Clang 23, none, O3) (624 s) |
| [48068105175](https://github.com/buster14a/buster/actions/runs/48068105175) | before | cancelled / invalidated | partial/unknown | 358.250 | 47 | unknown | unknown | unknown | unknown | [147483940204](https://github.com/buster14a/buster/actions/runs/48068105175/job/147483940204) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 8 (Clang 23, none address thread memory, O3) (973 s) |
| [48068105997](https://github.com/buster14a/buster/actions/runs/48068105997) | before | success / merged | yes | 302.650 | 44 | 1042 | 1032 | 10 | [147494230132](https://github.com/buster14a/buster/actions/runs/48068105997/job/147494230132) Coverage record | [147483954332](https://github.com/buster14a/buster/actions/runs/48068105997/job/147483954332) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 23 (Clang 23, none address thread memory, O3) (939 s) |
| [48068110445](https://github.com/buster14a/buster/actions/runs/48068110445) | before | cancelled / invalidated | yes | 355.450 | 55 | 1203 | 1195 | 8 | [147495953041](https://github.com/buster14a/buster/actions/runs/48068110445/job/147495953041) Coverage record | [147484005361](https://github.com/buster14a/buster/actions/runs/48068110445/job/147484005361) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 14 (Clang 23, none address thread memory, O3) (1070 s) |
| [48068113344](https://github.com/buster14a/buster/actions/runs/48068113344) | before | cancelled / invalidated | yes | 335.517 | 46 | 1140 | 1130 | 10 | [147495266239](https://github.com/buster14a/buster/actions/runs/48068113344/job/147495266239) Coverage record | [147483923156](https://github.com/buster14a/buster/actions/runs/48068113344/job/147483923156) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 1 (Clang 23, none address thread memory, O3) (1037 s) |
| [48068118444](https://github.com/buster14a/buster/actions/runs/48068118444) | before | cancelled / invalidated | yes | 355.317 | 41 | 1187 | 1179 | 8 | [147495815179](https://github.com/buster14a/buster/actions/runs/48068118444/job/147495815179) Coverage record | [147483983211](https://github.com/buster14a/buster/actions/runs/48068118444/job/147483983211) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 5 (Clang 23, none address thread memory, O3) (1057 s) |
| [48068122964](https://github.com/buster14a/buster/actions/runs/48068122964) | before | cancelled / invalidated | yes | 363.700 | 43 | 1199 | 1192 | 7 | [147495972246](https://github.com/buster14a/buster/actions/runs/48068122964/job/147495972246) Coverage record | [147484101372](https://github.com/buster14a/buster/actions/runs/48068122964/job/147484101372) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 38 (Clang 23, none address thread memory, O3) (1061 s) |
| [48068898658](https://github.com/buster14a/buster/actions/runs/48068898658) | before | success / na | yes | 48.317 | 62 | 690 | 680 | 10 | [147493273955](https://github.com/buster14a/buster/actions/runs/48068898658/job/147493273955) Coverage record | [147486818519](https://github.com/buster14a/buster/actions/runs/48068898658/job/147486818519) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 4 (Clang 23, none, O3) (588 s) |
| [48068973278](https://github.com/buster14a/buster/actions/runs/48068973278) | before | success / na | yes | 48.683 | 72 | 649 | 637 | 12 | [147493116598](https://github.com/buster14a/buster/actions/runs/48068973278/job/147493116598) Coverage record | [147487211812](https://github.com/buster14a/buster/actions/runs/48068973278/job/147487211812) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (536 s) |
| [48069982873](https://github.com/buster14a/buster/actions/runs/48069982873) | before | cancelled / invalidated | yes | 203.317 | 42 | 589 | 581 | 8 | [147496021620](https://github.com/buster14a/buster/actions/runs/48069982873/job/147496021620) Coverage record | [147490385616](https://github.com/buster14a/buster/actions/runs/48069982873/job/147490385616) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (461 s) |
| [48070926040](https://github.com/buster14a/buster/actions/runs/48070926040) | before | success / na | yes | 48.050 | 54 | 634 | 624 | 10 | [147499808747](https://github.com/buster14a/buster/actions/runs/48070926040/job/147499808747) Coverage record | [147493927893](https://github.com/buster14a/buster/actions/runs/48070926040/job/147493927893) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (526 s) |
| [48071410105](https://github.com/buster14a/buster/actions/runs/48071410105) | before | success / merged | yes | 302.633 | 42 | 1067 | 1058 | 9 | [147506065478](https://github.com/buster14a/buster/actions/runs/48071410105/job/147506065478) Coverage record | [147495582690](https://github.com/buster14a/buster/actions/runs/48071410105/job/147495582690) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 9 (fuzz) (954 s) |
| [48071413017](https://github.com/buster14a/buster/actions/runs/48071413017) | before | success / merged | yes | 356.267 | 43 | 1316 | 1308 | 8 | [147508826083](https://github.com/buster14a/buster/actions/runs/48071413017/job/147508826083) Coverage record | [147495549666](https://github.com/buster14a/buster/actions/runs/48071413017/job/147495549666) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 1 (Clang 23, none address thread memory, O3) (1213 s) |
| [48071417350](https://github.com/buster14a/buster/actions/runs/48071417350) | before | success / merged | yes | 362.683 | 50 | 1260 | 1250 | 10 | [147508188743](https://github.com/buster14a/buster/actions/runs/48071417350/job/147508188743) Coverage record | [147495497343](https://github.com/buster14a/buster/actions/runs/48071417350/job/147495497343) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 13 (Clang 23, none address thread memory, O3) (1157 s) |
| [48071420099](https://github.com/buster14a/buster/actions/runs/48071420099) | before | success / merged | yes | 358.683 | 48 | 1335 | 1326 | 9 | [147508989296](https://github.com/buster14a/buster/actions/runs/48071420099/job/147508989296) Coverage record | [147495524479](https://github.com/buster14a/buster/actions/runs/48071420099/job/147495524479) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 14 (Clang 23, none address thread memory, O3) (1229 s) |
| [48071421902](https://github.com/buster14a/buster/actions/runs/48071421902) | before | success / merged | yes | 380.550 | 53 | 1892 | 1881 | 11 | [147515119756](https://github.com/buster14a/buster/actions/runs/48071421902/job/147515119756) Coverage record | [147495560473](https://github.com/buster14a/buster/actions/runs/48071421902/job/147495560473) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (1789 s) |
| [48072575270](https://github.com/buster14a/buster/actions/runs/48072575270) | before | success / na | yes | 48.500 | 56 | 690 | 678 | 12 | [147506191605](https://github.com/buster14a/buster/actions/runs/48072575270/job/147506191605) Coverage record | [147499718647](https://github.com/buster14a/buster/actions/runs/48072575270/job/147499718647) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (580 s) |
| [48072822315](https://github.com/buster14a/buster/actions/runs/48072822315) | before | cancelled / invalidated | yes | 177.983 | 43 | 548 | 540 | 8 | [147505534998](https://github.com/buster14a/buster/actions/runs/48072822315/job/147505534998) Coverage record | [147500462092](https://github.com/buster14a/buster/actions/runs/48072822315/job/147500462092) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 4 (fuzz) (416 s) |
| [48072887462](https://github.com/buster14a/buster/actions/runs/48072887462) | before | success / na | yes | 49.567 | 85 | 719 | 709 | 10 | [147507631736](https://github.com/buster14a/buster/actions/runs/48072887462/job/147507631736) Coverage record | [147501039613](https://github.com/buster14a/buster/actions/runs/48072887462/job/147501039613) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (594 s) |
| [48075861484](https://github.com/buster14a/buster/actions/runs/48075861484) | before | cancelled / invalidated | yes | 178.250 | 41 | 539 | 528 | 11 | [147516325540](https://github.com/buster14a/buster/actions/runs/48075861484/job/147516325540) Coverage record | [147510577967](https://github.com/buster14a/buster/actions/runs/48075861484/job/147510577967) CI glue fixtures (406 s) |
| [48075996704](https://github.com/buster14a/buster/actions/runs/48075996704) | before | success / na | yes | 51.517 | 63 | 707 | 696 | 11 | [147518787646](https://github.com/buster14a/buster/actions/runs/48075996704/job/147518787646) Coverage record | [147511739366](https://github.com/buster14a/buster/actions/runs/48075996704/job/147511739366) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 7 (Clang 23, none, O3) (605 s) |
| [48077200178](https://github.com/buster14a/buster/actions/runs/48077200178) | before | success / merged | yes | 360.983 | 50 | 1353 | 1343 | 10 | [147530614591](https://github.com/buster14a/buster/actions/runs/48077200178/job/147530614591) Coverage record | [147515811974](https://github.com/buster14a/buster/actions/runs/48077200178/job/147515811974) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 4 (Clang 23, none address thread memory, O3) (1247 s) |
| [48077395379](https://github.com/buster14a/buster/actions/runs/48077395379) | before | success / na | yes | 52.983 | 67 | 756 | 745 | 11 | [147524363825](https://github.com/buster14a/buster/actions/runs/48077395379/job/147524363825) Coverage record | [147516684292](https://github.com/buster14a/buster/actions/runs/48077395379/job/147516684292) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (646 s) |
| [48078283136](https://github.com/buster14a/buster/actions/runs/48078283136) | before | success / merged | yes | 372.750 | 58 | 1341 | 1317 | 24 | [147534452175](https://github.com/buster14a/buster/actions/runs/48078283136/job/147534452175) Coverage record | [147519735850](https://github.com/buster14a/buster/actions/runs/48078283136/job/147519735850) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 16 (Clang 23, none address thread memory, O3) (1218 s) |
| [48082059907](https://github.com/buster14a/buster/actions/runs/48082059907) | before | success / na | yes | 48.100 | 64 | 683 | 673 | 10 | [147540388625](https://github.com/buster14a/buster/actions/runs/48082059907/job/147540388625) Coverage record | [147533300374](https://github.com/buster14a/buster/actions/runs/48082059907/job/147533300374) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 9 (Clang 23, none, O3) (575 s) |
| [48089252944](https://github.com/buster14a/buster/actions/runs/48089252944) | before | success / na | yes | 46.217 | 67 | 697 | 687 | 10 | [147566354048](https://github.com/buster14a/buster/actions/runs/48089252944/job/147566354048) Coverage record | [147558906864](https://github.com/buster14a/buster/actions/runs/48089252944/job/147558906864) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 3 (Clang 23, none, O3) (584 s) |
| [48090929314](https://github.com/buster14a/buster/actions/runs/48090929314) | before | success / merged | yes | 340.133 | 50 | 1925 | 1916 | 9 | [147587405426](https://github.com/buster14a/buster/actions/runs/48090929314/job/147587405426) Coverage record | [147564664786](https://github.com/buster14a/buster/actions/runs/48090929314/job/147564664786) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (1826 s) |
| [48091057817](https://github.com/buster14a/buster/actions/runs/48091057817) | before | success / merged | yes | 362.600 | 41 | 1177 | 1166 | 11 | [147578789728](https://github.com/buster14a/buster/actions/runs/48091057817/job/147578789728) Coverage record | [147565340768](https://github.com/buster14a/buster/actions/runs/48091057817/job/147565340768) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 37 (Clang 23, none address thread memory, O3) (1060 s) |
| [48091127788](https://github.com/buster14a/buster/actions/runs/48091127788) | before | success / merged | partial/unknown | 354.017 | 47 | unknown | unknown | unknown | [147565492663](https://github.com/buster14a/buster/actions/runs/48091127788/job/147565492663) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 11 (Clang 23, none address thread memory, O3) | [147565492663](https://github.com/buster14a/buster/actions/runs/48091127788/job/147565492663) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 11 (Clang 23, none address thread memory, O3) (1065 s) |
| [48091299608](https://github.com/buster14a/buster/actions/runs/48091299608) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48091397148](https://github.com/buster14a/buster/actions/runs/48091397148) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48091657574](https://github.com/buster14a/buster/actions/runs/48091657574) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48094151104](https://github.com/buster14a/buster/actions/runs/48094151104) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48094857097](https://github.com/buster14a/buster/actions/runs/48094857097) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48096161519](https://github.com/buster14a/buster/actions/runs/48096161519) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48098517667](https://github.com/buster14a/buster/actions/runs/48098517667) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48098520510](https://github.com/buster14a/buster/actions/runs/48098520510) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48098954563](https://github.com/buster14a/buster/actions/runs/48098954563) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48100879815](https://github.com/buster14a/buster/actions/runs/48100879815) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48101527604](https://github.com/buster14a/buster/actions/runs/48101527604) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102315277](https://github.com/buster14a/buster/actions/runs/48102315277) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102523965](https://github.com/buster14a/buster/actions/runs/48102523965) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102606488](https://github.com/buster14a/buster/actions/runs/48102606488) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102988488](https://github.com/buster14a/buster/actions/runs/48102988488) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48103585516](https://github.com/buster14a/buster/actions/runs/48103585516) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48103804712](https://github.com/buster14a/buster/actions/runs/48103804712) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48104093893](https://github.com/buster14a/buster/actions/runs/48104093893) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48104892241](https://github.com/buster14a/buster/actions/runs/48104892241) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48105624210](https://github.com/buster14a/buster/actions/runs/48105624210) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106058290](https://github.com/buster14a/buster/actions/runs/48106058290) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106162540](https://github.com/buster14a/buster/actions/runs/48106162540) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48114810582](https://github.com/buster14a/buster/actions/runs/48114810582) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48114906134](https://github.com/buster14a/buster/actions/runs/48114906134) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48114932308](https://github.com/buster14a/buster/actions/runs/48114932308) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48115061074](https://github.com/buster14a/buster/actions/runs/48115061074) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48115298527](https://github.com/buster14a/buster/actions/runs/48115298527) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117839964](https://github.com/buster14a/buster/actions/runs/48117839964) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48119612391](https://github.com/buster14a/buster/actions/runs/48119612391) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48121708302](https://github.com/buster14a/buster/actions/runs/48121708302) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48126524652](https://github.com/buster14a/buster/actions/runs/48126524652) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128835822](https://github.com/buster14a/buster/actions/runs/48128835822) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128838839](https://github.com/buster14a/buster/actions/runs/48128838839) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128978955](https://github.com/buster14a/buster/actions/runs/48128978955) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48129635762](https://github.com/buster14a/buster/actions/runs/48129635762) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48129678516](https://github.com/buster14a/buster/actions/runs/48129678516) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48129834611](https://github.com/buster14a/buster/actions/runs/48129834611) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48131071783](https://github.com/buster14a/buster/actions/runs/48131071783) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48131147249](https://github.com/buster14a/buster/actions/runs/48131147249) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48468096220](https://github.com/buster14a/buster/actions/runs/48468096220) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48469033172](https://github.com/buster14a/buster/actions/runs/48469033172) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48469995491](https://github.com/buster14a/buster/actions/runs/48469995491) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48470943167](https://github.com/buster14a/buster/actions/runs/48470943167) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48471733801](https://github.com/buster14a/buster/actions/runs/48471733801) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48472873943](https://github.com/buster14a/buster/actions/runs/48472873943) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48474196042](https://github.com/buster14a/buster/actions/runs/48474196042) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48475340627](https://github.com/buster14a/buster/actions/runs/48475340627) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48476325263](https://github.com/buster14a/buster/actions/runs/48476325263) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48477203890](https://github.com/buster14a/buster/actions/runs/48477203890) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48478186661](https://github.com/buster14a/buster/actions/runs/48478186661) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48479068450](https://github.com/buster14a/buster/actions/runs/48479068450) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48480283759](https://github.com/buster14a/buster/actions/runs/48480283759) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48481217161](https://github.com/buster14a/buster/actions/runs/48481217161) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48482510772](https://github.com/buster14a/buster/actions/runs/48482510772) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48483653845](https://github.com/buster14a/buster/actions/runs/48483653845) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48484795648](https://github.com/buster14a/buster/actions/runs/48484795648) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48485735518](https://github.com/buster14a/buster/actions/runs/48485735518) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48486878995](https://github.com/buster14a/buster/actions/runs/48486878995) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48487735752](https://github.com/buster14a/buster/actions/runs/48487735752) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48646853116](https://github.com/buster14a/buster/actions/runs/48646853116) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48672041384](https://github.com/buster14a/buster/actions/runs/48672041384) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48686889837](https://github.com/buster14a/buster/actions/runs/48686889837) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48686960799](https://github.com/buster14a/buster/actions/runs/48686960799) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48696122886](https://github.com/buster14a/buster/actions/runs/48696122886) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48875251074](https://github.com/buster14a/buster/actions/runs/48875251074) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48910009570](https://github.com/buster14a/buster/actions/runs/48910009570) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49025876740](https://github.com/buster14a/buster/actions/runs/49025876740) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49048888888](https://github.com/buster14a/buster/actions/runs/49048888888) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49163645599](https://github.com/buster14a/buster/actions/runs/49163645599) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49188940416](https://github.com/buster14a/buster/actions/runs/49188940416) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49239951557](https://github.com/buster14a/buster/actions/runs/49239951557) | after | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49240027287](https://github.com/buster14a/buster/actions/runs/49240027287) | after | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241796933](https://github.com/buster14a/buster/actions/runs/49241796933) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241802539](https://github.com/buster14a/buster/actions/runs/49241802539) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49254985690](https://github.com/buster14a/buster/actions/runs/49254985690) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49262650768](https://github.com/buster14a/buster/actions/runs/49262650768) | after | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49265951826](https://github.com/buster14a/buster/actions/runs/49265951826) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49357883691](https://github.com/buster14a/buster/actions/runs/49357883691) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49359151659](https://github.com/buster14a/buster/actions/runs/49359151659) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49361762686](https://github.com/buster14a/buster/actions/runs/49361762686) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49362854466](https://github.com/buster14a/buster/actions/runs/49362854466) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49364699159](https://github.com/buster14a/buster/actions/runs/49364699159) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49370307927](https://github.com/buster14a/buster/actions/runs/49370307927) | after | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373533021](https://github.com/buster14a/buster/actions/runs/49373533021) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373856868](https://github.com/buster14a/buster/actions/runs/49373856868) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375093556](https://github.com/buster14a/buster/actions/runs/49375093556) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379534560](https://github.com/buster14a/buster/actions/runs/49379534560) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383514762](https://github.com/buster14a/buster/actions/runs/49383514762) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49384635790](https://github.com/buster14a/buster/actions/runs/49384635790) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49385381990](https://github.com/buster14a/buster/actions/runs/49385381990) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49391983478](https://github.com/buster14a/buster/actions/runs/49391983478) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49392061300](https://github.com/buster14a/buster/actions/runs/49392061300) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49393427937](https://github.com/buster14a/buster/actions/runs/49393427937) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49394057609](https://github.com/buster14a/buster/actions/runs/49394057609) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49397802990](https://github.com/buster14a/buster/actions/runs/49397802990) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49399613821](https://github.com/buster14a/buster/actions/runs/49399613821) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49401324190](https://github.com/buster14a/buster/actions/runs/49401324190) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49401954625](https://github.com/buster14a/buster/actions/runs/49401954625) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49402175482](https://github.com/buster14a/buster/actions/runs/49402175482) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49405042398](https://github.com/buster14a/buster/actions/runs/49405042398) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49407008505](https://github.com/buster14a/buster/actions/runs/49407008505) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49409173914](https://github.com/buster14a/buster/actions/runs/49409173914) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49410531488](https://github.com/buster14a/buster/actions/runs/49410531488) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49413339095](https://github.com/buster14a/buster/actions/runs/49413339095) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49415376957](https://github.com/buster14a/buster/actions/runs/49415376957) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49417459425](https://github.com/buster14a/buster/actions/runs/49417459425) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49418948858](https://github.com/buster14a/buster/actions/runs/49418948858) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420382014](https://github.com/buster14a/buster/actions/runs/49420382014) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49421446533](https://github.com/buster14a/buster/actions/runs/49421446533) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49421751073](https://github.com/buster14a/buster/actions/runs/49421751073) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49422023654](https://github.com/buster14a/buster/actions/runs/49422023654) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49422158126](https://github.com/buster14a/buster/actions/runs/49422158126) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49422552448](https://github.com/buster14a/buster/actions/runs/49422552448) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49422917278](https://github.com/buster14a/buster/actions/runs/49422917278) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49423261876](https://github.com/buster14a/buster/actions/runs/49423261876) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49423538041](https://github.com/buster14a/buster/actions/runs/49423538041) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49423727065](https://github.com/buster14a/buster/actions/runs/49423727065) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49424071822](https://github.com/buster14a/buster/actions/runs/49424071822) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49424877489](https://github.com/buster14a/buster/actions/runs/49424877489) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49425756251](https://github.com/buster14a/buster/actions/runs/49425756251) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49426998479](https://github.com/buster14a/buster/actions/runs/49426998479) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49427345827](https://github.com/buster14a/buster/actions/runs/49427345827) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49427723809](https://github.com/buster14a/buster/actions/runs/49427723809) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428056623](https://github.com/buster14a/buster/actions/runs/49428056623) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428393061](https://github.com/buster14a/buster/actions/runs/49428393061) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428527741](https://github.com/buster14a/buster/actions/runs/49428527741) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428737182](https://github.com/buster14a/buster/actions/runs/49428737182) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429073079](https://github.com/buster14a/buster/actions/runs/49429073079) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429165571](https://github.com/buster14a/buster/actions/runs/49429165571) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429466297](https://github.com/buster14a/buster/actions/runs/49429466297) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429809608](https://github.com/buster14a/buster/actions/runs/49429809608) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49430155369](https://github.com/buster14a/buster/actions/runs/49430155369) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49430511559](https://github.com/buster14a/buster/actions/runs/49430511559) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49430715080](https://github.com/buster14a/buster/actions/runs/49430715080) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431023265](https://github.com/buster14a/buster/actions/runs/49431023265) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431315139](https://github.com/buster14a/buster/actions/runs/49431315139) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431350979](https://github.com/buster14a/buster/actions/runs/49431350979) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431678411](https://github.com/buster14a/buster/actions/runs/49431678411) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432012416](https://github.com/buster14a/buster/actions/runs/49432012416) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432392449](https://github.com/buster14a/buster/actions/runs/49432392449) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432751912](https://github.com/buster14a/buster/actions/runs/49432751912) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432878751](https://github.com/buster14a/buster/actions/runs/49432878751) | after | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433083881](https://github.com/buster14a/buster/actions/runs/49433083881) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433417928](https://github.com/buster14a/buster/actions/runs/49433417928) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433734327](https://github.com/buster14a/buster/actions/runs/49433734327) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434053442](https://github.com/buster14a/buster/actions/runs/49434053442) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434401832](https://github.com/buster14a/buster/actions/runs/49434401832) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434736739](https://github.com/buster14a/buster/actions/runs/49434736739) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434806068](https://github.com/buster14a/buster/actions/runs/49434806068) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434817676](https://github.com/buster14a/buster/actions/runs/49434817676) | after | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435123710](https://github.com/buster14a/buster/actions/runs/49435123710) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435153333](https://github.com/buster14a/buster/actions/runs/49435153333) | after | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435481315](https://github.com/buster14a/buster/actions/runs/49435481315) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435834989](https://github.com/buster14a/buster/actions/runs/49435834989) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436234179](https://github.com/buster14a/buster/actions/runs/49436234179) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436638359](https://github.com/buster14a/buster/actions/runs/49436638359) | after | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49437887594](https://github.com/buster14a/buster/actions/runs/49437887594) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439623165](https://github.com/buster14a/buster/actions/runs/49439623165) | after | partial / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439625785](https://github.com/buster14a/buster/actions/runs/49439625785) | after | partial / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47509098676](https://github.com/buster14a/buster/actions/runs/47509098676) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47510878689](https://github.com/buster14a/buster/actions/runs/47510878689) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47524652209](https://github.com/buster14a/buster/actions/runs/47524652209) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47527942277](https://github.com/buster14a/buster/actions/runs/47527942277) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47533427254](https://github.com/buster14a/buster/actions/runs/47533427254) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47536671374](https://github.com/buster14a/buster/actions/runs/47536671374) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47537099675](https://github.com/buster14a/buster/actions/runs/47537099675) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47539424657](https://github.com/buster14a/buster/actions/runs/47539424657) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47539735861](https://github.com/buster14a/buster/actions/runs/47539735861) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47547404744](https://github.com/buster14a/buster/actions/runs/47547404744) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47547864431](https://github.com/buster14a/buster/actions/runs/47547864431) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47552867970](https://github.com/buster14a/buster/actions/runs/47552867970) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47556894192](https://github.com/buster14a/buster/actions/runs/47556894192) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47556974456](https://github.com/buster14a/buster/actions/runs/47556974456) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47561943933](https://github.com/buster14a/buster/actions/runs/47561943933) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563320616](https://github.com/buster14a/buster/actions/runs/47563320616) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563433700](https://github.com/buster14a/buster/actions/runs/47563433700) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47567676126](https://github.com/buster14a/buster/actions/runs/47567676126) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47589674537](https://github.com/buster14a/buster/actions/runs/47589674537) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47591794119](https://github.com/buster14a/buster/actions/runs/47591794119) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47593091724](https://github.com/buster14a/buster/actions/runs/47593091724) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47593645904](https://github.com/buster14a/buster/actions/runs/47593645904) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47598366613](https://github.com/buster14a/buster/actions/runs/47598366613) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47604179416](https://github.com/buster14a/buster/actions/runs/47604179416) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47609227554](https://github.com/buster14a/buster/actions/runs/47609227554) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47609611732](https://github.com/buster14a/buster/actions/runs/47609611732) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47611098350](https://github.com/buster14a/buster/actions/runs/47611098350) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47616037691](https://github.com/buster14a/buster/actions/runs/47616037691) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47616757809](https://github.com/buster14a/buster/actions/runs/47616757809) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47616813079](https://github.com/buster14a/buster/actions/runs/47616813079) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47622856262](https://github.com/buster14a/buster/actions/runs/47622856262) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47624303234](https://github.com/buster14a/buster/actions/runs/47624303234) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47646492720](https://github.com/buster14a/buster/actions/runs/47646492720) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47646611008](https://github.com/buster14a/buster/actions/runs/47646611008) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47650100653](https://github.com/buster14a/buster/actions/runs/47650100653) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47975599470](https://github.com/buster14a/buster/actions/runs/47975599470) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48048412764](https://github.com/buster14a/buster/actions/runs/48048412764) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48053829894](https://github.com/buster14a/buster/actions/runs/48053829894) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48056327861](https://github.com/buster14a/buster/actions/runs/48056327861) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128838464](https://github.com/buster14a/buster/actions/runs/48128838464) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48284576619](https://github.com/buster14a/buster/actions/runs/48284576619) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48284854445](https://github.com/buster14a/buster/actions/runs/48284854445) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48288451792](https://github.com/buster14a/buster/actions/runs/48288451792) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48288889395](https://github.com/buster14a/buster/actions/runs/48288889395) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290104649](https://github.com/buster14a/buster/actions/runs/48290104649) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290138591](https://github.com/buster14a/buster/actions/runs/48290138591) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290322459](https://github.com/buster14a/buster/actions/runs/48290322459) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290860144](https://github.com/buster14a/buster/actions/runs/48290860144) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48291276578](https://github.com/buster14a/buster/actions/runs/48291276578) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48291348966](https://github.com/buster14a/buster/actions/runs/48291348966) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48295273779](https://github.com/buster14a/buster/actions/runs/48295273779) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48301701117](https://github.com/buster14a/buster/actions/runs/48301701117) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48302112039](https://github.com/buster14a/buster/actions/runs/48302112039) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48313194819](https://github.com/buster14a/buster/actions/runs/48313194819) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48370426434](https://github.com/buster14a/buster/actions/runs/48370426434) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48569653690](https://github.com/buster14a/buster/actions/runs/48569653690) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48576131136](https://github.com/buster14a/buster/actions/runs/48576131136) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48581005331](https://github.com/buster14a/buster/actions/runs/48581005331) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48584326469](https://github.com/buster14a/buster/actions/runs/48584326469) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48591171750](https://github.com/buster14a/buster/actions/runs/48591171750) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592645018](https://github.com/buster14a/buster/actions/runs/48592645018) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592965592](https://github.com/buster14a/buster/actions/runs/48592965592) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48594213208](https://github.com/buster14a/buster/actions/runs/48594213208) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595453787](https://github.com/buster14a/buster/actions/runs/48595453787) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595787174](https://github.com/buster14a/buster/actions/runs/48595787174) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48659102221](https://github.com/buster14a/buster/actions/runs/48659102221) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386164](https://github.com/buster14a/buster/actions/runs/49108386164) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769914](https://github.com/buster14a/buster/actions/runs/49112769914) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377723](https://github.com/buster14a/buster/actions/runs/49114377723) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614480](https://github.com/buster14a/buster/actions/runs/49117614480) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131470](https://github.com/buster14a/buster/actions/runs/49153131470) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806319](https://github.com/buster14a/buster/actions/runs/49241806319) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622094](https://github.com/buster14a/buster/actions/runs/49290622094) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315829945](https://github.com/buster14a/buster/actions/runs/49315829945) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49321507468](https://github.com/buster14a/buster/actions/runs/49321507468) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49323179370](https://github.com/buster14a/buster/actions/runs/49323179370) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49324386487](https://github.com/buster14a/buster/actions/runs/49324386487) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49327922012](https://github.com/buster14a/buster/actions/runs/49327922012) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49342206773](https://github.com/buster14a/buster/actions/runs/49342206773) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49344308005](https://github.com/buster14a/buster/actions/runs/49344308005) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47547864394](https://github.com/buster14a/buster/actions/runs/47547864394) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47552867962](https://github.com/buster14a/buster/actions/runs/47552867962) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47553835351](https://github.com/buster14a/buster/actions/runs/47553835351) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47556894225](https://github.com/buster14a/buster/actions/runs/47556894225) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47556974639](https://github.com/buster14a/buster/actions/runs/47556974639) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47559661813](https://github.com/buster14a/buster/actions/runs/47559661813) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47561944120](https://github.com/buster14a/buster/actions/runs/47561944120) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47562585333](https://github.com/buster14a/buster/actions/runs/47562585333) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563320761](https://github.com/buster14a/buster/actions/runs/47563320761) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563433481](https://github.com/buster14a/buster/actions/runs/47563433481) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47567676100](https://github.com/buster14a/buster/actions/runs/47567676100) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47581223214](https://github.com/buster14a/buster/actions/runs/47581223214) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47581868647](https://github.com/buster14a/buster/actions/runs/47581868647) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47589674586](https://github.com/buster14a/buster/actions/runs/47589674586) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47591794130](https://github.com/buster14a/buster/actions/runs/47591794130) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47593091741](https://github.com/buster14a/buster/actions/runs/47593091741) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47593645960](https://github.com/buster14a/buster/actions/runs/47593645960) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47598366573](https://github.com/buster14a/buster/actions/runs/47598366573) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47598861828](https://github.com/buster14a/buster/actions/runs/47598861828) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47600063260](https://github.com/buster14a/buster/actions/runs/47600063260) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47600825583](https://github.com/buster14a/buster/actions/runs/47600825583) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47604179311](https://github.com/buster14a/buster/actions/runs/47604179311) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47609227635](https://github.com/buster14a/buster/actions/runs/47609227635) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47609611739](https://github.com/buster14a/buster/actions/runs/47609611739) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47611098413](https://github.com/buster14a/buster/actions/runs/47611098413) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47616037657](https://github.com/buster14a/buster/actions/runs/47616037657) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47616757783](https://github.com/buster14a/buster/actions/runs/47616757783) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47616812949](https://github.com/buster14a/buster/actions/runs/47616812949) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47622856257](https://github.com/buster14a/buster/actions/runs/47622856257) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47624303224](https://github.com/buster14a/buster/actions/runs/47624303224) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47646492750](https://github.com/buster14a/buster/actions/runs/47646492750) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47646611305](https://github.com/buster14a/buster/actions/runs/47646611305) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47650100592](https://github.com/buster14a/buster/actions/runs/47650100592) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47975599561](https://github.com/buster14a/buster/actions/runs/47975599561) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48048412946](https://github.com/buster14a/buster/actions/runs/48048412946) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48053830022](https://github.com/buster14a/buster/actions/runs/48053830022) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48056328103](https://github.com/buster14a/buster/actions/runs/48056328103) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48067720390](https://github.com/buster14a/buster/actions/runs/48067720390) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48077394936](https://github.com/buster14a/buster/actions/runs/48077394936) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128837990](https://github.com/buster14a/buster/actions/runs/48128837990) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48295273947](https://github.com/buster14a/buster/actions/runs/48295273947) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48301701102](https://github.com/buster14a/buster/actions/runs/48301701102) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48302111850](https://github.com/buster14a/buster/actions/runs/48302111850) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48313194824](https://github.com/buster14a/buster/actions/runs/48313194824) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48347396868](https://github.com/buster14a/buster/actions/runs/48347396868) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48370426898](https://github.com/buster14a/buster/actions/runs/48370426898) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48569654422](https://github.com/buster14a/buster/actions/runs/48569654422) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48576131235](https://github.com/buster14a/buster/actions/runs/48576131235) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48581005216](https://github.com/buster14a/buster/actions/runs/48581005216) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48584327128](https://github.com/buster14a/buster/actions/runs/48584327128) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48591172097](https://github.com/buster14a/buster/actions/runs/48591172097) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592645012](https://github.com/buster14a/buster/actions/runs/48592645012) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592965638](https://github.com/buster14a/buster/actions/runs/48592965638) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48594213362](https://github.com/buster14a/buster/actions/runs/48594213362) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595454022](https://github.com/buster14a/buster/actions/runs/48595454022) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595787185](https://github.com/buster14a/buster/actions/runs/48595787185) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48659102255](https://github.com/buster14a/buster/actions/runs/48659102255) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386218](https://github.com/buster14a/buster/actions/runs/49108386218) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769928](https://github.com/buster14a/buster/actions/runs/49112769928) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377831](https://github.com/buster14a/buster/actions/runs/49114377831) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614477](https://github.com/buster14a/buster/actions/runs/49117614477) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131632](https://github.com/buster14a/buster/actions/runs/49153131632) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806549](https://github.com/buster14a/buster/actions/runs/49241806549) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49245942133](https://github.com/buster14a/buster/actions/runs/49245942133) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49249473526](https://github.com/buster14a/buster/actions/runs/49249473526) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622121](https://github.com/buster14a/buster/actions/runs/49290622121) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830454](https://github.com/buster14a/buster/actions/runs/49315830454) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49321507460](https://github.com/buster14a/buster/actions/runs/49321507460) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49323179496](https://github.com/buster14a/buster/actions/runs/49323179496) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49324386966](https://github.com/buster14a/buster/actions/runs/49324386966) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49327922615](https://github.com/buster14a/buster/actions/runs/49327922615) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49342206926](https://github.com/buster14a/buster/actions/runs/49342206926) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49343159690](https://github.com/buster14a/buster/actions/runs/49343159690) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49344308096](https://github.com/buster14a/buster/actions/runs/49344308096) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353430401](https://github.com/buster14a/buster/actions/runs/49353430401) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49417826183](https://github.com/buster14a/buster/actions/runs/49417826183) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49418369224](https://github.com/buster14a/buster/actions/runs/49418369224) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419943037](https://github.com/buster14a/buster/actions/runs/49419943037) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420237131](https://github.com/buster14a/buster/actions/runs/49420237131) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49427345748](https://github.com/buster14a/buster/actions/runs/49427345748) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44055442669](https://github.com/buster14a/buster/actions/runs/44055442669) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44056302342](https://github.com/buster14a/buster/actions/runs/44056302342) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44057188039](https://github.com/buster14a/buster/actions/runs/44057188039) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44057794010](https://github.com/buster14a/buster/actions/runs/44057794010) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44058961878](https://github.com/buster14a/buster/actions/runs/44058961878) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44132508141](https://github.com/buster14a/buster/actions/runs/44132508141) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44350217314](https://github.com/buster14a/buster/actions/runs/44350217314) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44569743023](https://github.com/buster14a/buster/actions/runs/44569743023) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44772491898](https://github.com/buster14a/buster/actions/runs/44772491898) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44919959279](https://github.com/buster14a/buster/actions/runs/44919959279) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45034222189](https://github.com/buster14a/buster/actions/runs/45034222189) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45035990925](https://github.com/buster14a/buster/actions/runs/45035990925) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45039474762](https://github.com/buster14a/buster/actions/runs/45039474762) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45249148852](https://github.com/buster14a/buster/actions/runs/45249148852) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45466229100](https://github.com/buster14a/buster/actions/runs/45466229100) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45672313603](https://github.com/buster14a/buster/actions/runs/45672313603) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45871403748](https://github.com/buster14a/buster/actions/runs/45871403748) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46043386644](https://github.com/buster14a/buster/actions/runs/46043386644) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46164844273](https://github.com/buster14a/buster/actions/runs/46164844273) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46284250527](https://github.com/buster14a/buster/actions/runs/46284250527) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46408878093](https://github.com/buster14a/buster/actions/runs/46408878093) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46506635992](https://github.com/buster14a/buster/actions/runs/46506635992) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46514593462](https://github.com/buster14a/buster/actions/runs/46514593462) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46518961449](https://github.com/buster14a/buster/actions/runs/46518961449) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46813506297](https://github.com/buster14a/buster/actions/runs/46813506297) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47075613327](https://github.com/buster14a/buster/actions/runs/47075613327) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47375222087](https://github.com/buster14a/buster/actions/runs/47375222087) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47518361948](https://github.com/buster14a/buster/actions/runs/47518361948) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47519016095](https://github.com/buster14a/buster/actions/runs/47519016095) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47522226572](https://github.com/buster14a/buster/actions/runs/47522226572) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47526501781](https://github.com/buster14a/buster/actions/runs/47526501781) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47530371085](https://github.com/buster14a/buster/actions/runs/47530371085) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47531049166](https://github.com/buster14a/buster/actions/runs/47531049166) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47533686425](https://github.com/buster14a/buster/actions/runs/47533686425) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47538795304](https://github.com/buster14a/buster/actions/runs/47538795304) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47538860684](https://github.com/buster14a/buster/actions/runs/47538860684) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47542722507](https://github.com/buster14a/buster/actions/runs/47542722507) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47543854614](https://github.com/buster14a/buster/actions/runs/47543854614) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47673855996](https://github.com/buster14a/buster/actions/runs/47673855996) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47917613159](https://github.com/buster14a/buster/actions/runs/47917613159) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48135552861](https://github.com/buster14a/buster/actions/runs/48135552861) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093285](https://github.com/buster14a/buster/actions/runs/48145093285) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145600082](https://github.com/buster14a/buster/actions/runs/48145600082) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48423313196](https://github.com/buster14a/buster/actions/runs/48423313196) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48683063480](https://github.com/buster14a/buster/actions/runs/48683063480) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48908358184](https://github.com/buster14a/buster/actions/runs/48908358184) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49039563378](https://github.com/buster14a/buster/actions/runs/49039563378) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386187](https://github.com/buster14a/buster/actions/runs/49108386187) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769995](https://github.com/buster14a/buster/actions/runs/49112769995) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377725](https://github.com/buster14a/buster/actions/runs/49114377725) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614526](https://github.com/buster14a/buster/actions/runs/49117614526) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131548](https://github.com/buster14a/buster/actions/runs/49153131548) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49176515937](https://github.com/buster14a/buster/actions/runs/49176515937) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806458](https://github.com/buster14a/buster/actions/runs/49241806458) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439587488](https://github.com/buster14a/buster/actions/runs/49439587488) | after | partial / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439590535](https://github.com/buster14a/buster/actions/runs/49439590535) | after | partial / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43054414256](https://github.com/buster14a/buster/actions/runs/43054414256) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43099066459](https://github.com/buster14a/buster/actions/runs/43099066459) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43398571911](https://github.com/buster14a/buster/actions/runs/43398571911) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43400403552](https://github.com/buster14a/buster/actions/runs/43400403552) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43443376028](https://github.com/buster14a/buster/actions/runs/43443376028) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43443983903](https://github.com/buster14a/buster/actions/runs/43443983903) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43446936841](https://github.com/buster14a/buster/actions/runs/43446936841) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43449655853](https://github.com/buster14a/buster/actions/runs/43449655853) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43519414669](https://github.com/buster14a/buster/actions/runs/43519414669) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43522958674](https://github.com/buster14a/buster/actions/runs/43522958674) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43523132364](https://github.com/buster14a/buster/actions/runs/43523132364) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43525186040](https://github.com/buster14a/buster/actions/runs/43525186040) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43525436991](https://github.com/buster14a/buster/actions/runs/43525436991) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43525618102](https://github.com/buster14a/buster/actions/runs/43525618102) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43548899626](https://github.com/buster14a/buster/actions/runs/43548899626) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43870225020](https://github.com/buster14a/buster/actions/runs/43870225020) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44096579397](https://github.com/buster14a/buster/actions/runs/44096579397) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44096815479](https://github.com/buster14a/buster/actions/runs/44096815479) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44329911330](https://github.com/buster14a/buster/actions/runs/44329911330) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45197962568](https://github.com/buster14a/buster/actions/runs/45197962568) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46326121742](https://github.com/buster14a/buster/actions/runs/46326121742) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46333118362](https://github.com/buster14a/buster/actions/runs/46333118362) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46333320408](https://github.com/buster14a/buster/actions/runs/46333320408) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46452269826](https://github.com/buster14a/buster/actions/runs/46452269826) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46519683984](https://github.com/buster14a/buster/actions/runs/46519683984) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46520459012](https://github.com/buster14a/buster/actions/runs/46520459012) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46522480998](https://github.com/buster14a/buster/actions/runs/46522480998) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46649823296](https://github.com/buster14a/buster/actions/runs/46649823296) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46652362312](https://github.com/buster14a/buster/actions/runs/46652362312) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46654897247](https://github.com/buster14a/buster/actions/runs/46654897247) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46665527708](https://github.com/buster14a/buster/actions/runs/46665527708) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46665680636](https://github.com/buster14a/buster/actions/runs/46665680636) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46677710681](https://github.com/buster14a/buster/actions/runs/46677710681) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46692160381](https://github.com/buster14a/buster/actions/runs/46692160381) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47536671728](https://github.com/buster14a/buster/actions/runs/47536671728) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47537099640](https://github.com/buster14a/buster/actions/runs/47537099640) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47539424638](https://github.com/buster14a/buster/actions/runs/47539424638) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47543835540](https://github.com/buster14a/buster/actions/runs/47543835540) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47559661812](https://github.com/buster14a/buster/actions/runs/47559661812) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47855393849](https://github.com/buster14a/buster/actions/runs/47855393849) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48135553040](https://github.com/buster14a/buster/actions/runs/48135553040) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093454](https://github.com/buster14a/buster/actions/runs/48145093454) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48347396677](https://github.com/buster14a/buster/actions/runs/48347396677) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830180](https://github.com/buster14a/buster/actions/runs/49315830180) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49391549603](https://github.com/buster14a/buster/actions/runs/49391549603) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43454495664](https://github.com/buster14a/buster/actions/runs/43454495664) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48759743141](https://github.com/buster14a/buster/actions/runs/48759743141) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47477586015](https://github.com/buster14a/buster/actions/runs/47477586015) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47501607580](https://github.com/buster14a/buster/actions/runs/47501607580) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47515982378](https://github.com/buster14a/buster/actions/runs/47515982378) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47518008633](https://github.com/buster14a/buster/actions/runs/47518008633) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47526161520](https://github.com/buster14a/buster/actions/runs/47526161520) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47542014573](https://github.com/buster14a/buster/actions/runs/47542014573) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47575815539](https://github.com/buster14a/buster/actions/runs/47575815539) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47580691964](https://github.com/buster14a/buster/actions/runs/47580691964) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47590359922](https://github.com/buster14a/buster/actions/runs/47590359922) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47597328882](https://github.com/buster14a/buster/actions/runs/47597328882) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47605471160](https://github.com/buster14a/buster/actions/runs/47605471160) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47629280025](https://github.com/buster14a/buster/actions/runs/47629280025) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47645181200](https://github.com/buster14a/buster/actions/runs/47645181200) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47657448866](https://github.com/buster14a/buster/actions/runs/47657448866) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47673102051](https://github.com/buster14a/buster/actions/runs/47673102051) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47709455350](https://github.com/buster14a/buster/actions/runs/47709455350) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47715093829](https://github.com/buster14a/buster/actions/runs/47715093829) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47727022922](https://github.com/buster14a/buster/actions/runs/47727022922) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47735781967](https://github.com/buster14a/buster/actions/runs/47735781967) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47747573828](https://github.com/buster14a/buster/actions/runs/47747573828) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47792716813](https://github.com/buster14a/buster/actions/runs/47792716813) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47826423262](https://github.com/buster14a/buster/actions/runs/47826423262) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47861326185](https://github.com/buster14a/buster/actions/runs/47861326185) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47915145800](https://github.com/buster14a/buster/actions/runs/47915145800) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47915745074](https://github.com/buster14a/buster/actions/runs/47915745074) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47916255947](https://github.com/buster14a/buster/actions/runs/47916255947) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47917003865](https://github.com/buster14a/buster/actions/runs/47917003865) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47919427691](https://github.com/buster14a/buster/actions/runs/47919427691) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47930900712](https://github.com/buster14a/buster/actions/runs/47930900712) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47933798495](https://github.com/buster14a/buster/actions/runs/47933798495) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47938328061](https://github.com/buster14a/buster/actions/runs/47938328061) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47982112808](https://github.com/buster14a/buster/actions/runs/47982112808) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47985073678](https://github.com/buster14a/buster/actions/runs/47985073678) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47995819295](https://github.com/buster14a/buster/actions/runs/47995819295) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48002064404](https://github.com/buster14a/buster/actions/runs/48002064404) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48007485053](https://github.com/buster14a/buster/actions/runs/48007485053) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48016843385](https://github.com/buster14a/buster/actions/runs/48016843385) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48053224864](https://github.com/buster14a/buster/actions/runs/48053224864) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48078489117](https://github.com/buster14a/buster/actions/runs/48078489117) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48098196440](https://github.com/buster14a/buster/actions/runs/48098196440) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48756480725](https://github.com/buster14a/buster/actions/runs/48756480725) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48767861131](https://github.com/buster14a/buster/actions/runs/48767861131) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48778184680](https://github.com/buster14a/buster/actions/runs/48778184680) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48823117783](https://github.com/buster14a/buster/actions/runs/48823117783) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48856794147](https://github.com/buster14a/buster/actions/runs/48856794147) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48877618773](https://github.com/buster14a/buster/actions/runs/48877618773) | after | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48907073420](https://github.com/buster14a/buster/actions/runs/48907073420) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48947923151](https://github.com/buster14a/buster/actions/runs/48947923151) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48953615602](https://github.com/buster14a/buster/actions/runs/48953615602) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48961215183](https://github.com/buster14a/buster/actions/runs/48961215183) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48966100271](https://github.com/buster14a/buster/actions/runs/48966100271) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48973233955](https://github.com/buster14a/buster/actions/runs/48973233955) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48991882230](https://github.com/buster14a/buster/actions/runs/48991882230) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49006926339](https://github.com/buster14a/buster/actions/runs/49006926339) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49019432801](https://github.com/buster14a/buster/actions/runs/49019432801) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49038715315](https://github.com/buster14a/buster/actions/runs/49038715315) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49073946646](https://github.com/buster14a/buster/actions/runs/49073946646) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49078588990](https://github.com/buster14a/buster/actions/runs/49078588990) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49084471817](https://github.com/buster14a/buster/actions/runs/49084471817) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49090512163](https://github.com/buster14a/buster/actions/runs/49090512163) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49095540120](https://github.com/buster14a/buster/actions/runs/49095540120) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386185](https://github.com/buster14a/buster/actions/runs/49108386185) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769953](https://github.com/buster14a/buster/actions/runs/49112769953) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377790](https://github.com/buster14a/buster/actions/runs/49114377790) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614529](https://github.com/buster14a/buster/actions/runs/49117614529) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49120770377](https://github.com/buster14a/buster/actions/runs/49120770377) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49140153576](https://github.com/buster14a/buster/actions/runs/49140153576) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131579](https://github.com/buster14a/buster/actions/runs/49153131579) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153151622](https://github.com/buster14a/buster/actions/runs/49153151622) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49175476914](https://github.com/buster14a/buster/actions/runs/49175476914) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49220519808](https://github.com/buster14a/buster/actions/runs/49220519808) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49231669888](https://github.com/buster14a/buster/actions/runs/49231669888) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806366](https://github.com/buster14a/buster/actions/runs/49241806366) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49245347935](https://github.com/buster14a/buster/actions/runs/49245347935) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49254600992](https://github.com/buster14a/buster/actions/runs/49254600992) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49267293745](https://github.com/buster14a/buster/actions/runs/49267293745) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622045](https://github.com/buster14a/buster/actions/runs/49290622045) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49322352523](https://github.com/buster14a/buster/actions/runs/49322352523) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49366553170](https://github.com/buster14a/buster/actions/runs/49366553170) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49397049983](https://github.com/buster14a/buster/actions/runs/49397049983) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [42476815746](https://github.com/buster14a/buster/actions/runs/42476815746) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [42480834192](https://github.com/buster14a/buster/actions/runs/42480834192) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48153100676](https://github.com/buster14a/buster/actions/runs/48153100676) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49330582899](https://github.com/buster14a/buster/actions/runs/49330582899) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48095203262](https://github.com/buster14a/buster/actions/runs/48095203262) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48095313135](https://github.com/buster14a/buster/actions/runs/48095313135) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48095802308](https://github.com/buster14a/buster/actions/runs/48095802308) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48096206151](https://github.com/buster14a/buster/actions/runs/48096206151) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48096253365](https://github.com/buster14a/buster/actions/runs/48096253365) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48097539451](https://github.com/buster14a/buster/actions/runs/48097539451) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48098530040](https://github.com/buster14a/buster/actions/runs/48098530040) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48098974336](https://github.com/buster14a/buster/actions/runs/48098974336) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48100890778](https://github.com/buster14a/buster/actions/runs/48100890778) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102302649](https://github.com/buster14a/buster/actions/runs/48102302649) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48103088406](https://github.com/buster14a/buster/actions/runs/48103088406) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48104062638](https://github.com/buster14a/buster/actions/runs/48104062638) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48104887760](https://github.com/buster14a/buster/actions/runs/48104887760) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48105319815](https://github.com/buster14a/buster/actions/runs/48105319815) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48105365573](https://github.com/buster14a/buster/actions/runs/48105365573) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48105679996](https://github.com/buster14a/buster/actions/runs/48105679996) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106064319](https://github.com/buster14a/buster/actions/runs/48106064319) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106480975](https://github.com/buster14a/buster/actions/runs/48106480975) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106530039](https://github.com/buster14a/buster/actions/runs/48106530039) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106788725](https://github.com/buster14a/buster/actions/runs/48106788725) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48107712785](https://github.com/buster14a/buster/actions/runs/48107712785) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48107964457](https://github.com/buster14a/buster/actions/runs/48107964457) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48109201875](https://github.com/buster14a/buster/actions/runs/48109201875) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48110832291](https://github.com/buster14a/buster/actions/runs/48110832291) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117102262](https://github.com/buster14a/buster/actions/runs/48117102262) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117211424](https://github.com/buster14a/buster/actions/runs/48117211424) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117286022](https://github.com/buster14a/buster/actions/runs/48117286022) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117358745](https://github.com/buster14a/buster/actions/runs/48117358745) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117465140](https://github.com/buster14a/buster/actions/runs/48117465140) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48120235521](https://github.com/buster14a/buster/actions/runs/48120235521) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48121361948](https://github.com/buster14a/buster/actions/runs/48121361948) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48124983674](https://github.com/buster14a/buster/actions/runs/48124983674) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128846294](https://github.com/buster14a/buster/actions/runs/48128846294) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48131066578](https://github.com/buster14a/buster/actions/runs/48131066578) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48131137581](https://github.com/buster14a/buster/actions/runs/48131137581) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48131330039](https://github.com/buster14a/buster/actions/runs/48131330039) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48131873287](https://github.com/buster14a/buster/actions/runs/48131873287) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48132137038](https://github.com/buster14a/buster/actions/runs/48132137038) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48132138924](https://github.com/buster14a/buster/actions/runs/48132138924) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48134003461](https://github.com/buster14a/buster/actions/runs/48134003461) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49425349452](https://github.com/buster14a/buster/actions/runs/49425349452) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49425408234](https://github.com/buster14a/buster/actions/runs/49425408234) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49425747245](https://github.com/buster14a/buster/actions/runs/49425747245) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428520435](https://github.com/buster14a/buster/actions/runs/49428520435) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428888189](https://github.com/buster14a/buster/actions/runs/49428888189) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429016645](https://github.com/buster14a/buster/actions/runs/49429016645) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429076899](https://github.com/buster14a/buster/actions/runs/49429076899) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429252882](https://github.com/buster14a/buster/actions/runs/49429252882) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429601593](https://github.com/buster14a/buster/actions/runs/49429601593) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429999458](https://github.com/buster14a/buster/actions/runs/49429999458) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49430312070](https://github.com/buster14a/buster/actions/runs/49430312070) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49430833923](https://github.com/buster14a/buster/actions/runs/49430833923) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49430927692](https://github.com/buster14a/buster/actions/runs/49430927692) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431307430](https://github.com/buster14a/buster/actions/runs/49431307430) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431428556](https://github.com/buster14a/buster/actions/runs/49431428556) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431744344](https://github.com/buster14a/buster/actions/runs/49431744344) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431759806](https://github.com/buster14a/buster/actions/runs/49431759806) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431803152](https://github.com/buster14a/buster/actions/runs/49431803152) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431986591](https://github.com/buster14a/buster/actions/runs/49431986591) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432167076](https://github.com/buster14a/buster/actions/runs/49432167076) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432870941](https://github.com/buster14a/buster/actions/runs/49432870941) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433050876](https://github.com/buster14a/buster/actions/runs/49433050876) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433273952](https://github.com/buster14a/buster/actions/runs/49433273952) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433963087](https://github.com/buster14a/buster/actions/runs/49433963087) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433993906](https://github.com/buster14a/buster/actions/runs/49433993906) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434383853](https://github.com/buster14a/buster/actions/runs/49434383853) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434814322](https://github.com/buster14a/buster/actions/runs/49434814322) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435153298](https://github.com/buster14a/buster/actions/runs/49435153298) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435303880](https://github.com/buster14a/buster/actions/runs/49435303880) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435644670](https://github.com/buster14a/buster/actions/runs/49435644670) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435884382](https://github.com/buster14a/buster/actions/runs/49435884382) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436009130](https://github.com/buster14a/buster/actions/runs/49436009130) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436420332](https://github.com/buster14a/buster/actions/runs/49436420332) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436592370](https://github.com/buster14a/buster/actions/runs/49436592370) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436646873](https://github.com/buster14a/buster/actions/runs/49436646873) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436885491](https://github.com/buster14a/buster/actions/runs/49436885491) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49437456663](https://github.com/buster14a/buster/actions/runs/49437456663) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49437846102](https://github.com/buster14a/buster/actions/runs/49437846102) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49438365888](https://github.com/buster14a/buster/actions/runs/49438365888) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49438995261](https://github.com/buster14a/buster/actions/runs/49438995261) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47944380894](https://github.com/buster14a/buster/actions/runs/47944380894) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47946026270](https://github.com/buster14a/buster/actions/runs/47946026270) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47958400456](https://github.com/buster14a/buster/actions/runs/47958400456) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47973454574](https://github.com/buster14a/buster/actions/runs/47973454574) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47975599600](https://github.com/buster14a/buster/actions/runs/47975599600) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48039913008](https://github.com/buster14a/buster/actions/runs/48039913008) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48043187347](https://github.com/buster14a/buster/actions/runs/48043187347) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48047694674](https://github.com/buster14a/buster/actions/runs/48047694674) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48048412767](https://github.com/buster14a/buster/actions/runs/48048412767) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48049834628](https://github.com/buster14a/buster/actions/runs/48049834628) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48050497073](https://github.com/buster14a/buster/actions/runs/48050497073) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48053595823](https://github.com/buster14a/buster/actions/runs/48053595823) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48053830008](https://github.com/buster14a/buster/actions/runs/48053830008) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48056327934](https://github.com/buster14a/buster/actions/runs/48056327934) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48057639036](https://github.com/buster14a/buster/actions/runs/48057639036) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48066860838](https://github.com/buster14a/buster/actions/runs/48066860838) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48070927998](https://github.com/buster14a/buster/actions/runs/48070927998) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48075996534](https://github.com/buster14a/buster/actions/runs/48075996534) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48082059713](https://github.com/buster14a/buster/actions/runs/48082059713) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48101527430](https://github.com/buster14a/buster/actions/runs/48101527430) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102523624](https://github.com/buster14a/buster/actions/runs/48102523624) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102605879](https://github.com/buster14a/buster/actions/runs/48102605879) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48102987844](https://github.com/buster14a/buster/actions/runs/48102987844) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48103804691](https://github.com/buster14a/buster/actions/runs/48103804691) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48104093006](https://github.com/buster14a/buster/actions/runs/48104093006) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48105623783](https://github.com/buster14a/buster/actions/runs/48105623783) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48106162234](https://github.com/buster14a/buster/actions/runs/48106162234) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48114810015](https://github.com/buster14a/buster/actions/runs/48114810015) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48114905689](https://github.com/buster14a/buster/actions/runs/48114905689) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48114932021](https://github.com/buster14a/buster/actions/runs/48114932021) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48115060826](https://github.com/buster14a/buster/actions/runs/48115060826) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48115298469](https://github.com/buster14a/buster/actions/runs/48115298469) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48115330037](https://github.com/buster14a/buster/actions/runs/48115330037) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48117839482](https://github.com/buster14a/buster/actions/runs/48117839482) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48119612075](https://github.com/buster14a/buster/actions/runs/48119612075) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48126524308](https://github.com/buster14a/buster/actions/runs/48126524308) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128835438](https://github.com/buster14a/buster/actions/runs/48128835438) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48128838063](https://github.com/buster14a/buster/actions/runs/48128838063) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48129635199](https://github.com/buster14a/buster/actions/runs/48129635199) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48129834247](https://github.com/buster14a/buster/actions/runs/48129834247) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49026014620](https://github.com/buster14a/buster/actions/runs/49026014620) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49033013672](https://github.com/buster14a/buster/actions/runs/49033013672) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386295](https://github.com/buster14a/buster/actions/runs/49108386295) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769958](https://github.com/buster14a/buster/actions/runs/49112769958) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377833](https://github.com/buster14a/buster/actions/runs/49114377833) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614487](https://github.com/buster14a/buster/actions/runs/49117614487) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49130817453](https://github.com/buster14a/buster/actions/runs/49130817453) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131578](https://github.com/buster14a/buster/actions/runs/49153131578) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49159303409](https://github.com/buster14a/buster/actions/runs/49159303409) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806446](https://github.com/buster14a/buster/actions/runs/49241806446) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49254963762](https://github.com/buster14a/buster/actions/runs/49254963762) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49260485425](https://github.com/buster14a/buster/actions/runs/49260485425) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49262257907](https://github.com/buster14a/buster/actions/runs/49262257907) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49268832725](https://github.com/buster14a/buster/actions/runs/49268832725) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49269994679](https://github.com/buster14a/buster/actions/runs/49269994679) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49272494606](https://github.com/buster14a/buster/actions/runs/49272494606) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49274660449](https://github.com/buster14a/buster/actions/runs/49274660449) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49279133929](https://github.com/buster14a/buster/actions/runs/49279133929) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49285051300](https://github.com/buster14a/buster/actions/runs/49285051300) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622198](https://github.com/buster14a/buster/actions/runs/49290622198) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49296953282](https://github.com/buster14a/buster/actions/runs/49296953282) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830366](https://github.com/buster14a/buster/actions/runs/49315830366) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49321507462](https://github.com/buster14a/buster/actions/runs/49321507462) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49323179703](https://github.com/buster14a/buster/actions/runs/49323179703) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49324386732](https://github.com/buster14a/buster/actions/runs/49324386732) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49327922599](https://github.com/buster14a/buster/actions/runs/49327922599) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49342207116](https://github.com/buster14a/buster/actions/runs/49342207116) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49343159477](https://github.com/buster14a/buster/actions/runs/49343159477) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49344308216](https://github.com/buster14a/buster/actions/runs/49344308216) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353430339](https://github.com/buster14a/buster/actions/runs/49353430339) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49390242360](https://github.com/buster14a/buster/actions/runs/49390242360) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49395977429](https://github.com/buster14a/buster/actions/runs/49395977429) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49398520311](https://github.com/buster14a/buster/actions/runs/49398520311) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419750413](https://github.com/buster14a/buster/actions/runs/49419750413) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419943107](https://github.com/buster14a/buster/actions/runs/49419943107) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420237071](https://github.com/buster14a/buster/actions/runs/49420237071) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420381338](https://github.com/buster14a/buster/actions/runs/49420381338) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49424876940](https://github.com/buster14a/buster/actions/runs/49424876940) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436233195](https://github.com/buster14a/buster/actions/runs/49436233195) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49437887339](https://github.com/buster14a/buster/actions/runs/49437887339) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45366675418](https://github.com/buster14a/buster/actions/runs/45366675418) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45367110431](https://github.com/buster14a/buster/actions/runs/45367110431) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45373015092](https://github.com/buster14a/buster/actions/runs/45373015092) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45374477187](https://github.com/buster14a/buster/actions/runs/45374477187) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45381038293](https://github.com/buster14a/buster/actions/runs/45381038293) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45381800493](https://github.com/buster14a/buster/actions/runs/45381800493) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45403049855](https://github.com/buster14a/buster/actions/runs/45403049855) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45405014616](https://github.com/buster14a/buster/actions/runs/45405014616) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45453541338](https://github.com/buster14a/buster/actions/runs/45453541338) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46333118368](https://github.com/buster14a/buster/actions/runs/46333118368) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46333320339](https://github.com/buster14a/buster/actions/runs/46333320339) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46342152939](https://github.com/buster14a/buster/actions/runs/46342152939) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46515309056](https://github.com/buster14a/buster/actions/runs/46515309056) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46515434697](https://github.com/buster14a/buster/actions/runs/46515434697) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46517226608](https://github.com/buster14a/buster/actions/runs/46517226608) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46649478763](https://github.com/buster14a/buster/actions/runs/46649478763) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46652361118](https://github.com/buster14a/buster/actions/runs/46652361118) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46654897135](https://github.com/buster14a/buster/actions/runs/46654897135) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46656932957](https://github.com/buster14a/buster/actions/runs/46656932957) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46665527697](https://github.com/buster14a/buster/actions/runs/46665527697) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46665680279](https://github.com/buster14a/buster/actions/runs/46665680279) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46677710721](https://github.com/buster14a/buster/actions/runs/46677710721) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46952335006](https://github.com/buster14a/buster/actions/runs/46952335006) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46952768925](https://github.com/buster14a/buster/actions/runs/46952768925) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46955404116](https://github.com/buster14a/buster/actions/runs/46955404116) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46959399088](https://github.com/buster14a/buster/actions/runs/46959399088) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47509097058](https://github.com/buster14a/buster/actions/runs/47509097058) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47524652292](https://github.com/buster14a/buster/actions/runs/47524652292) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47527942176](https://github.com/buster14a/buster/actions/runs/47527942176) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47536671446](https://github.com/buster14a/buster/actions/runs/47536671446) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47537099715](https://github.com/buster14a/buster/actions/runs/47537099715) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47539424652](https://github.com/buster14a/buster/actions/runs/47539424652) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47552867930](https://github.com/buster14a/buster/actions/runs/47552867930) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47553835227](https://github.com/buster14a/buster/actions/runs/47553835227) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47556974461](https://github.com/buster14a/buster/actions/runs/47556974461) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47561943958](https://github.com/buster14a/buster/actions/runs/47561943958) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47562585232](https://github.com/buster14a/buster/actions/runs/47562585232) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563320681](https://github.com/buster14a/buster/actions/runs/47563320681) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563433489](https://github.com/buster14a/buster/actions/runs/47563433489) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47567676127](https://github.com/buster14a/buster/actions/runs/47567676127) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48135552697](https://github.com/buster14a/buster/actions/runs/48135552697) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093183](https://github.com/buster14a/buster/actions/runs/48145093183) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48147015600](https://github.com/buster14a/buster/actions/runs/48147015600) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48148016599](https://github.com/buster14a/buster/actions/runs/48148016599) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48344358670](https://github.com/buster14a/buster/actions/runs/48344358670) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386199](https://github.com/buster14a/buster/actions/runs/49108386199) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769937](https://github.com/buster14a/buster/actions/runs/49112769937) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377762](https://github.com/buster14a/buster/actions/runs/49114377762) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614509](https://github.com/buster14a/buster/actions/runs/49117614509) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131563](https://github.com/buster14a/buster/actions/runs/49153131563) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806464](https://github.com/buster14a/buster/actions/runs/49241806464) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622089](https://github.com/buster14a/buster/actions/runs/49290622089) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49296953289](https://github.com/buster14a/buster/actions/runs/49296953289) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315829899](https://github.com/buster14a/buster/actions/runs/49315829899) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49343159395](https://github.com/buster14a/buster/actions/runs/49343159395) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353430396](https://github.com/buster14a/buster/actions/runs/49353430396) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419942808](https://github.com/buster14a/buster/actions/runs/49419942808) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420236987](https://github.com/buster14a/buster/actions/runs/49420236987) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |

## Collection limits and existing backlog reporting

The collector's raw API responses and normalized facts preserve the sampled run links, attempts, cohorts and incomplete reads. A missing/expired/unreadable page or log is unknown, never a successful zero. The report reader refuses malformed, duplicate or over-capacity facts instead of silently truncating.

- 9700x.yml/pull\_request/before: Sample: latest 40 of 2500 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- 9700x.yml/pull\_request/after: Sample: latest 40 of 883 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/before: Sample: latest 40 of 1853 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/after: Sample: latest 40 of 455 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/before: Sample: latest 40 of 2108 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/after: Sample: latest 40 of 87 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/before: Sample: latest 11 of 11 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/push/before: Sample: latest 40 of 1628 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- 9700x.yml/push/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- build.yml/all/before: Sample: latest 40 of 384 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- build.yml/all/after: Sample: latest 40 of 59 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- build-pgo.yml/all/before: Sample: latest 40 of 192 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- build-pgo.yml/all/after: Sample: latest 40 of 45 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- selfhost.yml/all/before: Sample: latest 40 of 812 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- selfhost.yml/all/after: Sample: latest 40 of 182 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- publish-hosted-inputs.yml/all/before: Sample: latest 2 of 2 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- publish-hosted-inputs.yml/all/after: Sample: latest 2 of 2 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/before: Sample: latest 0 of 0 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- nightly-backfill.yml/all/before: Sample: latest 40 of 388 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- nightly-backfill.yml/all/after: Sample: latest 40 of 63 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- ci-timings.yml/all/before: Sample: latest 40 of 83 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- ci-timings.yml/all/after: Sample: latest 16 of 16 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- vector-claim-race.yml/all/before: Sample: latest 40 of 95 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- vector-claim-race.yml/all/after: Sample: latest 18 of 18 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- hosted-inputs-drill.yml/all/before: Sample: latest 40 of 48 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- hosted-inputs-drill.yml/all/after: Sample: latest 5 of 5 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- hotfix.yml/all/before: Sample: latest 1 of 1 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- hotfix.yml/all/after: Sample: latest 1 of 1 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- rerun.yml/all/before: Sample: latest 40 of 2500 runs returned, limit 40, created filter - to 2026-12-08T18:49:59Z; jobs and attempts have their own completeness flags.
- rerun.yml/all/after: Sample: latest 40 of 1424 runs returned, limit 40, created filter 2026-12-08T18:50:00Z to -; jobs and attempts have their own completeness flags.
- job-121171101773-log: API response unavailable after bounded collection; observation is incomplete.
- job-121630301793-log: API response unavailable after bounded collection; observation is incomplete.
- job-122215379641-log: API response unavailable after bounded collection; observation is incomplete.
- job-122869172723-log: API response unavailable after bounded collection; observation is incomplete.
- job-123522529657-log: API response unavailable after bounded collection; observation is incomplete.
- job-123512345917-log: API response unavailable after bounded collection; observation is incomplete.
- job-123512346739-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115608250-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115608150-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115608311-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115608323-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115608392-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115609389-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115613294-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115640614-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115662195-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115717427-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115754218-log: API response unavailable after bounded collection; observation is incomplete.
- job-124115826184-log: API response unavailable after bounded collection; observation is incomplete.
- job-124553975612-log: API response unavailable after bounded collection; observation is incomplete.
- job-124553975616-log: API response unavailable after bounded collection; observation is incomplete.
- job-124553975617-log: API response unavailable after bounded collection; observation is incomplete.
- job-124553975618-log: API response unavailable after bounded collection; observation is incomplete.
- job-124553975685-log: API response unavailable after bounded collection; observation is incomplete.
- branch-48063326295: API response unavailable after bounded collection; observation is incomplete.
- branch-48064728344: API response unavailable after bounded collection; observation is incomplete.
- branch-48064787431: API response unavailable after bounded collection; observation is incomplete.
- branch-48064884587: API response unavailable after bounded collection; observation is incomplete.
- branch-48066860289: API response unavailable after bounded collection; observation is incomplete.
- branch-48067087853: API response unavailable after bounded collection; observation is incomplete.
- branch-48067494811: API response unavailable after bounded collection; observation is incomplete.
- branch-48068105175: API response unavailable after bounded collection; observation is incomplete.
- jobs-48068105175-2-1: API response unavailable after bounded collection; observation is incomplete.
- 48068105175/2: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- branch-48068110445: API response unavailable after bounded collection; observation is incomplete.
- branch-48068113344: API response unavailable after bounded collection; observation is incomplete.
- branch-48068118444: API response unavailable after bounded collection; observation is incomplete.
- branch-48068122964: API response unavailable after bounded collection; observation is incomplete.
- branch-48069982873: API response unavailable after bounded collection; observation is incomplete.
- branch-48072822315: API response unavailable after bounded collection; observation is incomplete.
- branch-48075861484: API response unavailable after bounded collection; observation is incomplete.
- jobs-48091127788-1-2: Collection request/time budget exhausted; observation is incomplete.
- 48091127788/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48091299608: Collection request/time budget exhausted; observation is incomplete.
- jobs-48091299608-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48091299608/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48091397148: Collection request/time budget exhausted; observation is incomplete.
- jobs-48091397148-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48091397148/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48091657574: Collection request/time budget exhausted; observation is incomplete.
- jobs-48091657574-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48091657574/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48094151104: Collection request/time budget exhausted; observation is incomplete.
- jobs-48094151104-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48094151104/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48094857097: Collection request/time budget exhausted; observation is incomplete.
- jobs-48094857097-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48094857097/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48096161519-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48096161519/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48098517667-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48098517667/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48098520510: Collection request/time budget exhausted; observation is incomplete.
- jobs-48098520510-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48098520510/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48098954563-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48098954563/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48100879815: Collection request/time budget exhausted; observation is incomplete.
- jobs-48100879815-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48100879815/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48101527604-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48101527604/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48102315277: Collection request/time budget exhausted; observation is incomplete.
- jobs-48102315277-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48102315277/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48102523965-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48102523965/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48102606488-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48102606488/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48102988488-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48102988488/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48103585516-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48103585516/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48103804712-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48103804712/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48104093893-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48104093893/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48104892241: Collection request/time budget exhausted; observation is incomplete.
- jobs-48104892241-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48104892241/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48105624210-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48105624210/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48106058290: Collection request/time budget exhausted; observation is incomplete.
- jobs-48106058290-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48106058290/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48106162540-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48106162540/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48114810582-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48114810582/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48114906134-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48114906134/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48114932308-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48114932308/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48115061074-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48115061074/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48115298527-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48115298527/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48117839964-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48117839964/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48119612391-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48119612391/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48121708302: Collection request/time budget exhausted; observation is incomplete.
- jobs-48121708302-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48121708302/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48126524652-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48126524652/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48128835822-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48128835822/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48128838839-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48128838839/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48128978955-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48128978955/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48129635762-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48129635762/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48129678516-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48129678516/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48129834611-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48129834611/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48131071783: Collection request/time budget exhausted; observation is incomplete.
- jobs-48131071783-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48131071783/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-48131147249: Collection request/time budget exhausted; observation is incomplete.
- jobs-48131147249-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48131147249/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48468096220-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48468096220/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48469033172-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48469033172/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48469995491-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48469995491/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48470943167-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48470943167/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48471733801-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48471733801/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48472873943-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48472873943/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48474196042-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48474196042/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48475340627-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48475340627/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48476325263-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48476325263/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48477203890-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48477203890/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48478186661-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48478186661/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48479068450-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48479068450/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48480283759-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48480283759/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48481217161-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48481217161/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48482510772-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48482510772/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48483653845-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48483653845/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48484795648-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48484795648/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48485735518-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48485735518/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48486878995-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48486878995/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48487735752-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48487735752/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48646853116-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48646853116/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48672041384-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48672041384/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48686889837-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48686889837/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48686960799-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48686960799/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48696122886-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48696122886/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48875251074-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48875251074/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48910009570-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48910009570/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49025876740-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49025876740/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49048888888-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49048888888/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49163645599-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49163645599/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49188940416-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49188940416/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49239951557-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49239951557/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49240027287-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49240027287/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49241796933-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49241796933/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49241802539-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49241802539/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49254985690-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49254985690/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49262650768-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49262650768/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49265951826-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49265951826/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49357883691: Collection request/time budget exhausted; observation is incomplete.
- jobs-49357883691-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49357883691/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49359151659: Collection request/time budget exhausted; observation is incomplete.
- jobs-49359151659-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49359151659/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49361762686: Collection request/time budget exhausted; observation is incomplete.
- jobs-49361762686-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49361762686/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49362854466: Collection request/time budget exhausted; observation is incomplete.
- jobs-49362854466-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49362854466/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49364699159: Collection request/time budget exhausted; observation is incomplete.
- jobs-49364699159-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49364699159/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49370307927: Collection request/time budget exhausted; observation is incomplete.
- jobs-49370307927-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49370307927/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49373533021: Collection request/time budget exhausted; observation is incomplete.
- jobs-49373533021-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49373533021/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49373856868: Collection request/time budget exhausted; observation is incomplete.
- jobs-49373856868-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49373856868/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49375093556: Collection request/time budget exhausted; observation is incomplete.
- jobs-49375093556-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49375093556/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49379534560: Collection request/time budget exhausted; observation is incomplete.
- jobs-49379534560-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49379534560/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49383514762: Collection request/time budget exhausted; observation is incomplete.
- jobs-49383514762-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49383514762/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49384635790: Collection request/time budget exhausted; observation is incomplete.
- jobs-49384635790-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49384635790/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49385381990: Collection request/time budget exhausted; observation is incomplete.
- jobs-49385381990-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49385381990/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49391983478: Collection request/time budget exhausted; observation is incomplete.
- jobs-49391983478-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49391983478/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49392061300: Collection request/time budget exhausted; observation is incomplete.
- jobs-49392061300-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49392061300/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49393427937: Collection request/time budget exhausted; observation is incomplete.
- jobs-49393427937-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49393427937/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49394057609: Collection request/time budget exhausted; observation is incomplete.
- jobs-49394057609-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49394057609/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49397802990-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49397802990/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49399613821: Collection request/time budget exhausted; observation is incomplete.
- jobs-49399613821-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49399613821/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49401324190: Collection request/time budget exhausted; observation is incomplete.
- jobs-49401324190-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49401324190/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49401954625: Collection request/time budget exhausted; observation is incomplete.
- jobs-49401954625-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49401954625/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49402175482: Collection request/time budget exhausted; observation is incomplete.
- jobs-49402175482-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49402175482/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49405042398: Collection request/time budget exhausted; observation is incomplete.
- jobs-49405042398-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49405042398/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49407008505: Collection request/time budget exhausted; observation is incomplete.
- jobs-49407008505-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49407008505/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49409173914: Collection request/time budget exhausted; observation is incomplete.
- jobs-49409173914-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49409173914/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49410531488: Collection request/time budget exhausted; observation is incomplete.
- jobs-49410531488-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49410531488/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49413339095: Collection request/time budget exhausted; observation is incomplete.
- jobs-49413339095-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49413339095/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49415376957: Collection request/time budget exhausted; observation is incomplete.
- jobs-49415376957-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49415376957/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49417459425: Collection request/time budget exhausted; observation is incomplete.
- jobs-49417459425-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49417459425/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49418948858: Collection request/time budget exhausted; observation is incomplete.
- jobs-49418948858-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49418948858/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49420382014-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49420382014/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49421446533: Collection request/time budget exhausted; observation is incomplete.
- jobs-49421446533-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49421446533/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49421751073-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49421751073/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49422023654-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49422023654/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49422158126-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49422158126/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49422552448-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49422552448/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49422917278-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49422917278/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49423261876-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49423261876/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49423538041-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49423538041/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49423727065-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49423727065/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49424071822-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49424071822/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49424877489-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49424877489/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49425756251: Collection request/time budget exhausted; observation is incomplete.
- jobs-49425756251-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49425756251/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49426998479-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49426998479/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49427345827-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49427345827/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49427723809-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49427723809/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49428056623-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49428056623/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49428393061-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49428393061/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49428527741: Collection request/time budget exhausted; observation is incomplete.
- jobs-49428527741-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49428527741/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49428737182-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49428737182/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49429073079: Collection request/time budget exhausted; observation is incomplete.
- jobs-49429073079-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49429073079/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49429165571-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49429165571/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49429466297-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49429466297/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49429809608-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49429809608/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49430155369-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49430155369/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49430511559-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49430511559/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49430715080-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49430715080/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49431023265-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49431023265/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49431315139: Collection request/time budget exhausted; observation is incomplete.
- jobs-49431315139-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49431315139/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49431350979-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49431350979/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49431678411-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49431678411/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49432012416-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49432012416/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49432392449-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49432392449/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49432751912-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49432751912/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49432878751: Collection request/time budget exhausted; observation is incomplete.
- jobs-49432878751-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49432878751/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49433083881-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49433083881/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49433417928-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49433417928/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49433734327-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49433734327/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434053442-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434053442/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434401832-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434401832/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434736739-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434736739/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434806068-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434806068/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49434817676: Collection request/time budget exhausted; observation is incomplete.
- jobs-49434817676-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434817676/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49435123710-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435123710/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49435153333: Collection request/time budget exhausted; observation is incomplete.
- jobs-49435153333-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435153333/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49435481315-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435481315/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49435834989-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435834989/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49436234179-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49436234179/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49436638359: Collection request/time budget exhausted; observation is incomplete.
- jobs-49436638359-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49436638359/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49437887594-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49437887594/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49439623165: Collection request/time budget exhausted; observation is incomplete.
- jobs-49439623165-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49439623165/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49439625785: Collection request/time budget exhausted; observation is incomplete.
- jobs-49439625785-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49439625785/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47509098676-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47509098676/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47510878689-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47510878689/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47524652209-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47524652209/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47527942277-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47527942277/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47533427254-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47533427254/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47536671374-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47536671374/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47537099675-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47537099675/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47539424657-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47539424657/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47539735861-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47539735861/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47547404744-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47547404744/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47547864431-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47547864431/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47552867970-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47552867970/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47556894192-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47556894192/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47556974456-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47556974456/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47561943933-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47561943933/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47563320616-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47563320616/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47563433700-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47563433700/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47567676126-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47567676126/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47589674537-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47589674537/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47591794119-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47591794119/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47593091724-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47593091724/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47593645904-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47593645904/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47598366613-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47598366613/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47604179416-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47604179416/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47609227554-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47609227554/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47609611732-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47609611732/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47611098350-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47611098350/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- collection: 1079 additional collection notes omitted from the summary; all remain in notes.tsv.
- collection: At most 40 runs per workflow/event/time window; all reported conclusions retained. API attempts 299/600, unavailable responses 819; log reads 24/24. Unread CPU/lock values remain unknown.

Main backlog age and coverage remain owned by [#1439](https://github.com/buster14a/buster/issues/1439) and the [existing nightly ledger reports](https://github.com/buster14a/buster-performance/tree/nightly-ledger/nightly/reports). This is not another nightly ledger. Main pushes currently run no checks; historical main-push observations remain a separate cohort.

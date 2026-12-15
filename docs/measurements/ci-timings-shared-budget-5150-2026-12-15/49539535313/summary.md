# CI phase and capacity accounting

Snapshot epoch: 1797337576. Observed 529 workflow runs, 529 attempts and 8342 jobs. All outcomes and available attempts are retained.

Before/after split epoch: 1797330107 (run creation, not job completion). Cohorts are reported separately.
## Feedback, completion and consumption

One sample per workflow run, with every collected attempt charged to it. Quantiles use available observations across **all outcomes**, not just successful runs; `known / runs` exposes missing feedback and censored tails. p50 is the median and p95 is nearest rank.

First useful feedback is the first observed completed correctness/measurement step, or an actionable step/job failure. Checkout and successful setup alone do not count. Completion is the last allocated job's completion in a fully observed terminal latest attempt: a **job-completion proxy**, never the mutable run `updated_at`.

| Workflow | Event | Cohort | Metric | Known / runs | p50 (s) | p95 (s) |
| --- | --- | --- | --- | ---: | ---: | ---: |
| 9700x.yml | queue | after | first useful feedback | 13 / 13 | 122.0 | 137 |
| 9700x.yml | queue | after | completion proxy | 12 / 13 | 348.5 | 1283 |
| 9700x.yml | queue | after | longest job queue wait | 13 / 13 | 3.0 | 7 |
| 9700x.yml | queue | before | first useful feedback | 17 / 40 | 133.0 | 179 |
| 9700x.yml | queue | before | completion proxy | 17 / 40 | 896.0 | 1277 |
| 9700x.yml | queue | before | longest job queue wait | 17 / 40 | 3.0 | 7 |
| 9700x.yml | pr | after | first useful feedback | 16 / 33 | 116.0 | 151 |
| 9700x.yml | pr | after | completion proxy | 12 / 33 | 219.0 | 707 |
| 9700x.yml | pr | after | longest job queue wait | 17 / 33 | 3.0 | 7 |
| 9700x.yml | pr | before | first useful feedback | 17 / 40 | 139.0 | 184 |
| 9700x.yml | pr | before | completion proxy | 17 / 40 | 602.0 | 724 |
| 9700x.yml | pr | before | longest job queue wait | 17 / 40 | 3.0 | 11 |
| 9700x.yml | other | before | first useful feedback | 0 / 1 | unknown | unknown |
| 9700x.yml | other | before | completion proxy | 0 / 1 | unknown | unknown |
| 9700x.yml | other | before | longest job queue wait | 0 / 1 | unknown | unknown |
| 9700x.yml | full | before | first useful feedback | 27 / 31 | 58.0 | 1209 |
| 9700x.yml | full | before | completion proxy | 28 / 31 | 2606.5 | 5436 |
| 9700x.yml | full | before | longest job queue wait | 28 / 31 | 9.5 | 1980 |
| build.yml | pr | after | first useful feedback | 5 / 6 | 10.0 | 154 |
| build.yml | pr | after | completion proxy | 5 / 6 | 296.0 | 426 |
| build.yml | pr | after | longest job queue wait | 5 / 6 | 3.0 | 6 |
| build.yml | pr | before | first useful feedback | 17 / 40 | 13.0 | 31 |
| build.yml | pr | before | completion proxy | 17 / 40 | 992.0 | 1931 |
| build.yml | pr | before | longest job queue wait | 17 / 40 | 3.0 | 6 |
| ci-timings.yml | reporting | after | first useful feedback | 3 / 3 | 20.0 | 22 |
| ci-timings.yml | reporting | after | completion proxy | 1 / 3 | 21.0 | 21 |
| ci-timings.yml | reporting | after | longest job queue wait | 3 / 3 | 2.0 | 2 |
| ci-timings.yml | reporting | before | first useful feedback | 17 / 40 | 23.0 | 26 |
| ci-timings.yml | reporting | before | completion proxy | 17 / 40 | 319.0 | 752 |
| ci-timings.yml | reporting | before | longest job queue wait | 17 / 40 | 2.0 | 3 |
| hosted-inputs-drill.yml | pr | after | first useful feedback | 5 / 6 | 28.0 | 33 |
| hosted-inputs-drill.yml | pr | after | completion proxy | 5 / 6 | 282.0 | 292 |
| hosted-inputs-drill.yml | pr | after | longest job queue wait | 5 / 6 | 3.0 | 4 |
| hosted-inputs-drill.yml | full | before | first useful feedback | 2 / 5 | 32.5 | 36 |
| hosted-inputs-drill.yml | full | before | completion proxy | 2 / 5 | 284.0 | 286 |
| hosted-inputs-drill.yml | full | before | longest job queue wait | 2 / 5 | 2.5 | 3 |
| hotfix.yml | pr | before | first useful feedback | 0 / 2 | unknown | unknown |
| hotfix.yml | pr | before | completion proxy | 2 / 2 | 6.0 | 6 |
| hotfix.yml | pr | before | longest job queue wait | 2 / 2 | 2.0 | 2 |
| nightly-backfill.yml | reporting | after | first useful feedback | 5 / 6 | 71.0 | 81 |
| nightly-backfill.yml | reporting | after | completion proxy | 5 / 6 | 183.0 | 194 |
| nightly-backfill.yml | reporting | after | longest job queue wait | 5 / 6 | 3.0 | 4 |
| nightly-backfill.yml | reporting | before | first useful feedback | 17 / 40 | 70.0 | 8938 |
| nightly-backfill.yml | reporting | before | completion proxy | 17 / 40 | 177.0 | 21444 |
| nightly-backfill.yml | reporting | before | longest job queue wait | 17 / 40 | 3.0 | 5 |
| publish-hosted-inputs.yml | preparation | before | first useful feedback | 4 / 4 | 11.0 | 13 |
| publish-hosted-inputs.yml | preparation | before | completion proxy | 4 / 4 | 31.5 | 107 |
| publish-hosted-inputs.yml | preparation | before | longest job queue wait | 4 / 4 | 2.0 | 2 |
| rerun.yml | reporting | after | first useful feedback | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | completion proxy | 1 / 40 | 12.0 | 12 |
| rerun.yml | reporting | after | longest job queue wait | 1 / 40 | 2.0 | 2 |
| rerun.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | after | first useful feedback | 4 / 5 | 151.5 | 153 |
| vector-claim-race.yml | pr | after | completion proxy | 4 / 5 | 153.5 | 155 |
| vector-claim-race.yml | pr | after | longest job queue wait | 4 / 5 | 2.5 | 3 |
| vector-claim-race.yml | pr | before | first useful feedback | 15 / 40 | 150.0 | 167 |
| vector-claim-race.yml | pr | before | completion proxy | 16 / 40 | 152.0 | 169 |
| vector-claim-race.yml | pr | before | longest job queue wait | 16 / 40 | 2.5 | 3 |
| 9700x.yml | main | before | first useful feedback | 16 / 39 | 20.0 | 32 |
| 9700x.yml | main | before | completion proxy | 16 / 39 | 833.0 | 935 |
| 9700x.yml | main | before | longest job queue wait | 16 / 39 | 3.0 | 3 |
| hosted-inputs-drill.yml | pr | before | first useful feedback | 15 / 35 | 27.0 | 43 |
| hosted-inputs-drill.yml | pr | before | completion proxy | 15 / 35 | 285.0 | 577 |
| hosted-inputs-drill.yml | pr | before | longest job queue wait | 15 / 35 | 2.0 | 3 |
| 9700x.yml | targeted | before | first useful feedback | 0 / 20 | unknown | unknown |
| 9700x.yml | targeted | before | completion proxy | 0 / 20 | unknown | unknown |
| 9700x.yml | targeted | before | longest job queue wait | 0 / 20 | unknown | unknown |

| Workflow | Event | Cohort | Runs | Attempts seen / expected | Complete resource records | Available runner-min | Hosted runner-min | Retry runner-min | Distinct head SHAs | Runner-min / sampled SHA |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9700x.yml | queue | after | 13 | 13 / 13 | 12 / 13 | 1772.867 | 1772.867 | 0.000 | 13 | 136.374 |
| 9700x.yml | queue | before | 40 | 40 / 40 | 17 / 40 | 3113.900 | 3113.900 | 0.000 | 40 | 77.847 |
| 9700x.yml | pr | after | 33 | 33 / 33 | 14 / 33 | 309.067 | 309.067 | 0.000 | 32 | 9.658 |
| 9700x.yml | pr | before | 40 | 40 / 40 | 17 / 40 | 621.333 | 621.333 | 0.000 | 40 | 15.533 |
| 9700x.yml | other | before | 1 | 1 / 1 | 1 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| 9700x.yml | full | before | 31 | 31 / 31 | 28 / 31 | 7729.467 | 7514.183 | 0.000 | 25 | 309.179 |
| build.yml | pr | after | 6 | 6 / 6 | 6 / 6 | 54.433 | 54.433 | 0.000 | 5 | 10.887 |
| build.yml | pr | before | 40 | 40 / 40 | 17 / 40 | 424.217 | 424.217 | 0.000 | 40 | 10.605 |
| ci-timings.yml | reporting | after | 3 | 3 / 3 | 1 / 3 | 1.800 | 1.800 | 0.000 | 1 | 1.800 |
| ci-timings.yml | reporting | before | 40 | 40 / 40 | 17 / 40 | 71.000 | 71.000 | 0.000 | 39 | 1.821 |
| hosted-inputs-drill.yml | pr | after | 6 | 6 / 6 | 6 / 6 | 43.317 | 43.317 | 0.000 | 5 | 8.663 |
| hosted-inputs-drill.yml | full | before | 5 | 5 / 5 | 2 / 5 | 18.717 | 18.717 | 0.000 | 5 | 3.743 |
| hotfix.yml | pr | before | 2 | 2 / 2 | 2 / 2 | 0.117 | 0.117 | 0.000 | 2 | 0.058 |
| nightly-backfill.yml | reporting | after | 6 | 6 / 6 | 6 / 6 | 14.183 | 14.183 | 0.000 | 5 | 2.837 |
| nightly-backfill.yml | reporting | before | 40 | 40 / 40 | 17 / 40 | 640.583 | 640.583 | 0.000 | 30 | 21.353 |
| publish-hosted-inputs.yml | preparation | before | 4 | 4 / 4 | 4 / 4 | 2.967 | 2.967 | 0.000 | 4 | 0.742 |
| rerun.yml | reporting | after | 40 | 40 / 40 | 17 / 40 | 0.150 | 0.150 | 0.000 | 8 | 0.019 |
| rerun.yml | reporting | before | 40 | 40 / 40 | 17 / 40 | 0.000 | 0.000 | 0.000 | 3 | 0.000 |
| vector-claim-race.yml | pr | after | 5 | 5 / 5 | 5 / 5 | 145.733 | 145.733 | 0.000 | 4 | 36.433 |
| vector-claim-race.yml | pr | before | 40 | 40 / 40 | 16 / 40 | 576.967 | 576.967 | 0.000 | 40 | 14.424 |
| 9700x.yml | main | before | 39 | 39 / 39 | 16 / 39 | 1063.467 | 1063.467 | 0.000 | 39 | 27.268 |
| hosted-inputs-drill.yml | pr | before | 35 | 35 / 35 | 15 / 35 | 147.200 | 147.200 | 0.000 | 35 | 4.206 |
| 9700x.yml | targeted | before | 20 | 20 / 20 | 0 / 20 | 0.000 | 0.000 | 0.000 | 20 | 0.000 |

Available resource totals include elapsed and step-only lower bounds; missing jobs/attempts are **not zero cost**. Retry work is the observed work of attempts greater than one, already included in the total. Per-SHA ratios describe the sampled head SHAs, not unobserved revisions or marginal change cost. Before/after cohorts must have comparable workflow/event/CPU coverage; bounded latest-run samples do not establish an arrival rate or a causal speedup.

| Workflow | Event | Cohort | Latest outcome | Runs |
| --- | --- | --- | --- | ---: |
| 9700x.yml | queue | after | success | 9 |
| 9700x.yml | queue | after | cancelled | 4 |
| 9700x.yml | queue | before | success | 14 |
| 9700x.yml | queue | before | cancelled | 26 |
| 9700x.yml | pr | after | success | 19 |
| 9700x.yml | pr | after | failure | 9 |
| 9700x.yml | pr | after | cancelled | 1 |
| 9700x.yml | pr | after | partial | 4 |
| 9700x.yml | pr | before | success | 20 |
| 9700x.yml | pr | before | failure | 19 |
| 9700x.yml | pr | before | cancelled | 1 |
| 9700x.yml | other | before | failure | 1 |
| 9700x.yml | full | before | success | 12 |
| 9700x.yml | full | before | failure | 14 |
| 9700x.yml | full | before | cancelled | 5 |
| build.yml | pr | after | success | 3 |
| build.yml | pr | after | failure | 1 |
| build.yml | pr | after | cancelled | 2 |
| build.yml | pr | before | success | 30 |
| build.yml | pr | before | cancelled | 10 |
| ci-timings.yml | reporting | after | success | 1 |
| ci-timings.yml | reporting | after | partial | 2 |
| ci-timings.yml | reporting | before | success | 40 |
| hosted-inputs-drill.yml | pr | after | success | 4 |
| hosted-inputs-drill.yml | pr | after | cancelled | 2 |
| hosted-inputs-drill.yml | full | before | success | 5 |
| hotfix.yml | pr | before | success | 2 |
| nightly-backfill.yml | reporting | after | success | 5 |
| nightly-backfill.yml | reporting | after | cancelled | 1 |
| nightly-backfill.yml | reporting | before | success | 39 |
| nightly-backfill.yml | reporting | before | cancelled | 1 |
| publish-hosted-inputs.yml | preparation | before | success | 4 |
| rerun.yml | reporting | after | success | 7 |
| rerun.yml | reporting | after | skipped | 33 |
| rerun.yml | reporting | before | success | 8 |
| rerun.yml | reporting | before | skipped | 32 |
| vector-claim-race.yml | pr | after | success | 4 |
| vector-claim-race.yml | pr | after | cancelled | 1 |
| vector-claim-race.yml | pr | before | success | 36 |
| vector-claim-race.yml | pr | before | cancelled | 4 |
| 9700x.yml | main | before | success | 39 |
| hosted-inputs-drill.yml | pr | before | success | 30 |
| hosted-inputs-drill.yml | pr | before | cancelled | 5 |
| 9700x.yml | targeted | before | success | 20 |

## Reconciled job phases

Each allocated job is partitioned once. Step spans are clipped to its observed execution interval; conflicting spans go to `overlap`. Missing steps and gaps go to `unclassified`. Skipped steps and unallocated/skipped jobs consume no reported execution. Setup/build is the sum of actual setup/build spans and does not depend on a native-test endpoint. `Compare`, `Time` and `Gauge` count with `Benchmark`, `Measure`, `Attribute`, `Profile` and the two Zen 5 sample reproduction steps.

Classification uses whole step names. A combined build-and-qualify step stays in one bucket; these are administrative phase groups, not instrumentation of commands inside a step. Unknown/new names remain unclassified.

| Runner class | Cohort | Observation | Jobs | Execution (s) | setup/build | correctness | measurement | uploads/reporting | other overhead | lock wait | unclassified | overlap | Residual (s) |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hosted | before | complete interval | 3713 | 851679 | 313415 | 443136 | 38 | 12221 | 51026 | 0 | 31843 | 0 | 0 |
| hosted | after | partial lower bound | 9 | 2614 | 168 | 32 | 0 | 10 | 29 | 0 | 2375 | 0 | 0 |
| hosted | after | complete interval | 1560 | 137879 | 65530 | 51622 | 12 | 5362 | 5940 | 0 | 9413 | 0 | 0 |
| self-hosted | before | complete interval | 59 | 12917 | 951 | 721 | 7898 | 170 | 805 | 0 | 2372 | 0 | 0 |

Unknown execution: 1 allocated/possibly allocated jobs. Unallocated/skipped jobs: 3000. Missing step intervals: 109; unavailable step lists: 0; currently running step intervals: 3. These counts remain visible even when an available total reconciles.

Lock-log observations: wait 0 s in 0 jobs; hold 0 s in 0 jobs. A missing log/acquisition/release is unknown. Hold is an overlapping occupation metric, **not added** to execution phases. Whole-second logs and API timestamps can differ at the boundaries; the additive wait is clipped to the job.

## Observed runner classes and CPUs

CPU model comes from a job's log when available. Runner labels, CPU models and observed peak are not the account's configured concurrency limit. Unknown CPU/model/class stays explicit.

| Class | Labels | CPU model | Cohort | Jobs | Complete intervals | Available runner-min |
| --- | --- | --- | --- | ---: | ---: | ---: |
| hosted | ubuntu-26.04 | unknown | after | 1570 | 1560 | 2341.550 |
| hosted | ubuntu-26.04 | unknown | before | 3713 | 3713 | 14194.650 |
| self-hosted | self-hosted,Linux,X64,buster-zen5,ryzen-9700x | unknown | before | 59 | 59 | 215.283 |

## Merge queue, discarded work and finite capacity

Queue fate and test outcome are independent. A successful candidate may still be live. `invalidated` requires a deleted/moved candidate branch **and** an observed commit not on main; an unreadable API gives `unknown`. Invalidated work is discarded validation (rebuild/drop), not proof that a failure caused a rebuild.

| Fate | Queue runs | Available hosted runner-min | Available total runner-min |
| --- | ---: | ---: | ---: |
| merged | 12 | 2286.333 | 2286.333 |
| invalidated | 18 | 2600.433 | 2600.433 |
| unknown | 23 | 0.000 | 0.000 |

All sampled queue work / observed merged candidates: 407.231 hosted runner-min per merge (12 observed merges). This window ratio includes discarded work and retries; incomplete or unmatched cohorts make it a lower-bound accounting ratio, not an isolated candidate cost.

Potential supersession: 26 cancelled older PR runs have newer same-PR/workflow observations, consuming 148.250 available runner-min. Cancellation cause is not in the Actions snapshot, so **confirmed superseded waste is unknown**. Failure-attributed rebuild work is also unknown without queue lifecycle evidence; discarded candidate work and observed retry work are reported separately above.

Observed peak simultaneous hosted jobs: **299**, a lower bound on capacity exercised by this bounded repository sample, not the organization/account limit.

Actual configured account hosted concurrency: **unknown**. Published plan defaults and observed runner peaks are not an administrator's record. Supply the verified limit and its dated source before recommending numeric admission changes.

For `C_available` eligible runner slots, `W` hosted runner-minutes per candidate, `T` candidate critical-path/completion minutes, and `K` in-flight candidates, a necessary ceiling is `min(60*C_available/W, 60*K/T)` candidates/hour. Stability requires arrival rate below that ceiling **with headroom**. `C_available` must subtract simultaneous PR, nightly, preparation, reporting and other-repository demand; this latest-run sample is not an exhaustive account utilization window. Per-workflow `max-parallel` does not reserve account slots.

The 29 fully observed terminal candidates with known runner classes average W = 166.068 hosted runner-min and T = 10.691 min (all outcomes). The corresponding **sample-based upper-bound model**, not a safe admission setting, is `min(0.3613 * C_available, 5.6120 * K)` candidates/hour. Successful and failed candidates can have very different work; rerun this comparison by matched cohort before tuning.

Rebuild sensitivity: if a failed entry invalidates `d` later entries, budget the failed entry's consumed work **plus** the measured work discarded by those `d` entries and the replacement validations. `0 <= d <= K-1` bounds concurrent downstream exposure; do not multiply observed successful work by an invented failure rate. Keep integration concurrency bounded, choose shard fan-out jointly with account headroom and feedback latency, and admit optional preparation only within the residual budget using existing controls. This report changes no validation, cancellation, coalescing or coverage policy.

## Run receipts and critical-path indicators

The last completing job and the longest observed job help locate bottlenecks; neither proves the dependency DAG's critical path. `Any runner` is the union of observed allocated job intervals across attempts, so it does not double-count concurrent jobs. Where every interval is known, wall time = any-runner occupation + outside-execution time; the latter includes admission, dependency waits and retry gaps and is not all runner queueing.

| Run | Cohort | Outcome / fate | Complete resources | Available runner-min | Feedback (s) | Completion proxy (s) | Any runner (s) | Outside execution (s) | Last completing job | Longest observed job |
| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| [49538390361](https://github.com/buster14a/buster/actions/runs/49538390361) | after | success / merged | partial/unknown | 70.800 | 122 | unknown | unknown | unknown | [152523864096](https://github.com/buster14a/buster/actions/runs/49538390361/job/152523864096) Coverage record | [152520719320](https://github.com/buster14a/buster/actions/runs/49538390361/job/152520719320) Reuse evidence and hardware admission (408 s+) |
| [49516956943](https://github.com/buster14a/buster/actions/runs/49516956943) | before | cancelled / invalidated | yes | 283.383 | 159 | 1026 | 1018 | 8 | [152456705820](https://github.com/buster14a/buster/actions/runs/49516956943/job/152456705820) Coverage record | [152446662997](https://github.com/buster14a/buster/actions/runs/49516956943/job/152446662997) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 1 (fuzz) (885 s) |
| [49539511663](https://github.com/buster14a/buster/actions/runs/49539511663) | after | partial / na | partial/unknown | 7.733 | unknown | unknown | unknown | unknown | [152525174819](https://github.com/buster14a/buster/actions/runs/49539511663/job/152525174819) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 10 (Clang 23, none, O3) | [152524618018](https://github.com/buster14a/buster/actions/runs/49539511663/job/152524618018) Clang Static Analyzer (63 s) |
| [49515862558](https://github.com/buster14a/buster/actions/runs/49515862558) | before | success / na | yes | 41.350 | 184 | 632 | 623 | 9 | [152448695939](https://github.com/buster14a/buster/actions/runs/49515862558/job/152448695939) Coverage record | [152442850464](https://github.com/buster14a/buster/actions/runs/49515862558/job/152442850464) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 7 (Clang 23, none, O3) (528 s) |
| [47532932813](https://github.com/buster14a/buster/actions/runs/47532932813) | before | failure / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [41859445697](https://github.com/buster14a/buster/actions/runs/41859445697) | before | success / na | yes | 1.450 | unknown | 64 | 61 | 3 | [126676878891](https://github.com/buster14a/buster/actions/runs/41859445697/job/126676878891) Reuse evidence and hardware admission | [126676878891](https://github.com/buster14a/buster/actions/runs/41859445697/job/126676878891) Reuse evidence and hardware admission (61 s) |
| [49434806068](https://github.com/buster14a/buster/actions/runs/49434806068) | before | failure / na | yes | 20.250 | 933 | 1196 | 1185 | 11 | [152179020344](https://github.com/buster14a/buster/actions/runs/49434806068/job/152179020344) Coverage record | [152169167694](https://github.com/buster14a/buster/actions/runs/49434806068/job/152169167694) prepare-zen5 / prepare (835 s) |
| [49537160532](https://github.com/buster14a/buster/actions/runs/49537160532) | after | success / na | yes | 13.600 | 11 | 426 | 419 | 7 | [152520677777](https://github.com/buster14a/buster/actions/runs/49537160532/job/152520677777) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152516393705](https://github.com/buster14a/buster/actions/runs/49537160532/job/152516393705) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 4 (regressions) (412 s) |
| [49427345748](https://github.com/buster14a/buster/actions/runs/49427345748) | before | success / na | yes | 37.017 | 11 | 931 | 927 | 4 | [152151420970](https://github.com/buster14a/buster/actions/runs/49427345748/job/152151420970) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152143081402](https://github.com/buster14a/buster/actions/runs/49427345748/job/152143081402) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 4 (regressions) (919 s) |
| [49539535313](https://github.com/buster14a/buster/actions/runs/49539535313) | after | partial / na | partial/unknown | 0.400 | 22 | unknown | unknown | unknown | [152524720902](https://github.com/buster14a/buster/actions/runs/49539535313/job/152524720902) test | [152524720902](https://github.com/buster14a/buster/actions/runs/49539535313/job/152524720902) test (20 s) |
| [49459484971](https://github.com/buster14a/buster/actions/runs/49459484971) | before | success / na | yes | 7.000 | 24 | 425 | 420 | 5 | [152252922315](https://github.com/buster14a/buster/actions/runs/49459484971/job/152252922315) report | [152252922315](https://github.com/buster14a/buster/actions/runs/49459484971/job/152252922315) report (396 s) |
| [49537160392](https://github.com/buster14a/buster/actions/runs/49537160392) | after | success / na | yes | 10.333 | 28 | 282 | 275 | 7 | [152519214218](https://github.com/buster14a/buster/actions/runs/49537160392/job/152519214218) Mirror and upstream install the same tree | [152516388966](https://github.com/buster14a/buster/actions/runs/49537160392/job/152516388966) Hosted inputs with both down (271 s) |
| [49391549603](https://github.com/buster14a/buster/actions/runs/49391549603) | before | success / na | yes | 9.617 | 36 | 286 | 281 | 5 | [152020157251](https://github.com/buster14a/buster/actions/runs/49391549603/job/152020157251) Mirror and upstream install the same tree | [152016839660](https://github.com/buster14a/buster/actions/runs/49391549603/job/152016839660) Hosted inputs with both down (276 s) |
| [48759743141](https://github.com/buster14a/buster/actions/runs/48759743141) | before | success / na | yes | 0.050 | unknown | 6 | 3 | 3 | [149896275574](https://github.com/buster14a/buster/actions/runs/48759743141/job/149896275574) Integration qualification | [149896275574](https://github.com/buster14a/buster/actions/runs/48759743141/job/149896275574) Integration qualification (3 s) |
| [49537160407](https://github.com/buster14a/buster/actions/runs/49537160407) | after | success / na | yes | 2.617 | 77 | 164 | 157 | 7 | [152517179590](https://github.com/buster14a/buster/actions/runs/49537160407/job/152517179590) Dry run against the repository | [152517179590](https://github.com/buster14a/buster/actions/runs/49537160407/job/152517179590) Dry run against the repository (83 s) |
| [49457948768](https://github.com/buster14a/buster/actions/runs/49457948768) | before | success / na | yes | 4.383 | 68 | 272 | 263 | 9 | [152248981742](https://github.com/buster14a/buster/actions/runs/49457948768/job/152248981742) Measure inside the window | [152248094899](https://github.com/buster14a/buster/actions/runs/49457948768/job/152248094899) Prepare the cycle (116 s) |
| [49330582899](https://github.com/buster14a/buster/actions/runs/49330582899) | before | success / na | yes | 0.517 | 13 | 34 | 31 | 3 | [151798307169](https://github.com/buster14a/buster/actions/runs/49330582899/job/151798307169) Publish verified inputs to GHCR | [151798307169](https://github.com/buster14a/buster/actions/runs/49330582899/job/151798307169) Publish verified inputs to GHCR (31 s) |
| [49539452152](https://github.com/buster14a/buster/actions/runs/49539452152) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49516941817](https://github.com/buster14a/buster/actions/runs/49516941817) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49537160169](https://github.com/buster14a/buster/actions/runs/49537160169) | after | success / na | yes | 36.800 | 153 | 155 | 147 | 8 | [152517869351](https://github.com/buster14a/buster/actions/runs/49537160169/job/152517869351) Each item to exactly one qualifying racer | [152516447696](https://github.com/buster14a/buster/actions/runs/49537160169/job/152516447696) Vector draw 1, candidate 15 (Clang 23, race, O0) (137 s) |
| [49420236987](https://github.com/buster14a/buster/actions/runs/49420236987) | before | success / na | yes | 35.933 | 167 | 169 | 144 | 25 | [152119946640](https://github.com/buster14a/buster/actions/runs/49420236987/job/152119946640) Each item to exactly one qualifying racer | [152118639970](https://github.com/buster14a/buster/actions/runs/49420236987/job/152118639970) Vector draw 1, candidate 1 (Clang 23, race, O0) (132 s) |
| [49535649596](https://github.com/buster14a/buster/actions/runs/49535649596) | after | success / merged | yes | 68.467 | 122 | 346 | 335 | 11 | [152514521394](https://github.com/buster14a/buster/actions/runs/49535649596/job/152514521394) Coverage record | [152511590923](https://github.com/buster14a/buster/actions/runs/49535649596/job/152511590923) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 1 (fuzz) (258 s) |
| [49516949329](https://github.com/buster14a/buster/actions/runs/49516949329) | before | cancelled / invalidated | yes | 266.467 | 157 | 911 | 903 | 8 | [152455459525](https://github.com/buster14a/buster/actions/runs/49516949329/job/152455459525) Coverage record | [152446565946](https://github.com/buster14a/buster/actions/runs/49516949329/job/152446565946) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 10 (Clang 23, none address thread memory, O3) (772 s) |
| [49539391522](https://github.com/buster14a/buster/actions/runs/49539391522) | after | partial / na | partial/unknown | 13.767 | 119 | unknown | unknown | unknown | [152526181474](https://github.com/buster14a/buster/actions/runs/49539391522/job/152526181474) Integration qualification | [152524733676](https://github.com/buster14a/buster/actions/runs/49539391522/job/152524733676) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 12 (Clang 23, none, O3) (122 s) |
| [49510865882](https://github.com/buster14a/buster/actions/runs/49510865882) | before | success / na | yes | 39.433 | 122 | 611 | 601 | 10 | [152431112988](https://github.com/buster14a/buster/actions/runs/49510865882/job/152431112988) Coverage record | [152425516758](https://github.com/buster14a/buster/actions/runs/49510865882/job/152425516758) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 6 (Clang 23, none, O3) (514 s) |
| [43460668095](https://github.com/buster14a/buster/actions/runs/43460668095) | before | success / na | yes | 69.133 | 21 | 855 | 847 | 8 | [132014661750](https://github.com/buster14a/buster/actions/runs/43460668095/job/132014661750) Coverage record | [132007509131](https://github.com/buster14a/buster/actions/runs/43460668095/job/132007509131) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (732 s) |
| [41663216107](https://github.com/buster14a/buster/actions/runs/41663216107) | before | cancelled / na | yes | 791.450 | 60 | 4423 | 2437 | 1986 | [126056121358](https://github.com/buster14a/buster/actions/runs/41663216107/job/126056121358) Build and execute on Ryzen 7 9700X | [126011769249](https://github.com/buster14a/buster/actions/runs/41663216107/job/126011769249) Tests on Ubuntu 26.04 (Clang 23, native, memory, O3, shard 1 of 4) (2150 s) |
| [49397802990](https://github.com/buster14a/buster/actions/runs/49397802990) | before | success / na | yes | 375.733 | 62 | 2692 | 2681 | 11 | [152070011108](https://github.com/buster14a/buster/actions/runs/49397802990/job/152070011108) Coverage record | [152040112147](https://github.com/buster14a/buster/actions/runs/49397802990/job/152040112147) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 1 (sqlite-full) (2573 s) |
| [49537156711](https://github.com/buster14a/buster/actions/runs/49537156711) | after | cancelled / superseded-possible | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420237131](https://github.com/buster14a/buster/actions/runs/49420237131) | before | success / na | yes | 34.817 | 31 | 882 | 860 | 22 | [152126800054](https://github.com/buster14a/buster/actions/runs/49420237131/job/152126800054) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152118591771](https://github.com/buster14a/buster/actions/runs/49420237131/job/152118591771) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 6 (regressions) (854 s) |
| [49539411490](https://github.com/buster14a/buster/actions/runs/49539411490) | after | partial / na | partial/unknown | 1.083 | 20 | unknown | unknown | unknown | [152524284542](https://github.com/buster14a/buster/actions/runs/49539411490/job/152524284542) test | [152524498382](https://github.com/buster14a/buster/actions/runs/49539411490/job/152524498382) report (47 s+) |
| [49439590535](https://github.com/buster14a/buster/actions/runs/49439590535) | before | success / na | yes | 11.867 | 21 | 718 | 712 | 6 | [152185462935](https://github.com/buster14a/buster/actions/runs/49439590535/job/152185462935) report | [152185462935](https://github.com/buster14a/buster/actions/runs/49439590535/job/152185462935) report (693 s) |
| [49537156809](https://github.com/buster14a/buster/actions/runs/49537156809) | after | cancelled / superseded-possible | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830180](https://github.com/buster14a/buster/actions/runs/49315830180) | before | success / na | yes | 8.950 | 25 | 285 | 281 | 4 | [151749066654](https://github.com/buster14a/buster/actions/runs/49315830180/job/151749066654) Mirror and upstream install the same tree | [151745499966](https://github.com/buster14a/buster/actions/runs/49315830180/job/151745499966) Hosted inputs with both down (277 s) |
| [43454495664](https://github.com/buster14a/buster/actions/runs/43454495664) | before | success / na | yes | 0.067 | unknown | 6 | 4 | 2 | [131984933600](https://github.com/buster14a/buster/actions/runs/43454495664/job/131984933600) Integration qualification | [131984933600](https://github.com/buster14a/buster/actions/runs/43454495664/job/131984933600) Integration qualification (4 s) |
| [49537156710](https://github.com/buster14a/buster/actions/runs/49537156710) | after | cancelled / superseded-possible | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49397049983](https://github.com/buster14a/buster/actions/runs/49397049983) | before | success / na | yes | 236.550 | 80 | 14201 | 14193 | 8 | [152167054700](https://github.com/buster14a/buster/actions/runs/49397049983/job/152167054700) Measure inside the window | [152037358882](https://github.com/buster14a/buster/actions/runs/49397049983/job/152037358882) Prepare the cycle (12685 s) |
| [48153100676](https://github.com/buster14a/buster/actions/runs/48153100676) | before | success / na | yes | 0.450 | 12 | 29 | 27 | 2 | [147785158790](https://github.com/buster14a/buster/actions/runs/48153100676/job/147785158790) Publish verified inputs to GHCR | [147785158790](https://github.com/buster14a/buster/actions/runs/48153100676/job/147785158790) Publish verified inputs to GHCR (27 s) |
| [49539385764](https://github.com/buster14a/buster/actions/runs/49539385764) | after | success / na | yes | 0.150 | unknown | 12 | 9 | 3 | [152524184151](https://github.com/buster14a/buster/actions/runs/49539385764/job/152524184151) Re-run a run that stopped in setup, once | [152524184151](https://github.com/buster14a/buster/actions/runs/49539385764/job/152524184151) Re-run a run that stopped in setup, once (9 s) |
| [49516755905](https://github.com/buster14a/buster/actions/runs/49516755905) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49537156641](https://github.com/buster14a/buster/actions/runs/49537156641) | after | cancelled / superseded-possible | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419942808](https://github.com/buster14a/buster/actions/runs/49419942808) | before | cancelled / superseded-possible | yes | 30.950 | unknown | 117 | 113 | 4 | [152117458277](https://github.com/buster14a/buster/actions/runs/49419942808/job/152117458277) Vector draw 1, candidate 8 (Clang 23, race, O0) | [152117458061](https://github.com/buster14a/buster/actions/runs/49419942808/job/152117458061) Vector draw 1, candidate 7 (Clang 23, race, O0) (110 s) |
| [49535253366](https://github.com/buster14a/buster/actions/runs/49535253366) | after | success / merged | yes | 57.500 | 118 | 307 | 299 | 8 | [152512742863](https://github.com/buster14a/buster/actions/runs/49535253366/job/152512742863) Coverage record | [152510333487](https://github.com/buster14a/buster/actions/runs/49535253366/job/152510333487) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 2 (fuzz) (206 s) |
| [49513064182](https://github.com/buster14a/buster/actions/runs/49513064182) | before | cancelled / invalidated | yes | 258.617 | 153 | 901 | 893 | 8 | [152441827149](https://github.com/buster14a/buster/actions/runs/49513064182/job/152441827149) Coverage record | [152433073084](https://github.com/buster14a/buster/actions/runs/49513064182/job/152433073084) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 2 (fuzz) (772 s) |
| [49539291697](https://github.com/buster14a/buster/actions/runs/49539291697) | after | partial / na | yes | 14.650 | 102 | unknown | unknown | unknown | [152526102589](https://github.com/buster14a/buster/actions/runs/49539291697/job/152526102589) Coverage record | [152524442334](https://github.com/buster14a/buster/actions/runs/49539291697/job/152524442334) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (133 s) |
| [49510106316](https://github.com/buster14a/buster/actions/runs/49510106316) | before | success / na | yes | 41.550 | 139 | 694 | 684 | 10 | [152429361269](https://github.com/buster14a/buster/actions/runs/49510106316/job/152429361269) Coverage record | [152423026102](https://github.com/buster14a/buster/actions/runs/49510106316/job/152423026102) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 6 (Clang 23, none, O3) (586 s) |
| [43419721952](https://github.com/buster14a/buster/actions/runs/43419721952) | before | success / na | yes | 68.083 | 18 | 902 | 892 | 10 | [131872895088](https://github.com/buster14a/buster/actions/runs/43419721952/job/131872895088) Coverage record | [131866829420](https://github.com/buster14a/buster/actions/runs/43419721952/job/131866829420) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (822 s) |
| [41489600921](https://github.com/buster14a/buster/actions/runs/41489600921) | before | failure / na | yes | 564.067 | 33 | 5390 | 5385 | 5 | [125477372762](https://github.com/buster14a/buster/actions/runs/41489600921/job/125477372762) Build and execute on Ryzen 7 9700X | [125428825247](https://github.com/buster14a/buster/actions/runs/41489600921/job/125428825247) Tests on Ubuntu 26.04 (Clang 23, x86-64, memory, O3) (5371 s) |
| [49265951826](https://github.com/buster14a/buster/actions/runs/49265951826) | before | failure / na | yes | 414.283 | 66 | 2541 | 2525 | 16 | [151596957466](https://github.com/buster14a/buster/actions/runs/49265951826/job/151596957466) Coverage record | [151572542422](https://github.com/buster14a/buster/actions/runs/49265951826/job/151572542422) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2387 s) |
| [49529017208](https://github.com/buster14a/buster/actions/runs/49529017208) | after | success / na | yes | 12.450 | 10 | 331 | 327 | 4 | [152491338411](https://github.com/buster14a/buster/actions/runs/49529017208/job/152491338411) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152488091767](https://github.com/buster14a/buster/actions/runs/49529017208/job/152488091767) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) (318 s) |
| [49419943037](https://github.com/buster14a/buster/actions/runs/49419943037) | before | cancelled / superseded-possible | yes | 7.433 | 11 | 118 | 116 | 2 | [152117418529](https://github.com/buster14a/buster/actions/runs/49419943037/job/152117418529) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) | [152117418529](https://github.com/buster14a/buster/actions/runs/49419943037/job/152117418529) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (116 s) |
| [49539391328](https://github.com/buster14a/buster/actions/runs/49539391328) | after | success / na | yes | 0.317 | 19 | 21 | 19 | 2 | [152524201712](https://github.com/buster14a/buster/actions/runs/49539391328/job/152524201712) test | [152524201712](https://github.com/buster14a/buster/actions/runs/49539391328/job/152524201712) test (19 s) |
| [49439587488](https://github.com/buster14a/buster/actions/runs/49439587488) | before | success / na | yes | 12.433 | 22 | 752 | 746 | 6 | [152185456701](https://github.com/buster14a/buster/actions/runs/49439587488/job/152185456701) report | [152185456701](https://github.com/buster14a/buster/actions/runs/49439587488/job/152185456701) report (726 s) |
| [49529017775](https://github.com/buster14a/buster/actions/runs/49529017775) | after | success / na | yes | 7.650 | 20 | 280 | 276 | 4 | [152490848557](https://github.com/buster14a/buster/actions/runs/49529017775/job/152490848557) Mirror and upstream install the same tree | [152488095422](https://github.com/buster14a/buster/actions/runs/49529017775/job/152488095422) Hosted inputs with both down (270 s) |
| [48347396677](https://github.com/buster14a/buster/actions/runs/48347396677) | before | success / na | yes | 11.433 | 22 | 288 | 283 | 5 | [148461777467](https://github.com/buster14a/buster/actions/runs/48347396677/job/148461777467) Mirror and upstream install the same tree | [148458175711](https://github.com/buster14a/buster/actions/runs/48347396677/job/148458175711) Hosted inputs with both down (277 s) |
| [49534574629](https://github.com/buster14a/buster/actions/runs/49534574629) | after | success / na | yes | 3.133 | 71 | 194 | 188 | 6 | [152508119324](https://github.com/buster14a/buster/actions/runs/49534574629/job/152508119324) Prepare the cycle | [152508119324](https://github.com/buster14a/buster/actions/runs/49534574629/job/152508119324) Prepare the cycle (118 s) |
| [49366553170](https://github.com/buster14a/buster/actions/runs/49366553170) | before | success / na | yes | 4.017 | 69 | 247 | 241 | 6 | [151928564958](https://github.com/buster14a/buster/actions/runs/49366553170/job/151928564958) Prepare the cycle | [151928564958](https://github.com/buster14a/buster/actions/runs/49366553170/job/151928564958) Prepare the cycle (173 s) |
| [42480834192](https://github.com/buster14a/buster/actions/runs/42480834192) | before | success / na | yes | 0.250 | 9 | 18 | 15 | 3 | [128732185662](https://github.com/buster14a/buster/actions/runs/42480834192/job/128732185662) Publish verified inputs to GHCR | [128732185662](https://github.com/buster14a/buster/actions/runs/42480834192/job/128732185662) Publish verified inputs to GHCR (15 s) |
| [49539347261](https://github.com/buster14a/buster/actions/runs/49539347261) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49515979535](https://github.com/buster14a/buster/actions/runs/49515979535) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49529017225](https://github.com/buster14a/buster/actions/runs/49529017225) | after | success / na | yes | 36.750 | 151 | 153 | 146 | 7 | [152489573921](https://github.com/buster14a/buster/actions/runs/49529017225/job/152489573921) Each item to exactly one qualifying racer | [152488147994](https://github.com/buster14a/buster/actions/runs/49529017225/job/152488147994) Vector draw 1, candidate 7 (Clang 23, race, O0) (137 s) |
| [49353430396](https://github.com/buster14a/buster/actions/runs/49353430396) | before | success / na | yes | 36.300 | 150 | 153 | 146 | 7 | [151882399252](https://github.com/buster14a/buster/actions/runs/49353430396/job/151882399252) Each item to exactly one qualifying racer | [151880708179](https://github.com/buster14a/buster/actions/runs/49353430396/job/151880708179) Vector draw 1, candidate 4 (Clang 23, race, O0) (135 s) |
| [49534850261](https://github.com/buster14a/buster/actions/runs/49534850261) | after | cancelled / invalidated | yes | 51.617 | 130 | 227 | 220 | 7 | [152510594074](https://github.com/buster14a/buster/actions/runs/49534850261/job/152510594074) Coverage record | [152508380895](https://github.com/buster14a/buster/actions/runs/49534850261/job/152508380895) CI glue fixtures (139 s) |
| [49513059612](https://github.com/buster14a/buster/actions/runs/49513059612) | before | cancelled / invalidated | yes | 274.300 | 131 | 958 | 950 | 8 | [152442442108](https://github.com/buster14a/buster/actions/runs/49513059612/job/152442442108) Coverage record | [152433092016](https://github.com/buster14a/buster/actions/runs/49513059612/job/152433092016) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 6 (Clang 23, none address thread memory, O3) (823 s) |
| [49539082317](https://github.com/buster14a/buster/actions/runs/49539082317) | after | partial / na | yes | 14.417 | 126 | unknown | unknown | unknown | [152525318917](https://github.com/buster14a/buster/actions/runs/49539082317/job/152525318917) Coverage record | [152523702172](https://github.com/buster14a/buster/actions/runs/49539082317/job/152523702172) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 9 (Clang 23, none, O3) (136 s) |
| [49508888991](https://github.com/buster14a/buster/actions/runs/49508888991) | before | success / na | yes | 32.833 | 158 | 514 | 507 | 7 | [152423263510](https://github.com/buster14a/buster/actions/runs/49508888991/job/152423263510) Coverage record | [152418638712](https://github.com/buster14a/buster/actions/runs/49508888991/job/152418638712) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (429 s) |
| [43419653145](https://github.com/buster14a/buster/actions/runs/43419653145) | before | success / na | yes | 64.250 | 21 | 821 | 811 | 10 | [131872071176](https://github.com/buster14a/buster/actions/runs/43419653145/job/131872071176) Coverage record | [131866683432](https://github.com/buster14a/buster/actions/runs/43419653145/job/131866683432) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (734 s) |
| [41315931875](https://github.com/buster14a/buster/actions/runs/41315931875) | before | success / na | yes | 715.350 | 36 | 8659 | 6946 | 1713 | [124912234376](https://github.com/buster14a/buster/actions/runs/41315931875/job/124912234376) Build and execute on Ryzen 7 9700X | [124875854512](https://github.com/buster14a/buster/actions/runs/41315931875/job/124875854512) Tests on Ubuntu 26.04 (Clang 23, native, memory, O3) (5872 s) |
| [49262650768](https://github.com/buster14a/buster/actions/runs/49262650768) | before | cancelled / na | yes | 217.000 | 56 | 646 | 634 | 12 | [151566638403](https://github.com/buster14a/buster/actions/runs/49262650768/job/151566638403) Coverage record | [151561191611](https://github.com/buster14a/buster/actions/runs/49262650768/job/151561191611) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 4 (Clang 23, none address thread memory, O3) (514 s) |
| [49527606758](https://github.com/buster14a/buster/actions/runs/49527606758) | after | success / na | yes | 11.267 | 154 | 296 | 288 | 8 | [152486040503](https://github.com/buster14a/buster/actions/runs/49527606758/job/152486040503) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152483175285](https://github.com/buster14a/buster/actions/runs/49527606758/job/152483175285) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 5 (regressions) (280 s) |
| [49418369224](https://github.com/buster14a/buster/actions/runs/49418369224) | before | success / na | yes | 36.583 | 30 | 888 | 866 | 22 | [152120526713](https://github.com/buster14a/buster/actions/runs/49418369224/job/152120526713) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152112066098](https://github.com/buster14a/buster/actions/runs/49418369224/job/152112066098) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 5 (regressions) (857 s) |
| [49241806458](https://github.com/buster14a/buster/actions/runs/49241806458) | before | success / na | yes | 0.333 | 21 | 22 | 20 | 2 | [151489883157](https://github.com/buster14a/buster/actions/runs/49241806458/job/151489883157) test | [151489883157](https://github.com/buster14a/buster/actions/runs/49241806458/job/151489883157) test (20 s) |
| [49527606150](https://github.com/buster14a/buster/actions/runs/49527606150) | after | success / na | yes | 8.300 | 33 | 292 | 279 | 13 | [152486027520](https://github.com/buster14a/buster/actions/runs/49527606150/job/152486027520) Mirror and upstream install the same tree | [152483232530](https://github.com/buster14a/buster/actions/runs/49527606150/job/152483232530) Hosted inputs with both down (273 s) |
| [48145093454](https://github.com/buster14a/buster/actions/runs/48145093454) | before | success / na | yes | 17.733 | 30 | 577 | 574 | 3 | [147756803811](https://github.com/buster14a/buster/actions/runs/48145093454/job/147756803811) A warm preparation with every external source down | [147756803811](https://github.com/buster14a/buster/actions/runs/48145093454/job/147756803811) A warm preparation with every external source down (574 s) |
| [49529017654](https://github.com/buster14a/buster/actions/runs/49529017654) | after | success / na | yes | 2.450 | 58 | 151 | 147 | 4 | [152488703053](https://github.com/buster14a/buster/actions/runs/49529017654/job/152488703053) Dry run against the repository | [152488703053](https://github.com/buster14a/buster/actions/runs/49529017654/job/152488703053) Dry run against the repository (89 s) |
| [49322352523](https://github.com/buster14a/buster/actions/runs/49322352523) | before | success / na | yes | 3.200 | 82 | 201 | 192 | 9 | [151769974167](https://github.com/buster14a/buster/actions/runs/49322352523/job/151769974167) Prepare the cycle | [151769974167](https://github.com/buster14a/buster/actions/runs/49322352523/job/151769974167) Prepare the cycle (111 s) |
| [42476815746](https://github.com/buster14a/buster/actions/runs/42476815746) | before | success / na | yes | 1.750 | 10 | 107 | 105 | 2 | [128719905722](https://github.com/buster14a/buster/actions/runs/42476815746/job/128719905722) Publish verified inputs to GHCR | [128719905722](https://github.com/buster14a/buster/actions/runs/42476815746/job/128719905722) Publish verified inputs to GHCR (105 s) |
| [49539333592](https://github.com/buster14a/buster/actions/runs/49539333592) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49515811369](https://github.com/buster14a/buster/actions/runs/49515811369) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49527606237](https://github.com/buster14a/buster/actions/runs/49527606237) | after | success / na | yes | 36.583 | 152 | 154 | 146 | 8 | [152484615340](https://github.com/buster14a/buster/actions/runs/49527606237/job/152484615340) Each item to exactly one qualifying racer | [152483207088](https://github.com/buster14a/buster/actions/runs/49527606237/job/152483207088) Vector draw 1, candidate 5 (Clang 23, race, O0) (136 s) |
| [49343159395](https://github.com/buster14a/buster/actions/runs/49343159395) | before | success / na | yes | 37.250 | 154 | 156 | 150 | 6 | [151845614056](https://github.com/buster14a/buster/actions/runs/49343159395/job/151845614056) Each item to exactly one qualifying racer | [151843782094](https://github.com/buster14a/buster/actions/runs/49343159395/job/151843782094) Vector draw 1, candidate 7 (Clang 23, race, O0) (139 s) |
| [49534184613](https://github.com/buster14a/buster/actions/runs/49534184613) | after | cancelled / invalidated | yes | 70.983 | 137 | 351 | 342 | 9 | [152509357340](https://github.com/buster14a/buster/actions/runs/49534184613/job/152509357340) Coverage record | [152506569002](https://github.com/buster14a/buster/actions/runs/49534184613/job/152506569002) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 21 (Clang 23, none address thread memory, O3) (213 s) |
| [49513058076](https://github.com/buster14a/buster/actions/runs/49513058076) | before | cancelled / invalidated | yes | 248.933 | 52 | 819 | 811 | 8 | [152440987891](https://github.com/buster14a/buster/actions/runs/49513058076/job/152440987891) Coverage record | [152433174829](https://github.com/buster14a/buster/actions/runs/49513058076/job/152433174829) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 3 (fuzz) (682 s) |
| [49538813892](https://github.com/buster14a/buster/actions/runs/49538813892) | after | success / na | yes | 13.750 | 110 | 210 | 202 | 8 | [152524237678](https://github.com/buster14a/buster/actions/runs/49538813892/job/152524237678) Coverage record | [152522714382](https://github.com/buster14a/buster/actions/runs/49538813892/job/152522714382) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (125 s) |
| [49508504088](https://github.com/buster14a/buster/actions/runs/49508504088) | before | success / na | yes | 38.733 | 145 | 602 | 593 | 9 | [152422830015](https://github.com/buster14a/buster/actions/runs/49508504088/job/152422830015) Coverage record | [152417343930](https://github.com/buster14a/buster/actions/runs/49508504088/job/152417343930) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (512 s) |
| [43414413100](https://github.com/buster14a/buster/actions/runs/43414413100) | before | success / na | yes | 69.533 | 19 | 911 | 901 | 10 | [131855494308](https://github.com/buster14a/buster/actions/runs/43414413100/job/131855494308) Coverage record | [131849139037](https://github.com/buster14a/buster/actions/runs/43414413100/job/131849139037) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (824 s) |
| [41206984756](https://github.com/buster14a/buster/actions/runs/41206984756) | before | cancelled / na | yes | 570.333 | 31 | 5436 | 5431 | 5 | [124574615560](https://github.com/buster14a/buster/actions/runs/41206984756/job/124574615560) Build and execute on Ryzen 7 9700X | [124553975769](https://github.com/buster14a/buster/actions/runs/41206984756/job/124553975769) Tests on Ubuntu 26.04 (Clang 23, native, memory, O3) (5417 s) |
| [49254985690](https://github.com/buster14a/buster/actions/runs/49254985690) | before | failure / na | yes | 441.200 | 49 | 2780 | 2766 | 14 | [151562341569](https://github.com/buster14a/buster/actions/runs/49254985690/job/151562341569) Coverage record | [151534920085](https://github.com/buster14a/buster/actions/runs/49254985690/job/151534920085) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2653 s) |
| [49526812901](https://github.com/buster14a/buster/actions/runs/49526812901) | after | cancelled / superseded-possible | yes | 12.017 | 10 | 271 | 268 | 3 | [152480404684](https://github.com/buster14a/buster/actions/runs/49526812901/job/152480404684) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 5 (regressions) | [152480404684](https://github.com/buster14a/buster/actions/runs/49526812901/job/152480404684) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 5 (regressions) (268 s) |
| [49417826183](https://github.com/buster14a/buster/actions/runs/49417826183) | before | cancelled / superseded-possible | yes | 11.433 | 10 | 205 | 203 | 2 | [152109975180](https://github.com/buster14a/buster/actions/runs/49417826183/job/152109975180) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) | [152109975180](https://github.com/buster14a/buster/actions/runs/49417826183/job/152109975180) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) (203 s) |
| [49176515937](https://github.com/buster14a/buster/actions/runs/49176515937) | before | success / na | yes | 6.150 | 23 | 374 | 369 | 5 | [151279309429](https://github.com/buster14a/buster/actions/runs/49176515937/job/151279309429) report | [151279309429](https://github.com/buster14a/buster/actions/runs/49176515937/job/151279309429) report (347 s) |
| [49526812268](https://github.com/buster14a/buster/actions/runs/49526812268) | after | cancelled / superseded-possible | yes | 8.300 | 23 | 276 | 274 | 2 | [152480401984](https://github.com/buster14a/buster/actions/runs/49526812268/job/152480401984) Hosted inputs with both down | [152480401984](https://github.com/buster14a/buster/actions/runs/49526812268/job/152480401984) Hosted inputs with both down (273 s) |
| [48135553040](https://github.com/buster14a/buster/actions/runs/48135553040) | before | success / na | yes | 8.883 | 27 | 288 | 283 | 5 | [147726098576](https://github.com/buster14a/buster/actions/runs/48135553040/job/147726098576) Mirror and upstream install the same tree | [147722950404](https://github.com/buster14a/buster/actions/runs/48135553040/job/147722950404) Hosted inputs with both down (276 s) |
| [49527606289](https://github.com/buster14a/buster/actions/runs/49527606289) | after | success / na | yes | 2.967 | 81 | 183 | 178 | 5 | [152483976816](https://github.com/buster14a/buster/actions/runs/49527606289/job/152483976816) Dry run against the repository | [152483976816](https://github.com/buster14a/buster/actions/runs/49527606289/job/152483976816) Dry run against the repository (98 s) |
| [49290622045](https://github.com/buster14a/buster/actions/runs/49290622045) | before | success / na | yes | 2.833 | 80 | 175 | 170 | 5 | [151657685701](https://github.com/buster14a/buster/actions/runs/49290622045/job/151657685701) Dry run against the repository | [151657685701](https://github.com/buster14a/buster/actions/runs/49290622045/job/151657685701) Dry run against the repository (90 s) |
| [49538538762](https://github.com/buster14a/buster/actions/runs/49538538762) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49515559181](https://github.com/buster14a/buster/actions/runs/49515559181) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49526812171](https://github.com/buster14a/buster/actions/runs/49526812171) | after | success / na | yes | 35.600 | 143 | 145 | 139 | 6 | [152481809920](https://github.com/buster14a/buster/actions/runs/49526812171/job/152481809920) Each item to exactly one qualifying racer | [152480450849](https://github.com/buster14a/buster/actions/runs/49526812171/job/152480450849) Vector draw 1, candidate 7 (Clang 23, race, O0) (130 s) |
| [49315829899](https://github.com/buster14a/buster/actions/runs/49315829899) | before | success / na | yes | 36.433 | 150 | 152 | 144 | 8 | [151747284416](https://github.com/buster14a/buster/actions/runs/49315829899/job/151747284416) Each item to exactly one qualifying racer | [151745559403](https://github.com/buster14a/buster/actions/runs/49315829899/job/151745559403) Vector draw 1, candidate 5 (Clang 23, race, O0) (133 s) |
| [49533386685](https://github.com/buster14a/buster/actions/runs/49533386685) | after | success / merged | yes | 64.700 | 130 | 273 | 266 | 7 | [152505863123](https://github.com/buster14a/buster/actions/runs/49533386685/job/152505863123) Coverage record | [152503815371](https://github.com/buster14a/buster/actions/runs/49533386685/job/152503815371) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 1 (fuzz) (181 s) |
| [49513054160](https://github.com/buster14a/buster/actions/runs/49513054160) | before | success / merged | yes | 319.133 | 148 | 1214 | 1204 | 10 | [152445097924](https://github.com/buster14a/buster/actions/runs/49513054160/job/152445097924) Coverage record | [152433090215](https://github.com/buster14a/buster/actions/runs/49513054160/job/152433090215) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 11 (Clang 23, none address thread memory, O3) (1109 s) |
| [49538730581](https://github.com/buster14a/buster/actions/runs/49538730581) | after | failure / na | yes | 13.817 | 123 | 216 | 204 | 12 | [152524007551](https://github.com/buster14a/buster/actions/runs/49538730581/job/152524007551) Coverage record | [152521905146](https://github.com/buster14a/buster/actions/runs/49538730581/job/152521905146) CI glue fixtures (122 s) |
| [49505986801](https://github.com/buster14a/buster/actions/runs/49505986801) | before | failure / na | yes | 36.817 | 148 | 526 | 516 | 10 | [152413414850](https://github.com/buster14a/buster/actions/runs/49505986801/job/152413414850) Coverage record | [152408705211](https://github.com/buster14a/buster/actions/runs/49505986801/job/152408705211) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 1 (Clang 23, none, O3) (434 s) |
| [43414375780](https://github.com/buster14a/buster/actions/runs/43414375780) | before | success / na | yes | 64.600 | 23 | 736 | 728 | 8 | [131854039521](https://github.com/buster14a/buster/actions/runs/43414375780/job/131854039521) Coverage record | [131848952868](https://github.com/buster14a/buster/actions/runs/43414375780/job/131848952868) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (635 s) |
| [41071226835](https://github.com/buster14a/buster/actions/runs/41071226835) | before | failure / na | yes | 548.767 | 34 | 5367 | 5362 | 5 | [124162621060](https://github.com/buster14a/buster/actions/runs/41071226835/job/124162621060) Build and execute on Ryzen 7 9700X | [124115608250](https://github.com/buster14a/buster/actions/runs/41071226835/job/124115608250) Tests on Ubuntu 26.04 (Clang 23, x86-64, memory, O3) (5358 s) |
| [49241802539](https://github.com/buster14a/buster/actions/runs/49241802539) | before | failure / na | yes | 428.450 | 58 | 2672 | 2655 | 17 | [151513694438](https://github.com/buster14a/buster/actions/runs/49241802539/job/151513694438) Coverage record | [151490511465](https://github.com/buster14a/buster/actions/runs/49241802539/job/151490511465) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2215 s) |
| [49518363421](https://github.com/buster14a/buster/actions/runs/49518363421) | after | failure / na | yes | 5.100 | 10 | 97 | 93 | 4 | [152451824990](https://github.com/buster14a/buster/actions/runs/49518363421/job/152451824990) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [152450928591](https://github.com/buster14a/buster/actions/runs/49518363421/job/152450928591) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 9 (regressions) (84 s) |
| [49353430401](https://github.com/buster14a/buster/actions/runs/49353430401) | before | success / na | yes | 45.317 | 13 | 1230 | 1225 | 5 | [151895783134](https://github.com/buster14a/buster/actions/runs/49353430401/job/151895783134) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151880648492](https://github.com/buster14a/buster/actions/runs/49353430401/job/151880648492) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) (1219 s) |
| [49153131548](https://github.com/buster14a/buster/actions/runs/49153131548) | before | success / na | yes | 0.367 | 23 | 24 | 22 | 2 | [151204369550](https://github.com/buster14a/buster/actions/runs/49153131548/job/151204369550) test | [151204369550](https://github.com/buster14a/buster/actions/runs/49153131548/job/151204369550) test (22 s) |
| [49518363412](https://github.com/buster14a/buster/actions/runs/49518363412) | after | success / na | yes | 8.733 | 28 | 282 | 278 | 4 | [152453821703](https://github.com/buster14a/buster/actions/runs/49518363412/job/152453821703) Mirror and upstream install the same tree | [152450928178](https://github.com/buster14a/buster/actions/runs/49518363412/job/152450928178) Hosted inputs with both down (272 s) |
| [47855393849](https://github.com/buster14a/buster/actions/runs/47855393849) | before | success / na | yes | 9.100 | 29 | 282 | 276 | 6 | [146758179574](https://github.com/buster14a/buster/actions/runs/47855393849/job/146758179574) Mirror and upstream install the same tree | [146754842773](https://github.com/buster14a/buster/actions/runs/47855393849/job/146754842773) Hosted inputs with both down (273 s) |
| [49526812143](https://github.com/buster14a/buster/actions/runs/49526812143) | after | success / na | yes | 3.017 | 70 | 186 | 181 | 5 | [152481129925](https://github.com/buster14a/buster/actions/runs/49526812143/job/152481129925) Dry run against the repository | [152481129925](https://github.com/buster14a/buster/actions/runs/49526812143/job/152481129925) Dry run against the repository (112 s) |
| [49267293745](https://github.com/buster14a/buster/actions/runs/49267293745) | before | success / na | yes | 3.033 | 64 | 188 | 182 | 6 | [151576905980](https://github.com/buster14a/buster/actions/runs/49267293745/job/151576905980) Prepare the cycle | [151576905980](https://github.com/buster14a/buster/actions/runs/49267293745/job/151576905980) Prepare the cycle (118 s) |
| [49538372012](https://github.com/buster14a/buster/actions/runs/49538372012) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49513062034](https://github.com/buster14a/buster/actions/runs/49513062034) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49296953289](https://github.com/buster14a/buster/actions/runs/49296953289) | before | success / na | yes | 36.867 | 150 | 152 | 146 | 6 | [151680373392](https://github.com/buster14a/buster/actions/runs/49296953289/job/151680373392) Each item to exactly one qualifying racer | [151678825669](https://github.com/buster14a/buster/actions/runs/49296953289/job/151678825669) Vector draw 1, candidate 2 (Clang 23, race, O0) (136 s) |
| [49532151581](https://github.com/buster14a/buster/actions/runs/49532151581) | after | cancelled / invalidated | yes | 65.150 | 125 | 329 | 321 | 8 | [152502062568](https://github.com/buster14a/buster/actions/runs/49532151581/job/152502062568) Coverage record | [152499543578](https://github.com/buster14a/buster/actions/runs/49532151581/job/152499543578) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 1 (fuzz) (201 s) |
| [49513051602](https://github.com/buster14a/buster/actions/runs/49513051602) | before | success / merged | yes | 320.517 | 133 | 1277 | 1266 | 11 | [152445742408](https://github.com/buster14a/buster/actions/runs/49513051602/job/152445742408) Coverage record | [152433152770](https://github.com/buster14a/buster/actions/runs/49513051602/job/152433152770) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 6 (Clang 23, none address thread memory, O3) (1164 s) |
| [49538439958](https://github.com/buster14a/buster/actions/runs/49538439958) | after | success / na | yes | 19.667 | 138 | 295 | 285 | 10 | [152523840623](https://github.com/buster14a/buster/actions/runs/49538439958/job/152523840623) Coverage record | [152521406400](https://github.com/buster14a/buster/actions/runs/49538439958/job/152521406400) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 4 (Clang 23, none, O3) (205 s) |
| [49505983039](https://github.com/buster14a/buster/actions/runs/49505983039) | before | failure / na | yes | 28.917 | 123 | 421 | 414 | 7 | [152412317424](https://github.com/buster14a/buster/actions/runs/49505983039/job/152412317424) Coverage record | [152408797573](https://github.com/buster14a/buster/actions/runs/49505983039/job/152408797573) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 11 (Clang 23, none, O3) (319 s) |
| [43414248419](https://github.com/buster14a/buster/actions/runs/43414248419) | before | success / na | yes | 70.217 | 20 | 935 | 929 | 6 | [131855137092](https://github.com/buster14a/buster/actions/runs/43414248419/job/131855137092) Coverage record | [131848567047](https://github.com/buster14a/buster/actions/runs/43414248419/job/131848567047) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (849 s) |
| [40892381626](https://github.com/buster14a/buster/actions/runs/40892381626) | before | success / na | yes | 47.833 | 37 | 3321 | 2020 | 1301 | [123545374033](https://github.com/buster14a/buster/actions/runs/40892381626/job/123545374033) Build and execute on Ryzen 7 9700X | [123512346739](https://github.com/buster14a/buster/actions/runs/40892381626/job/123512346739) Tests on Ubuntu 26.04 (Clang 23, x86-64) (1034 s) |
| [49241796933](https://github.com/buster14a/buster/actions/runs/49241796933) | before | failure / na | yes | 443.867 | 52 | 3006 | 2947 | 59 | [151516824741](https://github.com/buster14a/buster/actions/runs/49241796933/job/151516824741) Coverage record | [151490458918](https://github.com/buster14a/buster/actions/runs/49241796933/job/151490458918) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2508 s) |
| [49344308096](https://github.com/buster14a/buster/actions/runs/49344308096) | before | success / na | yes | 28.233 | 30 | 1668 | 1646 | 22 | [151868976035](https://github.com/buster14a/buster/actions/runs/49344308096/job/151868976035) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151848040991](https://github.com/buster14a/buster/actions/runs/49344308096/job/151848040991) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (1639 s) |
| [49117614526](https://github.com/buster14a/buster/actions/runs/49117614526) | before | success / na | yes | 0.333 | 22 | 23 | 20 | 3 | [151091406934](https://github.com/buster14a/buster/actions/runs/49117614526/job/151091406934) test | [151091406934](https://github.com/buster14a/buster/actions/runs/49117614526/job/151091406934) test (20 s) |
| [47559661812](https://github.com/buster14a/buster/actions/runs/47559661812) | before | success / na | yes | 9.217 | 34 | 281 | 276 | 5 | [145799131763](https://github.com/buster14a/buster/actions/runs/47559661812/job/145799131763) Mirror and upstream install the same tree | [145797764364](https://github.com/buster14a/buster/actions/runs/47559661812/job/145797764364) Hosted inputs with both down (272 s) |
| [49254600992](https://github.com/buster14a/buster/actions/runs/49254600992) | before | success / na | yes | 2.833 | 65 | 175 | 170 | 5 | [151533623069](https://github.com/buster14a/buster/actions/runs/49254600992/job/151533623069) Prepare the cycle | [151533623069](https://github.com/buster14a/buster/actions/runs/49254600992/job/151533623069) Prepare the cycle (105 s) |
| [49537857793](https://github.com/buster14a/buster/actions/runs/49537857793) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49512709155](https://github.com/buster14a/buster/actions/runs/49512709155) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622089](https://github.com/buster14a/buster/actions/runs/49290622089) | before | success / na | yes | 36.167 | 147 | 150 | 143 | 7 | [151658271339](https://github.com/buster14a/buster/actions/runs/49290622089/job/151658271339) Each item to exactly one qualifying racer | [151656870987](https://github.com/buster14a/buster/actions/runs/49290622089/job/151656870987) Vector draw 1, candidate 2 (Clang 23, race, O0) (131 s) |
| [49531852275](https://github.com/buster14a/buster/actions/runs/49531852275) | after | success / merged | yes | 67.433 | 116 | 314 | 304 | 10 | [152500972443](https://github.com/buster14a/buster/actions/runs/49531852275/job/152500972443) Coverage record | [152498457425](https://github.com/buster14a/buster/actions/runs/49531852275/job/152498457425) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 3 (fuzz) (222 s) |
| [49510960156](https://github.com/buster14a/buster/actions/runs/49510960156) | before | cancelled / invalidated | yes | 37.367 | 97 | 191 | 184 | 7 | [152427119483](https://github.com/buster14a/buster/actions/runs/49510960156/job/152427119483) Coverage record | [152425280727](https://github.com/buster14a/buster/actions/runs/49510960156/job/152425280727) CI glue fixtures (106 s) |
| [49537891853](https://github.com/buster14a/buster/actions/runs/49537891853) | after | success / na | yes | 13.633 | 113 | 216 | 205 | 11 | [152521039483](https://github.com/buster14a/buster/actions/runs/49537891853/job/152521039483) Coverage record | [152519585787](https://github.com/buster14a/buster/actions/runs/49537891853/job/152519585787) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (119 s) |
| [49505965637](https://github.com/buster14a/buster/actions/runs/49505965637) | before | failure / na | yes | 33.250 | 130 | 464 | 455 | 9 | [152412717200](https://github.com/buster14a/buster/actions/runs/49505965637/job/152412717200) Coverage record | [152408554438](https://github.com/buster14a/buster/actions/runs/49505965637/job/152408554438) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 1 (Clang 23, none, O3) (383 s) |
| [43414131920](https://github.com/buster14a/buster/actions/runs/43414131920) | before | success / na | yes | 62.983 | 20 | 821 | 811 | 10 | [131853852396](https://github.com/buster14a/buster/actions/runs/43414131920/job/131853852396) Coverage record | [131848129020](https://github.com/buster14a/buster/actions/runs/43414131920/job/131848129020) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (738 s) |
| [40703461771](https://github.com/buster14a/buster/actions/runs/40703461771) | before | success / na | yes | 15.500 | 5 | 932 | 930 | 2 | [122869172723](https://github.com/buster14a/buster/actions/runs/40703461771/job/122869172723) Build and execute on Ryzen 7 9700X | [122869172723](https://github.com/buster14a/buster/actions/runs/40703461771/job/122869172723) Build and execute on Ryzen 7 9700X (930 s) |
| [49240027287](https://github.com/buster14a/buster/actions/runs/49240027287) | before | cancelled / na | yes | 84.133 | 58 | 304 | 292 | 12 | [151486393478](https://github.com/buster14a/buster/actions/runs/49240027287/job/151486393478) Coverage record | [151484702161](https://github.com/buster14a/buster/actions/runs/49240027287/job/151484702161) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 33 (Clang 23, none address thread memory, O3) (187 s) |
| [49343159690](https://github.com/buster14a/buster/actions/runs/49343159690) | before | success / na | yes | 40.583 | 13 | 1117 | 1112 | 5 | [151857920141](https://github.com/buster14a/buster/actions/runs/49343159690/job/151857920141) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151843725171](https://github.com/buster14a/buster/actions/runs/49343159690/job/151843725171) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 6 (regressions) (1103 s) |
| [49114377725](https://github.com/buster14a/buster/actions/runs/49114377725) | before | success / na | yes | 0.383 | 24 | 26 | 23 | 3 | [151081197668](https://github.com/buster14a/buster/actions/runs/49114377725/job/151081197668) test | [151081197668](https://github.com/buster14a/buster/actions/runs/49114377725/job/151081197668) test (23 s) |
| [47543835540](https://github.com/buster14a/buster/actions/runs/47543835540) | before | success / na | yes | 8.333 | 28 | 285 | 281 | 4 | [145749294784](https://github.com/buster14a/buster/actions/runs/47543835540/job/145749294784) Mirror and upstream install the same tree | [145747872990](https://github.com/buster14a/buster/actions/runs/47543835540/job/145747872990) Hosted inputs with both down (276 s) |
| [49245347935](https://github.com/buster14a/buster/actions/runs/49245347935) | before | success / na | yes | 2.650 | 69 | 164 | 159 | 5 | [151502384684](https://github.com/buster14a/buster/actions/runs/49245347935/job/151502384684) Prepare the cycle | [151502384684](https://github.com/buster14a/buster/actions/runs/49245347935/job/151502384684) Prepare the cycle (90 s) |
| [49537249407](https://github.com/buster14a/buster/actions/runs/49537249407) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49512201204](https://github.com/buster14a/buster/actions/runs/49512201204) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806464](https://github.com/buster14a/buster/actions/runs/49241806464) | before | success / na | yes | 35.567 | 145 | 147 | 141 | 6 | [151491070740](https://github.com/buster14a/buster/actions/runs/49241806464/job/151491070740) Each item to exactly one qualifying racer | [151489936626](https://github.com/buster14a/buster/actions/runs/49241806464/job/151489936626) Vector draw 1, candidate 1 (Clang 23, race, O0) (130 s) |
| [49530203394](https://github.com/buster14a/buster/actions/runs/49530203394) | after | success / merged | yes | 80.633 | 76 | 410 | 402 | 8 | [152496183865](https://github.com/buster14a/buster/actions/runs/49530203394/job/152496183865) Coverage record | [152492882858](https://github.com/buster14a/buster/actions/runs/49530203394/job/152492882858) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) (305 s) |
| [49510421087](https://github.com/buster14a/buster/actions/runs/49510421087) | before | cancelled / invalidated | yes | 40.083 | 54 | 196 | 189 | 7 | [152425277123](https://github.com/buster14a/buster/actions/runs/49510421087/job/152425277123) Coverage record | [152423427404](https://github.com/buster14a/buster/actions/runs/49510421087/job/152423427404) CI glue fixtures (103 s) |
| [49537713646](https://github.com/buster14a/buster/actions/runs/49537713646) | after | success / na | yes | 13.467 | 102 | 222 | 212 | 10 | [152520493689](https://github.com/buster14a/buster/actions/runs/49537713646/job/152520493689) Coverage record | [152518970613](https://github.com/buster14a/buster/actions/runs/49537713646/job/152518970613) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 1 (Clang 23, none, O3) (126 s) |
| [49505955988](https://github.com/buster14a/buster/actions/runs/49505955988) | before | failure / na | yes | 24.700 | 148 | 357 | 342 | 15 | [152411511935](https://github.com/buster14a/buster/actions/runs/49505955988/job/152411511935) Coverage record | [152408629248](https://github.com/buster14a/buster/actions/runs/49505955988/job/152408629248) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 11 (Clang 23, none, O3) (253 s) |
| [43414059620](https://github.com/buster14a/buster/actions/runs/43414059620) | before | success / na | yes | 65.200 | 32 | 807 | 798 | 9 | [131853524594](https://github.com/buster14a/buster/actions/runs/43414059620/job/131853524594) Coverage record | [131847973149](https://github.com/buster14a/buster/actions/runs/43414059620/job/131847973149) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (717 s) |
| [40511803810](https://github.com/buster14a/buster/actions/runs/40511803810) | before | success / na | yes | 14.883 | 2731 | 3621 | 893 | 2728 | [122215379641](https://github.com/buster14a/buster/actions/runs/40511803810/job/122215379641) Build and execute on Ryzen 7 9700X | [122215379641](https://github.com/buster14a/buster/actions/runs/40511803810/job/122215379641) Build and execute on Ryzen 7 9700X (893 s) |
| [49239951557](https://github.com/buster14a/buster/actions/runs/49239951557) | before | cancelled / na | yes | 97.633 | 51 | 330 | 318 | 12 | [151486361486](https://github.com/buster14a/buster/actions/runs/49239951557/job/151486361486) Coverage record | [151484362842](https://github.com/buster14a/buster/actions/runs/49239951557/job/151484362842) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 4 (Clang 23, none address thread memory, O3) (220 s) |
| [49342206926](https://github.com/buster14a/buster/actions/runs/49342206926) | before | cancelled / superseded-possible | yes | 10.683 | 14 | 602 | 599 | 3 | [151840290645](https://github.com/buster14a/buster/actions/runs/49342206926/job/151840290645) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) | [151840290645](https://github.com/buster14a/buster/actions/runs/49342206926/job/151840290645) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (599 s) |
| [49112769995](https://github.com/buster14a/buster/actions/runs/49112769995) | before | success / na | yes | 0.367 | 23 | 24 | 22 | 2 | [151076126302](https://github.com/buster14a/buster/actions/runs/49112769995/job/151076126302) test | [151076126302](https://github.com/buster14a/buster/actions/runs/49112769995/job/151076126302) test (22 s) |
| [47539424638](https://github.com/buster14a/buster/actions/runs/47539424638) | before | success / na | yes | 8.467 | 25 | 281 | 277 | 4 | [145735534768](https://github.com/buster14a/buster/actions/runs/47539424638/job/145735534768) Mirror and upstream install the same tree | [145734113858](https://github.com/buster14a/buster/actions/runs/47539424638/job/145734113858) Hosted inputs with both down (273 s) |
| [49241806366](https://github.com/buster14a/buster/actions/runs/49241806366) | before | success / na | yes | 2.717 | 73 | 168 | 163 | 5 | [151490530083](https://github.com/buster14a/buster/actions/runs/49241806366/job/151490530083) Dry run against the repository | [151490530083](https://github.com/buster14a/buster/actions/runs/49241806366/job/151490530083) Dry run against the repository (90 s) |
| [49536672979](https://github.com/buster14a/buster/actions/runs/49536672979) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49511549578](https://github.com/buster14a/buster/actions/runs/49511549578) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131563](https://github.com/buster14a/buster/actions/runs/49153131563) | before | success / na | yes | 35.767 | 144 | 147 | 141 | 6 | [151205132542](https://github.com/buster14a/buster/actions/runs/49153131563/job/151205132542) Each item to exactly one qualifying racer | [151204393937](https://github.com/buster14a/buster/actions/runs/49153131563/job/151204393937) Vector draw 1, candidate 1 (Clang 23, race, O0) (129 s) |
| [49520776771](https://github.com/buster14a/buster/actions/runs/49520776771) | after | success / merged | yes | 317.550 | 124 | 1283 | 1273 | 10 | [152472555368](https://github.com/buster14a/buster/actions/runs/49520776771/job/152472555368) Coverage record | [152459960144](https://github.com/buster14a/buster/actions/runs/49520776771/job/152459960144) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 3 (Clang 23, none address thread memory, O3) (1181 s) |
| [49510320456](https://github.com/buster14a/buster/actions/runs/49510320456) | before | cancelled / invalidated | yes | 38.433 | 104 | 205 | 199 | 6 | [152425010897](https://github.com/buster14a/buster/actions/runs/49510320456/job/152425010897) Coverage record | [152423072715](https://github.com/buster14a/buster/actions/runs/49510320456/job/152423072715) CI glue fixtures (111 s) |
| [49537160481](https://github.com/buster14a/buster/actions/runs/49537160481) | after | success / na | yes | 14.217 | 147 | 236 | 198 | 38 | [152518658087](https://github.com/buster14a/buster/actions/runs/49537160481/job/152518658087) Coverage record | [152517167471](https://github.com/buster14a/buster/actions/runs/49537160481/job/152517167471) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 12 (Clang 23, none, O3) (122 s) |
| [49505927549](https://github.com/buster14a/buster/actions/runs/49505927549) | before | failure / na | yes | 41.567 | 137 | 667 | 656 | 11 | [152414635783](https://github.com/buster14a/buster/actions/runs/49505927549/job/152414635783) Coverage record | [152408496058](https://github.com/buster14a/buster/actions/runs/49505927549/job/152408496058) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 7 (Clang 23, none, O3) (573 s) |
| [43413956687](https://github.com/buster14a/buster/actions/runs/43413956687) | before | success / na | yes | 64.583 | 19 | 776 | 767 | 9 | [131852972069](https://github.com/buster14a/buster/actions/runs/43413956687/job/131852972069) Coverage record | [131847516353](https://github.com/buster14a/buster/actions/runs/43413956687/job/131847516353) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (702 s) |
| [40339586081](https://github.com/buster14a/buster/actions/runs/40339586081) | before | success / na | yes | 15.133 | 537 | 1412 | 908 | 504 | [121630301793](https://github.com/buster14a/buster/actions/runs/40339586081/job/121630301793) Build and execute on Ryzen 7 9700X | [121630301793](https://github.com/buster14a/buster/actions/runs/40339586081/job/121630301793) Build and execute on Ryzen 7 9700X (908 s) |
| [49188940416](https://github.com/buster14a/buster/actions/runs/49188940416) | before | failure / na | yes | 21.033 | 1209 | 1242 | 1233 | 9 | [151326825893](https://github.com/buster14a/buster/actions/runs/49188940416/job/151326825893) Coverage record | [151319420425](https://github.com/buster14a/buster/actions/runs/49188940416/job/151319420425) prepare-zen5 / prepare (1148 s) |
| [49327922615](https://github.com/buster14a/buster/actions/runs/49327922615) | before | success / na | yes | 32.567 | 31 | 1931 | 1907 | 24 | [151813883608](https://github.com/buster14a/buster/actions/runs/49327922615/job/151813883608) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151789001685](https://github.com/buster14a/buster/actions/runs/49327922615/job/151789001685) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (1899 s) |
| [49108386187](https://github.com/buster14a/buster/actions/runs/49108386187) | before | success / na | yes | 0.400 | 24 | 26 | 24 | 2 | [151062215454](https://github.com/buster14a/buster/actions/runs/49108386187/job/151062215454) test | [151062215454](https://github.com/buster14a/buster/actions/runs/49108386187/job/151062215454) test (24 s) |
| [47537099640](https://github.com/buster14a/buster/actions/runs/47537099640) | before | success / na | yes | 8.267 | 43 | 297 | 278 | 19 | [145728294816](https://github.com/buster14a/buster/actions/runs/47537099640/job/145728294816) Mirror and upstream install the same tree | [145726929941](https://github.com/buster14a/buster/actions/runs/47537099640/job/145726929941) Hosted inputs with both down (275 s) |
| [49231669888](https://github.com/buster14a/buster/actions/runs/49231669888) | before | success / na | yes | 2.617 | 78 | 163 | 157 | 6 | [151457388978](https://github.com/buster14a/buster/actions/runs/49231669888/job/151457388978) Prepare the cycle | [151457388978](https://github.com/buster14a/buster/actions/runs/49231669888/job/151457388978) Prepare the cycle (80 s) |
| [49536166307](https://github.com/buster14a/buster/actions/runs/49536166307) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49511018810](https://github.com/buster14a/buster/actions/runs/49511018810) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614509](https://github.com/buster14a/buster/actions/runs/49117614509) | before | success / na | yes | 36.033 | 146 | 149 | 143 | 6 | [151092145690](https://github.com/buster14a/buster/actions/runs/49117614509/job/151092145690) Each item to exactly one qualifying racer | [151091436247](https://github.com/buster14a/buster/actions/runs/49117614509/job/151091436247) Vector draw 1, candidate 2 (Clang 23, race, O0) (131 s) |
| [49519763386](https://github.com/buster14a/buster/actions/runs/49519763386) | after | success / merged | yes | 307.300 | 55 | 1163 | 1154 | 9 | [152467818387](https://github.com/buster14a/buster/actions/runs/49519763386/job/152467818387) Coverage record | [152456488405](https://github.com/buster14a/buster/actions/runs/49519763386/job/152456488405) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 29 (Clang 23, none address thread memory, O3) (1055 s) |
| [49509612380](https://github.com/buster14a/buster/actions/runs/49509612380) | before | cancelled / invalidated | yes | 49.867 | 128 | 239 | 232 | 7 | [152422878299](https://github.com/buster14a/buster/actions/runs/49509612380/job/152422878299) Coverage record | [152420621637](https://github.com/buster14a/buster/actions/runs/49509612380/job/152420621637) CI glue fixtures (135 s) |
| [49537156847](https://github.com/buster14a/buster/actions/runs/49537156847) | after | cancelled / superseded-possible | yes | 0.367 | 10 | 30 | 22 | 8 | [152516477592](https://github.com/buster14a/buster/actions/runs/49537156847/job/152516477592) Coverage record | [152516477592](https://github.com/buster14a/buster/actions/runs/49537156847/job/152516477592) Coverage record (16 s) |
| [49505915818](https://github.com/buster14a/buster/actions/runs/49505915818) | before | failure / na | yes | 32.350 | 98 | 468 | 458 | 10 | [152412569046](https://github.com/buster14a/buster/actions/runs/49505915818/job/152412569046) Coverage record | [152408436644](https://github.com/buster14a/buster/actions/runs/49505915818/job/152408436644) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 5 (Clang 23, none, O3) (379 s) |
| [43413689371](https://github.com/buster14a/buster/actions/runs/43413689371) | before | success / na | yes | 68.617 | 18 | 845 | 837 | 8 | [131852571067](https://github.com/buster14a/buster/actions/runs/43413689371/job/131852571067) Coverage record | [131846756557](https://github.com/buster14a/buster/actions/runs/43413689371/job/131846756557) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (751 s) |
| [40194090899](https://github.com/buster14a/buster/actions/runs/40194090899) | before | success / na | yes | 14.083 | 467 | 1275 | 845 | 430 | [121171101773](https://github.com/buster14a/buster/actions/runs/40194090899/job/121171101773) Build and execute on Ryzen 7 9700X | [121171101773](https://github.com/buster14a/buster/actions/runs/40194090899/job/121171101773) Build and execute on Ryzen 7 9700X (845 s) |
| [49163645599](https://github.com/buster14a/buster/actions/runs/49163645599) | before | success / na | yes | 422.883 | 56 | 2223 | 2214 | 9 | [151250712241](https://github.com/buster14a/buster/actions/runs/49163645599/job/151250712241) Coverage record | [151238509796](https://github.com/buster14a/buster/actions/runs/49163645599/job/151238509796) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 3 (sqlite-full) (2121 s) |
| [49324386966](https://github.com/buster14a/buster/actions/runs/49324386966) | before | cancelled / superseded-possible | yes | 16.917 | 29 | 992 | 973 | 19 | [151776333833](https://github.com/buster14a/buster/actions/runs/49324386966/job/151776333833) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) | [151776333833](https://github.com/buster14a/buster/actions/runs/49324386966/job/151776333833) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (973 s) |
| [49039563378](https://github.com/buster14a/buster/actions/runs/49039563378) | before | success / na | yes | 6.017 | 21 | 365 | 361 | 4 | [150842576545](https://github.com/buster14a/buster/actions/runs/49039563378/job/150842576545) report | [150842576545](https://github.com/buster14a/buster/actions/runs/49039563378/job/150842576545) report (341 s) |
| [47536671728](https://github.com/buster14a/buster/actions/runs/47536671728) | before | cancelled / superseded-possible | yes | 8.550 | 25 | 278 | 275 | 3 | [145725539187](https://github.com/buster14a/buster/actions/runs/47536671728/job/145725539187) Hosted inputs with both down | [145725539187](https://github.com/buster14a/buster/actions/runs/47536671728/job/145725539187) Hosted inputs with both down (275 s) |
| [49220519808](https://github.com/buster14a/buster/actions/runs/49220519808) | before | success / na | yes | 3.917 | 69 | 245 | 235 | 10 | [151421908868](https://github.com/buster14a/buster/actions/runs/49220519808/job/151421908868) Measure inside the window | [151421319199](https://github.com/buster14a/buster/actions/runs/49220519808/job/151421319199) Prepare the cycle (84 s) |
| [49535835352](https://github.com/buster14a/buster/actions/runs/49535835352) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49510942696](https://github.com/buster14a/buster/actions/runs/49510942696) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377762](https://github.com/buster14a/buster/actions/runs/49114377762) | before | success / na | yes | 35.950 | 149 | 152 | 145 | 7 | [151081946553](https://github.com/buster14a/buster/actions/runs/49114377762/job/151081946553) Each item to exactly one qualifying racer | [151081230457](https://github.com/buster14a/buster/actions/runs/49114377762/job/151081230457) Vector draw 1, candidate 6 (Clang 23, race, O0) (133 s) |
| [49519762481](https://github.com/buster14a/buster/actions/runs/49519762481) | after | success / merged | yes | 308.567 | 136 | 1212 | 1203 | 9 | [152468312153](https://github.com/buster14a/buster/actions/runs/49519762481/job/152468312153) Coverage record | [152456380479](https://github.com/buster14a/buster/actions/runs/49519762481/job/152456380479) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 1 (fuzz) (1115 s) |
| [49509611188](https://github.com/buster14a/buster/actions/runs/49509611188) | before | cancelled / invalidated | yes | 52.550 | 125 | 234 | 226 | 8 | [152422828655](https://github.com/buster14a/buster/actions/runs/49509611188/job/152422828655) Coverage record | [152420618087](https://github.com/buster14a/buster/actions/runs/49509611188/job/152420618087) Clang Static Analyzer (135 s) |
| [49535214940](https://github.com/buster14a/buster/actions/runs/49535214940) | after | success / na | yes | 13.600 | 94 | 209 | 202 | 7 | [152511624599](https://github.com/buster14a/buster/actions/runs/49535214940/job/152511624599) Coverage record | [152510148713](https://github.com/buster14a/buster/actions/runs/49535214940/job/152510148713) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 8 (Clang 23, none, O3) (120 s) |
| [49497933128](https://github.com/buster14a/buster/actions/runs/49497933128) | before | success / na | yes | 40.900 | 133 | 610 | 599 | 11 | [152386366971](https://github.com/buster14a/buster/actions/runs/49497933128/job/152386366971) Coverage record | [152381268552](https://github.com/buster14a/buster/actions/runs/49497933128/job/152381268552) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 11 (Clang 23, none, O3) (512 s) |
| [43394543303](https://github.com/buster14a/buster/actions/runs/43394543303) | before | success / na | yes | 68.833 | 21 | 845 | 836 | 9 | [131788110283](https://github.com/buster14a/buster/actions/runs/43394543303/job/131788110283) Coverage record | [131782635146](https://github.com/buster14a/buster/actions/runs/43394543303/job/131782635146) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (761 s) |
| [49048888888](https://github.com/buster14a/buster/actions/runs/49048888888) | before | failure / na | yes | 41.667 | 1189 | 2501 | 2472 | 29 | [150884937931](https://github.com/buster14a/buster/actions/runs/49048888888/job/150884937931) Coverage record | [150873052086](https://github.com/buster14a/buster/actions/runs/49048888888/job/150873052086) prepare-zen5 / prepare (1090 s) |
| [49323179496](https://github.com/buster14a/buster/actions/runs/49323179496) | before | cancelled / superseded-possible | yes | 6.400 | 28 | 347 | 328 | 19 | [151772000340](https://github.com/buster14a/buster/actions/runs/49323179496/job/151772000340) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) | [151772000340](https://github.com/buster14a/buster/actions/runs/49323179496/job/151772000340) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (328 s) |
| [48908358184](https://github.com/buster14a/buster/actions/runs/48908358184) | before | success / na | yes | 7.750 | 26 | 470 | 465 | 5 | [150417221938](https://github.com/buster14a/buster/actions/runs/48908358184/job/150417221938) report | [150417221938](https://github.com/buster14a/buster/actions/runs/48908358184/job/150417221938) report (440 s) |
| [46692160381](https://github.com/buster14a/buster/actions/runs/46692160381) | before | success / na | yes | 9.383 | 32 | 284 | 280 | 4 | [142805584773](https://github.com/buster14a/buster/actions/runs/46692160381/job/142805584773) Mirror and upstream install the same tree | [142802205973](https://github.com/buster14a/buster/actions/runs/46692160381/job/142802205973) Hosted inputs with both down (274 s) |
| [49175476914](https://github.com/buster14a/buster/actions/runs/49175476914) | before | success / na | yes | 3.917 | 8938 | 9103 | 235 | 8868 | [151328118535](https://github.com/buster14a/buster/actions/runs/49175476914/job/151328118535) Measure inside the window | [151327611678](https://github.com/buster14a/buster/actions/runs/49175476914/job/151327611678) Prepare the cycle (82 s) |
| [49535642694](https://github.com/buster14a/buster/actions/runs/49535642694) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49510421625](https://github.com/buster14a/buster/actions/runs/49510421625) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769937](https://github.com/buster14a/buster/actions/runs/49112769937) | before | success / na | yes | 36.433 | 149 | 150 | 144 | 6 | [151076867533](https://github.com/buster14a/buster/actions/runs/49112769937/job/151076867533) Each item to exactly one qualifying racer | [151076152071](https://github.com/buster14a/buster/actions/runs/49112769937/job/151076152071) Vector draw 1, candidate 1 (Clang 23, race, O0) (135 s) |
| [49517725693](https://github.com/buster14a/buster/actions/runs/49517725693) | after | cancelled / invalidated | yes | 242.167 | 54 | 784 | 777 | 7 | [152456871885](https://github.com/buster14a/buster/actions/runs/49517725693/job/152456871885) Coverage record | [152449419783](https://github.com/buster14a/buster/actions/runs/49517725693/job/152449419783) Tests on Ubuntu 26.04 (native, none, O3) / Vector draw 1, candidate 6 (Clang 23, none, O3) (646 s) |
| [49509604836](https://github.com/buster14a/buster/actions/runs/49509604836) | before | success / merged | yes | 303.733 | 146 | 1154 | 1144 | 10 | [152432285543](https://github.com/buster14a/buster/actions/runs/49509604836/job/152432285543) Coverage record | [152421145290](https://github.com/buster14a/buster/actions/runs/49509604836/job/152421145290) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 29 (Clang 23, none address thread memory, O3) (1047 s) |
| [49535000593](https://github.com/buster14a/buster/actions/runs/49535000593) | after | success / na | yes | 13.617 | 110 | 212 | 202 | 10 | [152510895047](https://github.com/buster14a/buster/actions/runs/49535000593/job/152510895047) Coverage record | [152509446414](https://github.com/buster14a/buster/actions/runs/49535000593/job/152509446414) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 12 (Clang 23, none, O3) (117 s) |
| [49497231137](https://github.com/buster14a/buster/actions/runs/49497231137) | before | success / na | yes | 45.033 | 164 | 724 | 714 | 10 | [152385008618](https://github.com/buster14a/buster/actions/runs/49497231137/job/152385008618) Coverage record | [152378847220](https://github.com/buster14a/buster/actions/runs/49497231137/job/152378847220) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 3 (Clang 23, none, O3) (617 s) |
| [43392418175](https://github.com/buster14a/buster/actions/runs/43392418175) | before | success / na | yes | 66.333 | 21 | 806 | 797 | 9 | [131780833081](https://github.com/buster14a/buster/actions/runs/43392418175/job/131780833081) Coverage record | [131775728489](https://github.com/buster14a/buster/actions/runs/43392418175/job/131775728489) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 2 of 4) (724 s) |
| [49025876740](https://github.com/buster14a/buster/actions/runs/49025876740) | before | failure / na | yes | 443.917 | 60 | 3024 | 3015 | 9 | [150814416425](https://github.com/buster14a/buster/actions/runs/49025876740/job/150814416425) Coverage record | [150798525655](https://github.com/buster14a/buster/actions/runs/49025876740/job/150798525655) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 1 (sqlite-full) (2920 s) |
| [49321507460](https://github.com/buster14a/buster/actions/runs/49321507460) | before | cancelled / superseded-possible | yes | 8.550 | 13 | 473 | 470 | 3 | [151765789856](https://github.com/buster14a/buster/actions/runs/49321507460/job/151765789856) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) | [151765789856](https://github.com/buster14a/buster/actions/runs/49321507460/job/151765789856) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (469 s) |
| [48683063480](https://github.com/buster14a/buster/actions/runs/48683063480) | before | success / na | yes | 6.017 | 26 | 367 | 361 | 6 | [149638887095](https://github.com/buster14a/buster/actions/runs/48683063480/job/149638887095) report | [149638887095](https://github.com/buster14a/buster/actions/runs/48683063480/job/149638887095) report (337 s) |
| [46677710681](https://github.com/buster14a/buster/actions/runs/46677710681) | before | success / na | yes | 12.483 | 28 | 323 | 321 | 2 | [142753270619](https://github.com/buster14a/buster/actions/runs/46677710681/job/142753270619) A shard's setup with Ubuntu's mirrors, GitHub's sources and Lua down | [142750092477](https://github.com/buster14a/buster/actions/runs/46677710681/job/142750092477) Hosted inputs with both down (274 s) |
| [49153151622](https://github.com/buster14a/buster/actions/runs/49153151622) | before | success / na | yes | 357.250 | 80 | 21444 | 21435 | 9 | [151318462800](https://github.com/buster14a/buster/actions/runs/49153151622/job/151318462800) Measure inside the window | [151204897099](https://github.com/buster14a/buster/actions/runs/49153151622/job/151204897099) Prepare the cycle (19965 s) |
| [49535541249](https://github.com/buster14a/buster/actions/runs/49535541249) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49510330214](https://github.com/buster14a/buster/actions/runs/49510330214) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386199](https://github.com/buster14a/buster/actions/runs/49108386199) | before | success / na | yes | 36.533 | 150 | 152 | 145 | 7 | [151062937996](https://github.com/buster14a/buster/actions/runs/49108386199/job/151062937996) Each item to exactly one qualifying racer | [151062240614](https://github.com/buster14a/buster/actions/runs/49108386199/job/151062240614) Vector draw 1, candidate 5 (Clang 23, race, O0) (135 s) |
| [49507193748](https://github.com/buster14a/buster/actions/runs/49507193748) | before | cancelled / invalidated | yes | 52.317 | 134 | 230 | 224 | 6 | [152414489050](https://github.com/buster14a/buster/actions/runs/49507193748/job/152414489050) Coverage record | [152412286039](https://github.com/buster14a/buster/actions/runs/49507193748/job/152412286039) CI glue fixtures (141 s) |
| [49533958867](https://github.com/buster14a/buster/actions/runs/49533958867) | after | success / na | partial/unknown | 45.483 | 120 | unknown | unknown | unknown | [152507113053](https://github.com/buster14a/buster/actions/runs/49533958867/job/152507113053) Coverage record | [152505250557](https://github.com/buster14a/buster/actions/runs/49533958867/job/152505250557) Reuse evidence and hardware admission (1927 s+) |
| [49493916596](https://github.com/buster14a/buster/actions/runs/49493916596) | before | success / na | yes | 39.433 | 137 | 617 | 608 | 9 | [152372473230](https://github.com/buster14a/buster/actions/runs/49493916596/job/152372473230) Coverage record | [152367501841](https://github.com/buster14a/buster/actions/runs/49493916596/job/152367501841) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 3 (Clang 23, none, O3) (528 s) |
| [43390874042](https://github.com/buster14a/buster/actions/runs/43390874042) | before | success / na | yes | 66.483 | 20 | 909 | 900 | 9 | [131776572217](https://github.com/buster14a/buster/actions/runs/43390874042/job/131776572217) Coverage record | [131770693098](https://github.com/buster14a/buster/actions/runs/43390874042/job/131770693098) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (822 s) |
| [48910009570](https://github.com/buster14a/buster/actions/runs/48910009570) | before | failure / na | yes | 40.767 | 1113 | 2421 | 2396 | 25 | [150437895111](https://github.com/buster14a/buster/actions/runs/48910009570/job/150437895111) Coverage record | [150422829797](https://github.com/buster14a/buster/actions/runs/48910009570/job/150422829797) prepare-zen5 / prepare (1022 s) |
| [49315830454](https://github.com/buster14a/buster/actions/runs/49315830454) | before | success / na | yes | 25.367 | 11 | 1487 | 1483 | 4 | [151764644005](https://github.com/buster14a/buster/actions/runs/49315830454/job/151764644005) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151745501867](https://github.com/buster14a/buster/actions/runs/49315830454/job/151745501867) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (1477 s) |
| [48423313196](https://github.com/buster14a/buster/actions/runs/48423313196) | before | success / na | yes | 5.250 | 24 | 319 | 315 | 4 | [148730405613](https://github.com/buster14a/buster/actions/runs/48423313196/job/148730405613) report | [148730405613](https://github.com/buster14a/buster/actions/runs/48423313196/job/148730405613) report (291 s) |
| [46665680636](https://github.com/buster14a/buster/actions/runs/46665680636) | before | success / na | yes | 12.150 | 37 | 481 | 458 | 23 | [142710195948](https://github.com/buster14a/buster/actions/runs/46665680636/job/142710195948) Mirror and upstream install the same tree | [142707038786](https://github.com/buster14a/buster/actions/runs/46665680636/job/142707038786) Hosted inputs with both down (275 s) |
| [49153131579](https://github.com/buster14a/buster/actions/runs/49153131579) | before | success / na | yes | 2.283 | 62 | 140 | 137 | 3 | [151204728414](https://github.com/buster14a/buster/actions/runs/49153131579/job/151204728414) Dry run against the repository | [151204728414](https://github.com/buster14a/buster/actions/runs/49153131579/job/151204728414) Dry run against the repository (75 s) |
| [49535205331](https://github.com/buster14a/buster/actions/runs/49535205331) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49510313375](https://github.com/buster14a/buster/actions/runs/49510313375) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48344358670](https://github.com/buster14a/buster/actions/runs/48344358670) | before | success / na | yes | 36.467 | 152 | 155 | 149 | 6 | [148449022863](https://github.com/buster14a/buster/actions/runs/48344358670/job/148449022863) Each item to exactly one qualifying racer | [148447272864](https://github.com/buster14a/buster/actions/runs/48344358670/job/148447272864) Vector draw 1, candidate 10 (Clang 23, race, O0) (134 s) |
| [49506940690](https://github.com/buster14a/buster/actions/runs/49506940690) | before | cancelled / invalidated | yes | 34.517 | 88 | 183 | 175 | 8 | [152413169148](https://github.com/buster14a/buster/actions/runs/49506940690/job/152413169148) Coverage record | [152411393478](https://github.com/buster14a/buster/actions/runs/49506940690/job/152411393478) CI glue fixtures (96 s) |
| [49532642911](https://github.com/buster14a/buster/actions/runs/49532642911) | after | success / na | yes | 14.250 | 94 | 249 | 239 | 10 | [152503005602](https://github.com/buster14a/buster/actions/runs/49532642911/job/152503005602) Coverage record | [152501253917](https://github.com/buster14a/buster/actions/runs/49532642911/job/152501253917) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 12 (Clang 23, none, O3) (150 s) |
| [49490059955](https://github.com/buster14a/buster/actions/runs/49490059955) | before | failure / na | yes | 37.200 | 151 | 558 | 549 | 9 | [152358891342](https://github.com/buster14a/buster/actions/runs/49490059955/job/152358891342) Coverage record | [152354688170](https://github.com/buster14a/buster/actions/runs/49490059955/job/152354688170) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 10 (Clang 23, none, O3) (467 s) |
| [43323329136](https://github.com/buster14a/buster/actions/runs/43323329136) | before | success / na | yes | 65.233 | 18 | 771 | 763 | 8 | [131555773296](https://github.com/buster14a/buster/actions/runs/43323329136/job/131555773296) Coverage record | [131549927703](https://github.com/buster14a/buster/actions/runs/43323329136/job/131549927703) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (692 s) |
| [48875251074](https://github.com/buster14a/buster/actions/runs/48875251074) | before | success / na | yes | 429.367 | 48 | 2263 | 2253 | 10 | [150324570972](https://github.com/buster14a/buster/actions/runs/48875251074/job/150324570972) Coverage record | [150302748091](https://github.com/buster14a/buster/actions/runs/48875251074/job/150302748091) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2169 s) |
| [49290622121](https://github.com/buster14a/buster/actions/runs/49290622121) | before | success / na | yes | 31.267 | 12 | 1844 | 1839 | 5 | [151676700164](https://github.com/buster14a/buster/actions/runs/49290622121/job/151676700164) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151656817472](https://github.com/buster14a/buster/actions/runs/49290622121/job/151656817472) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) (1831 s) |
| [48145600082](https://github.com/buster14a/buster/actions/runs/48145600082) | before | success / na | yes | 5.583 | 23 | 339 | 335 | 4 | [147758892031](https://github.com/buster14a/buster/actions/runs/48145600082/job/147758892031) report | [147758892031](https://github.com/buster14a/buster/actions/runs/48145600082/job/147758892031) report (311 s) |
| [46665527708](https://github.com/buster14a/buster/actions/runs/46665527708) | before | cancelled / superseded-possible | yes | 4.000 | 27 | 66 | 63 | 3 | [142706299100](https://github.com/buster14a/buster/actions/runs/46665527708/job/142706299100) Hosted inputs with both down | [142706299100](https://github.com/buster14a/buster/actions/runs/46665527708/job/142706299100) Hosted inputs with both down (63 s) |
| [49140153576](https://github.com/buster14a/buster/actions/runs/49140153576) | before | success / na | yes | 2.833 | 70 | 177 | 170 | 7 | [151163358686](https://github.com/buster14a/buster/actions/runs/49140153576/job/151163358686) Prepare the cycle | [151163358686](https://github.com/buster14a/buster/actions/runs/49140153576/job/151163358686) Prepare the cycle (101 s) |
| [49534536528](https://github.com/buster14a/buster/actions/runs/49534536528) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49510304908](https://github.com/buster14a/buster/actions/runs/49510304908) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48148016599](https://github.com/buster14a/buster/actions/runs/48148016599) | before | success / na | yes | 36.983 | 152 | 154 | 147 | 7 | [147768833732](https://github.com/buster14a/buster/actions/runs/48148016599/job/147768833732) Each item to exactly one qualifying racer | [147767248697](https://github.com/buster14a/buster/actions/runs/48148016599/job/147767248697) Vector draw 1, candidate 15 (Clang 23, race, O0) (137 s) |
| [49506935496](https://github.com/buster14a/buster/actions/runs/49506935496) | before | cancelled / invalidated | yes | 277.933 | 148 | 970 | 962 | 8 | [152421243311](https://github.com/buster14a/buster/actions/runs/49506935496/job/152421243311) Coverage record | [152411964127](https://github.com/buster14a/buster/actions/runs/49506935496/job/152411964127) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 3 (fuzz) (839 s) |
| [49530292426](https://github.com/buster14a/buster/actions/runs/49530292426) | after | success / na | yes | 39.233 | 150 | 660 | 651 | 9 | [152498797168](https://github.com/buster14a/buster/actions/runs/49530292426/job/152498797168) Coverage record | [152493219972](https://github.com/buster14a/buster/actions/runs/49530292426/job/152493219972) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 1 (Clang 23, none, O3) (554 s) |
| [49479268922](https://github.com/buster14a/buster/actions/runs/49479268922) | before | success / na | yes | 40.650 | 124 | 644 | 635 | 9 | [152323387420](https://github.com/buster14a/buster/actions/runs/49479268922/job/152323387420) Coverage record | [152318805909](https://github.com/buster14a/buster/actions/runs/49479268922/job/152318805909) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (554 s) |
| [43322259347](https://github.com/buster14a/buster/actions/runs/43322259347) | before | success / na | yes | 63.017 | 27 | 797 | 787 | 10 | [131552478795](https://github.com/buster14a/buster/actions/runs/43322259347/job/131552478795) Coverage record | [131546324229](https://github.com/buster14a/buster/actions/runs/43322259347/job/131546324229) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (707 s) |
| [48696122886](https://github.com/buster14a/buster/actions/runs/48696122886) | before | failure / na | yes | 457.983 | 55 | 3837 | 3806 | 31 | [149711520880](https://github.com/buster14a/buster/actions/runs/48696122886/job/149711520880) Coverage record | [149684206424](https://github.com/buster14a/buster/actions/runs/48696122886/job/149684206424) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 3 (sqlite-full) (2137 s) |
| [49249473526](https://github.com/buster14a/buster/actions/runs/49249473526) | before | success / na | yes | 28.400 | 29 | 1665 | 1644 | 21 | [151531795453](https://github.com/buster14a/buster/actions/runs/49249473526/job/151531795453) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector row verdict (regressions) | [151515784929](https://github.com/buster14a/buster/actions/runs/49249473526/job/151515784929) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (1636 s) |
| [48145093285](https://github.com/buster14a/buster/actions/runs/48145093285) | before | success / na | yes | 0.400 | 24 | 27 | 24 | 3 | [147756801937](https://github.com/buster14a/buster/actions/runs/48145093285/job/147756801937) test | [147756801937](https://github.com/buster14a/buster/actions/runs/48145093285/job/147756801937) test (24 s) |
| [46654897247](https://github.com/buster14a/buster/actions/runs/46654897247) | before | success / na | yes | 9.050 | 26 | 284 | 280 | 4 | [142671445449](https://github.com/buster14a/buster/actions/runs/46654897247/job/142671445449) Mirror and upstream install the same tree | [142668591766](https://github.com/buster14a/buster/actions/runs/46654897247/job/142668591766) Hosted inputs with both down (275 s) |
| [49120770377](https://github.com/buster14a/buster/actions/runs/49120770377) | before | success / na | yes | 2.717 | 67 | 168 | 163 | 5 | [151101706520](https://github.com/buster14a/buster/actions/runs/49120770377/job/151101706520) Prepare the cycle | [151101706520](https://github.com/buster14a/buster/actions/runs/49120770377/job/151101706520) Prepare the cycle (96 s) |
| [49534179147](https://github.com/buster14a/buster/actions/runs/49534179147) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49509842712](https://github.com/buster14a/buster/actions/runs/49509842712) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48147015600](https://github.com/buster14a/buster/actions/runs/48147015600) | before | success / na | yes | 37.333 | 155 | 157 | 150 | 7 | [147765307797](https://github.com/buster14a/buster/actions/runs/48147015600/job/147765307797) Each item to exactly one qualifying racer | [147763679333](https://github.com/buster14a/buster/actions/runs/48147015600/job/147763679333) Vector draw 1, candidate 10 (Clang 23, race, O0) (141 s) |
| [49506931707](https://github.com/buster14a/buster/actions/runs/49506931707) | before | cancelled / invalidated | yes | 255.750 | 179 | 896 | 890 | 6 | [152420450650](https://github.com/buster14a/buster/actions/runs/49506931707/job/152420450650) Coverage record | [152411965150](https://github.com/buster14a/buster/actions/runs/49506931707/job/152411965150) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 1 (fuzz) (767 s) |
| [49529524019](https://github.com/buster14a/buster/actions/runs/49529524019) | after | success / na | yes | 43.400 | 151 | 707 | 698 | 9 | [152496812967](https://github.com/buster14a/buster/actions/runs/49529524019/job/152496812967) Coverage record | [152490433605](https://github.com/buster14a/buster/actions/runs/49529524019/job/152490433605) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 2 (Clang 23, none, O3) (614 s) |
| [49450362171](https://github.com/buster14a/buster/actions/runs/49450362171) | before | failure / na | yes | 26.617 | 162 | 414 | 370 | 44 | [152225024762](https://github.com/buster14a/buster/actions/runs/49450362171/job/152225024762) Coverage record | [152222659735](https://github.com/buster14a/buster/actions/runs/49450362171/job/152222659735) Tests on Ubuntu 26.04 (vector, none, O3) / Vector draw 1, candidate 4 (Clang 23, none, O3) (287 s) |
| [43322057491](https://github.com/buster14a/buster/actions/runs/43322057491) | before | success / na | yes | 66.367 | 19 | 897 | 887 | 10 | [131552632877](https://github.com/buster14a/buster/actions/runs/43322057491/job/131552632877) Coverage record | [131545643653](https://github.com/buster14a/buster/actions/runs/43322057491/job/131545643653) Tests on Ubuntu 26.04 (native, none, O3) / Tests on Ubuntu 26.04 (Clang 23, native, none, O3, shard 1 of 4) (803 s) |
| [48686960799](https://github.com/buster14a/buster/actions/runs/48686960799) | before | success / na | yes | 50.450 | 1149 | 4084 | 2991 | 1093 | [149683723694](https://github.com/buster14a/buster/actions/runs/48686960799/job/149683723694) compiler-portfolio-report | [149652413390](https://github.com/buster14a/buster/actions/runs/48686960799/job/149652413390) prepare-zen5 / prepare (1045 s) |
| [49245942133](https://github.com/buster14a/buster/actions/runs/49245942133) | before | cancelled / superseded-possible | yes | 22.650 | 10 | 1312 | 1310 | 2 | [151503764414](https://github.com/buster14a/buster/actions/runs/49245942133/job/151503764414) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) | [151503764414](https://github.com/buster14a/buster/actions/runs/49245942133/job/151503764414) Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (1310 s) |
| [48135552861](https://github.com/buster14a/buster/actions/runs/48135552861) | before | success / na | yes | 0.350 | 22 | 23 | 21 | 2 | [147722947703](https://github.com/buster14a/buster/actions/runs/48135552861/job/147722947703) test | [147722947703](https://github.com/buster14a/buster/actions/runs/48135552861/job/147722947703) test (21 s) |
| [46652362312](https://github.com/buster14a/buster/actions/runs/46652362312) | before | success / na | yes | 10.300 | 20 | 286 | 281 | 5 | [142662426602](https://github.com/buster14a/buster/actions/runs/46652362312/job/142662426602) Mirror and upstream install the same tree | [142659630506](https://github.com/buster14a/buster/actions/runs/46652362312/job/142659630506) Hosted inputs with both down (277 s) |
| [49117614529](https://github.com/buster14a/buster/actions/runs/49117614529) | before | success / na | yes | 2.833 | 71 | 174 | 170 | 4 | [151091793689](https://github.com/buster14a/buster/actions/runs/49117614529/job/151091793689) Dry run against the repository | [151091793689](https://github.com/buster14a/buster/actions/runs/49117614529/job/151091793689) Dry run against the repository (99 s) |
| [49533362591](https://github.com/buster14a/buster/actions/runs/49533362591) | after | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49509622733](https://github.com/buster14a/buster/actions/runs/49509622733) | before | skipped / na | yes | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093183](https://github.com/buster14a/buster/actions/runs/48145093183) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49505712376](https://github.com/buster14a/buster/actions/runs/49505712376) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49529519854](https://github.com/buster14a/buster/actions/runs/49529519854) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49450289647](https://github.com/buster14a/buster/actions/runs/49450289647) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43321142642](https://github.com/buster14a/buster/actions/runs/43321142642) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48686889837](https://github.com/buster14a/buster/actions/runs/48686889837) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806549](https://github.com/buster14a/buster/actions/runs/49241806549) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47917613159](https://github.com/buster14a/buster/actions/runs/47917613159) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46649823296](https://github.com/buster14a/buster/actions/runs/46649823296) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377790](https://github.com/buster14a/buster/actions/runs/49114377790) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49533101885](https://github.com/buster14a/buster/actions/runs/49533101885) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507925645](https://github.com/buster14a/buster/actions/runs/49507925645) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48135552697](https://github.com/buster14a/buster/actions/runs/48135552697) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49505708909](https://github.com/buster14a/buster/actions/runs/49505708909) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49529017566](https://github.com/buster14a/buster/actions/runs/49529017566) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49449973009](https://github.com/buster14a/buster/actions/runs/49449973009) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43320715039](https://github.com/buster14a/buster/actions/runs/43320715039) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48672041384](https://github.com/buster14a/buster/actions/runs/48672041384) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131632](https://github.com/buster14a/buster/actions/runs/49153131632) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47673855996](https://github.com/buster14a/buster/actions/runs/47673855996) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46522480998](https://github.com/buster14a/buster/actions/runs/46522480998) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769953](https://github.com/buster14a/buster/actions/runs/49112769953) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49532781298](https://github.com/buster14a/buster/actions/runs/49532781298) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507886093](https://github.com/buster14a/buster/actions/runs/49507886093) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47567676127](https://github.com/buster14a/buster/actions/runs/47567676127) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49503179444](https://github.com/buster14a/buster/actions/runs/49503179444) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49528570930](https://github.com/buster14a/buster/actions/runs/49528570930) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49449665873](https://github.com/buster14a/buster/actions/runs/49449665873) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43310382375](https://github.com/buster14a/buster/actions/runs/43310382375) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48646853116](https://github.com/buster14a/buster/actions/runs/48646853116) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614477](https://github.com/buster14a/buster/actions/runs/49117614477) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47543854614](https://github.com/buster14a/buster/actions/runs/47543854614) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46520459012](https://github.com/buster14a/buster/actions/runs/46520459012) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386185](https://github.com/buster14a/buster/actions/runs/49108386185) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49532150899](https://github.com/buster14a/buster/actions/runs/49532150899) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507575733](https://github.com/buster14a/buster/actions/runs/49507575733) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563433489](https://github.com/buster14a/buster/actions/runs/47563433489) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49495605052](https://github.com/buster14a/buster/actions/runs/49495605052) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49528567335](https://github.com/buster14a/buster/actions/runs/49528567335) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49449329527](https://github.com/buster14a/buster/actions/runs/49449329527) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43305630945](https://github.com/buster14a/buster/actions/runs/43305630945) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48487735752](https://github.com/buster14a/buster/actions/runs/48487735752) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377831](https://github.com/buster14a/buster/actions/runs/49114377831) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47542722507](https://github.com/buster14a/buster/actions/runs/47542722507) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46519683984](https://github.com/buster14a/buster/actions/runs/46519683984) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49095540120](https://github.com/buster14a/buster/actions/runs/49095540120) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49531587099](https://github.com/buster14a/buster/actions/runs/49531587099) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507508208](https://github.com/buster14a/buster/actions/runs/49507508208) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47563320681](https://github.com/buster14a/buster/actions/runs/47563320681) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49484588332](https://github.com/buster14a/buster/actions/runs/49484588332) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49528502654](https://github.com/buster14a/buster/actions/runs/49528502654) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49449025505](https://github.com/buster14a/buster/actions/runs/49449025505) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43305480612](https://github.com/buster14a/buster/actions/runs/43305480612) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48486878995](https://github.com/buster14a/buster/actions/runs/48486878995) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769928](https://github.com/buster14a/buster/actions/runs/49112769928) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47538860684](https://github.com/buster14a/buster/actions/runs/47538860684) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46452269826](https://github.com/buster14a/buster/actions/runs/46452269826) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49090512163](https://github.com/buster14a/buster/actions/runs/49090512163) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49531399903](https://github.com/buster14a/buster/actions/runs/49531399903) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507368571](https://github.com/buster14a/buster/actions/runs/49507368571) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47562585232](https://github.com/buster14a/buster/actions/runs/47562585232) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49459552508](https://github.com/buster14a/buster/actions/runs/49459552508) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49527928853](https://github.com/buster14a/buster/actions/runs/49527928853) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49448732014](https://github.com/buster14a/buster/actions/runs/49448732014) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43304015166](https://github.com/buster14a/buster/actions/runs/43304015166) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48485735518](https://github.com/buster14a/buster/actions/runs/48485735518) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386218](https://github.com/buster14a/buster/actions/runs/49108386218) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47538795304](https://github.com/buster14a/buster/actions/runs/47538795304) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46333320408](https://github.com/buster14a/buster/actions/runs/46333320408) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49084471817](https://github.com/buster14a/buster/actions/runs/49084471817) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49531178467](https://github.com/buster14a/buster/actions/runs/49531178467) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507329465](https://github.com/buster14a/buster/actions/runs/49507329465) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47561943958](https://github.com/buster14a/buster/actions/runs/47561943958) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49451007259](https://github.com/buster14a/buster/actions/runs/49451007259) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49527606339](https://github.com/buster14a/buster/actions/runs/49527606339) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49444959382](https://github.com/buster14a/buster/actions/runs/49444959382) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43302134494](https://github.com/buster14a/buster/actions/runs/43302134494) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48484795648](https://github.com/buster14a/buster/actions/runs/48484795648) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48659102255](https://github.com/buster14a/buster/actions/runs/48659102255) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47533686425](https://github.com/buster14a/buster/actions/runs/47533686425) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46333118362](https://github.com/buster14a/buster/actions/runs/46333118362) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49078588990](https://github.com/buster14a/buster/actions/runs/49078588990) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49530730029](https://github.com/buster14a/buster/actions/runs/49530730029) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507272495](https://github.com/buster14a/buster/actions/runs/49507272495) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47556974461](https://github.com/buster14a/buster/actions/runs/47556974461) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49446359054](https://github.com/buster14a/buster/actions/runs/49446359054) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49526812580](https://github.com/buster14a/buster/actions/runs/49526812580) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49444667598](https://github.com/buster14a/buster/actions/runs/49444667598) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43301157670](https://github.com/buster14a/buster/actions/runs/43301157670) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48483653845](https://github.com/buster14a/buster/actions/runs/48483653845) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595787185](https://github.com/buster14a/buster/actions/runs/48595787185) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47531049166](https://github.com/buster14a/buster/actions/runs/47531049166) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46326121742](https://github.com/buster14a/buster/actions/runs/46326121742) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49073946646](https://github.com/buster14a/buster/actions/runs/49073946646) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49530431852](https://github.com/buster14a/buster/actions/runs/49530431852) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507258003](https://github.com/buster14a/buster/actions/runs/49507258003) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47553835227](https://github.com/buster14a/buster/actions/runs/47553835227) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49446129024](https://github.com/buster14a/buster/actions/runs/49446129024) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49526349718](https://github.com/buster14a/buster/actions/runs/49526349718) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49444360463](https://github.com/buster14a/buster/actions/runs/49444360463) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43300716081](https://github.com/buster14a/buster/actions/runs/43300716081) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48482510772](https://github.com/buster14a/buster/actions/runs/48482510772) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595454022](https://github.com/buster14a/buster/actions/runs/48595454022) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47530371085](https://github.com/buster14a/buster/actions/runs/47530371085) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [45197962568](https://github.com/buster14a/buster/actions/runs/45197962568) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49038715315](https://github.com/buster14a/buster/actions/runs/49038715315) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49530211614](https://github.com/buster14a/buster/actions/runs/49530211614) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49507030888](https://github.com/buster14a/buster/actions/runs/49507030888) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47552867930](https://github.com/buster14a/buster/actions/runs/47552867930) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49445860811](https://github.com/buster14a/buster/actions/runs/49445860811) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49524366576](https://github.com/buster14a/buster/actions/runs/49524366576) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49444050551](https://github.com/buster14a/buster/actions/runs/49444050551) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43299496063](https://github.com/buster14a/buster/actions/runs/43299496063) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48481217161](https://github.com/buster14a/buster/actions/runs/48481217161) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48594213362](https://github.com/buster14a/buster/actions/runs/48594213362) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47526501781](https://github.com/buster14a/buster/actions/runs/47526501781) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44329911330](https://github.com/buster14a/buster/actions/runs/44329911330) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49019432801](https://github.com/buster14a/buster/actions/runs/49019432801) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49529689571](https://github.com/buster14a/buster/actions/runs/49529689571) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49506876158](https://github.com/buster14a/buster/actions/runs/49506876158) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47539424652](https://github.com/buster14a/buster/actions/runs/47539424652) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49441090918](https://github.com/buster14a/buster/actions/runs/49441090918) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49522833679](https://github.com/buster14a/buster/actions/runs/49522833679) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49437887594](https://github.com/buster14a/buster/actions/runs/49437887594) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43298228220](https://github.com/buster14a/buster/actions/runs/43298228220) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48480283759](https://github.com/buster14a/buster/actions/runs/48480283759) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592965638](https://github.com/buster14a/buster/actions/runs/48592965638) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47522226572](https://github.com/buster14a/buster/actions/runs/47522226572) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44096815479](https://github.com/buster14a/buster/actions/runs/44096815479) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49006926339](https://github.com/buster14a/buster/actions/runs/49006926339) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49528527566](https://github.com/buster14a/buster/actions/runs/49528527566) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49506388831](https://github.com/buster14a/buster/actions/runs/49506388831) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47537099715](https://github.com/buster14a/buster/actions/runs/47537099715) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439625785](https://github.com/buster14a/buster/actions/runs/49439625785) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49520987594](https://github.com/buster14a/buster/actions/runs/49520987594) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436234179](https://github.com/buster14a/buster/actions/runs/49436234179) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43296049376](https://github.com/buster14a/buster/actions/runs/43296049376) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48479068450](https://github.com/buster14a/buster/actions/runs/48479068450) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592645012](https://github.com/buster14a/buster/actions/runs/48592645012) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47519016095](https://github.com/buster14a/buster/actions/runs/47519016095) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [44096579397](https://github.com/buster14a/buster/actions/runs/44096579397) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48991882230](https://github.com/buster14a/buster/actions/runs/48991882230) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49528252117](https://github.com/buster14a/buster/actions/runs/49528252117) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49505997731](https://github.com/buster14a/buster/actions/runs/49505997731) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47536671446](https://github.com/buster14a/buster/actions/runs/47536671446) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439623165](https://github.com/buster14a/buster/actions/runs/49439623165) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49520094053](https://github.com/buster14a/buster/actions/runs/49520094053) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435834989](https://github.com/buster14a/buster/actions/runs/49435834989) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43292416323](https://github.com/buster14a/buster/actions/runs/43292416323) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48478186661](https://github.com/buster14a/buster/actions/runs/48478186661) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48591172097](https://github.com/buster14a/buster/actions/runs/48591172097) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47518361948](https://github.com/buster14a/buster/actions/runs/47518361948) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43870225020](https://github.com/buster14a/buster/actions/runs/43870225020) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48973233955](https://github.com/buster14a/buster/actions/runs/48973233955) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49527369368](https://github.com/buster14a/buster/actions/runs/49527369368) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49499644991](https://github.com/buster14a/buster/actions/runs/49499644991) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47527942176](https://github.com/buster14a/buster/actions/runs/47527942176) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49436638359](https://github.com/buster14a/buster/actions/runs/49436638359) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49520064154](https://github.com/buster14a/buster/actions/runs/49520064154) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435481315](https://github.com/buster14a/buster/actions/runs/49435481315) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43290511402](https://github.com/buster14a/buster/actions/runs/43290511402) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48477203890](https://github.com/buster14a/buster/actions/runs/48477203890) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48584327128](https://github.com/buster14a/buster/actions/runs/48584327128) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47375222087](https://github.com/buster14a/buster/actions/runs/47375222087) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43548899626](https://github.com/buster14a/buster/actions/runs/43548899626) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48966100271](https://github.com/buster14a/buster/actions/runs/48966100271) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49526891389](https://github.com/buster14a/buster/actions/runs/49526891389) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49499239603](https://github.com/buster14a/buster/actions/runs/49499239603) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47524652292](https://github.com/buster14a/buster/actions/runs/47524652292) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435153333](https://github.com/buster14a/buster/actions/runs/49435153333) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49518837547](https://github.com/buster14a/buster/actions/runs/49518837547) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49435123710](https://github.com/buster14a/buster/actions/runs/49435123710) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43288630997](https://github.com/buster14a/buster/actions/runs/43288630997) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48476325263](https://github.com/buster14a/buster/actions/runs/48476325263) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48581005216](https://github.com/buster14a/buster/actions/runs/48581005216) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47075613327](https://github.com/buster14a/buster/actions/runs/47075613327) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43525618102](https://github.com/buster14a/buster/actions/runs/43525618102) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48961215183](https://github.com/buster14a/buster/actions/runs/48961215183) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49526426716](https://github.com/buster14a/buster/actions/runs/49526426716) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49495587597](https://github.com/buster14a/buster/actions/runs/49495587597) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [47509097058](https://github.com/buster14a/buster/actions/runs/47509097058) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434817676](https://github.com/buster14a/buster/actions/runs/49434817676) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49518363053](https://github.com/buster14a/buster/actions/runs/49518363053) | after | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434736739](https://github.com/buster14a/buster/actions/runs/49434736739) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43288132884](https://github.com/buster14a/buster/actions/runs/43288132884) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48475340627](https://github.com/buster14a/buster/actions/runs/48475340627) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48576131235](https://github.com/buster14a/buster/actions/runs/48576131235) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46813506297](https://github.com/buster14a/buster/actions/runs/46813506297) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43525436991](https://github.com/buster14a/buster/actions/runs/43525436991) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48953615602](https://github.com/buster14a/buster/actions/runs/48953615602) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49524599704](https://github.com/buster14a/buster/actions/runs/49524599704) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49491494681](https://github.com/buster14a/buster/actions/runs/49491494681) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46959399088](https://github.com/buster14a/buster/actions/runs/46959399088) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432878751](https://github.com/buster14a/buster/actions/runs/49432878751) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434401832](https://github.com/buster14a/buster/actions/runs/49434401832) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43284511770](https://github.com/buster14a/buster/actions/runs/43284511770) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48474196042](https://github.com/buster14a/buster/actions/runs/48474196042) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48569654422](https://github.com/buster14a/buster/actions/runs/48569654422) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46518961449](https://github.com/buster14a/buster/actions/runs/46518961449) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43525186040](https://github.com/buster14a/buster/actions/runs/43525186040) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48947923151](https://github.com/buster14a/buster/actions/runs/48947923151) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49523390781](https://github.com/buster14a/buster/actions/runs/49523390781) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49486484103](https://github.com/buster14a/buster/actions/runs/49486484103) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46955404116](https://github.com/buster14a/buster/actions/runs/46955404116) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49431315139](https://github.com/buster14a/buster/actions/runs/49431315139) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49434053442](https://github.com/buster14a/buster/actions/runs/49434053442) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43283174619](https://github.com/buster14a/buster/actions/runs/43283174619) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48472873943](https://github.com/buster14a/buster/actions/runs/48472873943) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48370426898](https://github.com/buster14a/buster/actions/runs/48370426898) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46514593462](https://github.com/buster14a/buster/actions/runs/46514593462) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43523132364](https://github.com/buster14a/buster/actions/runs/43523132364) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48907073420](https://github.com/buster14a/buster/actions/runs/48907073420) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49523249022](https://github.com/buster14a/buster/actions/runs/49523249022) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49480807900](https://github.com/buster14a/buster/actions/runs/49480807900) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46952768925](https://github.com/buster14a/buster/actions/runs/46952768925) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49429073079](https://github.com/buster14a/buster/actions/runs/49429073079) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433734327](https://github.com/buster14a/buster/actions/runs/49433734327) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43282855170](https://github.com/buster14a/buster/actions/runs/43282855170) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48471733801](https://github.com/buster14a/buster/actions/runs/48471733801) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48347396868](https://github.com/buster14a/buster/actions/runs/48347396868) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46506635992](https://github.com/buster14a/buster/actions/runs/46506635992) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43522958674](https://github.com/buster14a/buster/actions/runs/43522958674) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48877618773](https://github.com/buster14a/buster/actions/runs/48877618773) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49522980656](https://github.com/buster14a/buster/actions/runs/49522980656) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49461249461](https://github.com/buster14a/buster/actions/runs/49461249461) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46952335006](https://github.com/buster14a/buster/actions/runs/46952335006) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49428527741](https://github.com/buster14a/buster/actions/runs/49428527741) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433417928](https://github.com/buster14a/buster/actions/runs/49433417928) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43281638510](https://github.com/buster14a/buster/actions/runs/43281638510) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48470943167](https://github.com/buster14a/buster/actions/runs/48470943167) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48313194824](https://github.com/buster14a/buster/actions/runs/48313194824) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46408878093](https://github.com/buster14a/buster/actions/runs/46408878093) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43519414669](https://github.com/buster14a/buster/actions/runs/43519414669) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48856794147](https://github.com/buster14a/buster/actions/runs/48856794147) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49521961213](https://github.com/buster14a/buster/actions/runs/49521961213) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49452759931](https://github.com/buster14a/buster/actions/runs/49452759931) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46677710721](https://github.com/buster14a/buster/actions/runs/46677710721) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49425756251](https://github.com/buster14a/buster/actions/runs/49425756251) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49433083881](https://github.com/buster14a/buster/actions/runs/49433083881) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43281352140](https://github.com/buster14a/buster/actions/runs/43281352140) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48469995491](https://github.com/buster14a/buster/actions/runs/48469995491) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48302111850](https://github.com/buster14a/buster/actions/runs/48302111850) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46284250527](https://github.com/buster14a/buster/actions/runs/46284250527) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43449655853](https://github.com/buster14a/buster/actions/runs/43449655853) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48823117783](https://github.com/buster14a/buster/actions/runs/48823117783) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49520901922](https://github.com/buster14a/buster/actions/runs/49520901922) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49451397228](https://github.com/buster14a/buster/actions/runs/49451397228) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46665680279](https://github.com/buster14a/buster/actions/runs/46665680279) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49421446533](https://github.com/buster14a/buster/actions/runs/49421446533) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432751912](https://github.com/buster14a/buster/actions/runs/49432751912) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43281215722](https://github.com/buster14a/buster/actions/runs/43281215722) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48469033172](https://github.com/buster14a/buster/actions/runs/48469033172) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48301701102](https://github.com/buster14a/buster/actions/runs/48301701102) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46164844273](https://github.com/buster14a/buster/actions/runs/46164844273) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43446936841](https://github.com/buster14a/buster/actions/runs/43446936841) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48778184680](https://github.com/buster14a/buster/actions/runs/48778184680) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49520771291](https://github.com/buster14a/buster/actions/runs/49520771291) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49451295012](https://github.com/buster14a/buster/actions/runs/49451295012) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46665527697](https://github.com/buster14a/buster/actions/runs/46665527697) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49418948858](https://github.com/buster14a/buster/actions/runs/49418948858) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49432392449](https://github.com/buster14a/buster/actions/runs/49432392449) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43280270776](https://github.com/buster14a/buster/actions/runs/43280270776) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48468096220](https://github.com/buster14a/buster/actions/runs/48468096220) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48295273947](https://github.com/buster14a/buster/actions/runs/48295273947) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46043386644](https://github.com/buster14a/buster/actions/runs/46043386644) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43443983903](https://github.com/buster14a/buster/actions/runs/43443983903) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48767861131](https://github.com/buster14a/buster/actions/runs/48767861131) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49520106576](https://github.com/buster14a/buster/actions/runs/49520106576) | after | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49451001089](https://github.com/buster14a/buster/actions/runs/49451001089) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [46656932957](https://github.com/buster14a/buster/actions/runs/46656932957) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |

## Collection limits and existing backlog reporting

The collector's raw API responses and normalized facts preserve the sampled run links, attempts, cohorts and incomplete reads. A missing/expired/unreadable page or log is unknown, never a successful zero. The report reader refuses malformed, duplicate or over-capacity facts instead of silently truncating.

- 9700x.yml/pull\_request/before: Sample: latest 40 of 2500 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- 9700x.yml/pull\_request/after: Sample: latest 33 of 33 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/before: Sample: latest 40 of 2336 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/after: Sample: latest 13 of 13 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/before: Sample: latest 40 of 2195 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/before: Sample: latest 11 of 11 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/push/before: Sample: latest 40 of 1628 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- 9700x.yml/push/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- build.yml/all/before: Sample: latest 40 of 443 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- build.yml/all/after: Sample: latest 6 of 6 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- publish-hosted-inputs.yml/all/before: Sample: latest 4 of 4 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- publish-hosted-inputs.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/before: Sample: latest 0 of 0 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- nightly-backfill.yml/all/before: Sample: latest 40 of 452 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- nightly-backfill.yml/all/after: Sample: latest 6 of 6 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- ci-timings.yml/all/before: Sample: latest 40 of 100 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- ci-timings.yml/all/after: Sample: latest 3 of 3 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- vector-claim-race.yml/all/before: Sample: latest 40 of 113 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- vector-claim-race.yml/all/after: Sample: latest 5 of 5 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- hosted-inputs-drill.yml/all/before: Sample: latest 40 of 53 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- hosted-inputs-drill.yml/all/after: Sample: latest 6 of 6 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- hotfix.yml/all/before: Sample: latest 2 of 2 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- hotfix.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- rerun.yml/all/before: Sample: latest 40 of 2500 runs returned, limit 40, created filter - to 2026-12-15T10:21:46Z; jobs and attempts have their own completeness flags.
- rerun.yml/all/after: Sample: latest 40 of 43 runs returned, limit 40, created filter 2026-12-15T10:21:47Z to -; jobs and attempts have their own completeness flags.
- job-152521223312-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224204-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224218-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224236-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224246-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521223292-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521223354-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224145-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224177-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224182-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224206-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224229-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224260-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521224547-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225311-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225355-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225358-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225418-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225499-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225506-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225577-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225613-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225616-log: API response unavailable after bounded collection; observation is incomplete.
- job-152521225625-log: API response unavailable after bounded collection; observation is incomplete.
- branch-49516956943: API response unavailable after bounded collection; observation is incomplete.
- branch-49516949329: API response unavailable after bounded collection; observation is incomplete.
- branch-49513064182: API response unavailable after bounded collection; observation is incomplete.
- branch-49534850261: API response unavailable after bounded collection; observation is incomplete.
- branch-49513059612: API response unavailable after bounded collection; observation is incomplete.
- branch-49534184613: API response unavailable after bounded collection; observation is incomplete.
- branch-49513058076: API response unavailable after bounded collection; observation is incomplete.
- branch-49532151581: API response unavailable after bounded collection; observation is incomplete.
- branch-49510960156: API response unavailable after bounded collection; observation is incomplete.
- branch-49510421087: API response unavailable after bounded collection; observation is incomplete.
- branch-49510320456: API response unavailable after bounded collection; observation is incomplete.
- branch-49509612380: API response unavailable after bounded collection; observation is incomplete.
- branch-49509611188: API response unavailable after bounded collection; observation is incomplete.
- branch-49517725693: API response unavailable after bounded collection; observation is incomplete.
- branch-49507193748: API response unavailable after bounded collection; observation is incomplete.
- branch-49506940690: API response unavailable after bounded collection; observation is incomplete.
- branch-49506935496: API response unavailable after bounded collection; observation is incomplete.
- branch-49506931707: API response unavailable after bounded collection; observation is incomplete.
- jobs-48145093183-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48145093183/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49505712376: Collection request/time budget exhausted; observation is incomplete.
- jobs-49505712376-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49505712376/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49529519854-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49529519854/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49450289647-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49450289647/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43321142642-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43321142642/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48686889837-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48686889837/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49241806549-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49241806549/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47917613159-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47917613159/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46649823296-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46649823296/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49114377790-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49114377790/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49533101885-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49533101885/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507925645-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507925645/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48135552697-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48135552697/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49505708909: Collection request/time budget exhausted; observation is incomplete.
- jobs-49505708909-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49505708909/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49529017566-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49529017566/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49449973009-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49449973009/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43320715039-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43320715039/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48672041384-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48672041384/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49153131632-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49153131632/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47673855996-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47673855996/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46522480998-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46522480998/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49112769953-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49112769953/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49532781298-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49532781298/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507886093-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507886093/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47567676127-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47567676127/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49503179444: Collection request/time budget exhausted; observation is incomplete.
- jobs-49503179444-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49503179444/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49528570930-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49528570930/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49449665873-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49449665873/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43310382375-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43310382375/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48646853116-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48646853116/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49117614477-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49117614477/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47543854614-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47543854614/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46520459012-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46520459012/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49108386185-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49108386185/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49532150899-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49532150899/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507575733-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507575733/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47563433489-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47563433489/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49495605052: Collection request/time budget exhausted; observation is incomplete.
- jobs-49495605052-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49495605052/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49528567335-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49528567335/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49449329527-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49449329527/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43305630945-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43305630945/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48487735752-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48487735752/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49114377831-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49114377831/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47542722507-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47542722507/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46519683984-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46519683984/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49095540120-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49095540120/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49531587099-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49531587099/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507508208-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507508208/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47563320681-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47563320681/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49484588332: Collection request/time budget exhausted; observation is incomplete.
- jobs-49484588332-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49484588332/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49528502654-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49528502654/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49449025505-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49449025505/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43305480612-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43305480612/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48486878995-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48486878995/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49112769928-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49112769928/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47538860684-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47538860684/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46452269826-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46452269826/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49090512163-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49090512163/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49531399903-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49531399903/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507368571-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507368571/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47562585232-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47562585232/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49459552508: Collection request/time budget exhausted; observation is incomplete.
- jobs-49459552508-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49459552508/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49527928853-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49527928853/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49448732014-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49448732014/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43304015166-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43304015166/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48485735518-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48485735518/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49108386218-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49108386218/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47538795304-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47538795304/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46333320408-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46333320408/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49084471817-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49084471817/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49531178467-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49531178467/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507329465-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507329465/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47561943958-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47561943958/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49451007259: Collection request/time budget exhausted; observation is incomplete.
- jobs-49451007259-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49451007259/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49527606339-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49527606339/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49444959382-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49444959382/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43302134494-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43302134494/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48484795648-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48484795648/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48659102255-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48659102255/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47533686425-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47533686425/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46333118362-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46333118362/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49078588990-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49078588990/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49530730029-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49530730029/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507272495-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507272495/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47556974461-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47556974461/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49446359054: Collection request/time budget exhausted; observation is incomplete.
- jobs-49446359054-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49446359054/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49526812580-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49526812580/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49444667598-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49444667598/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43301157670-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43301157670/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48483653845-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48483653845/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48595787185-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48595787185/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47531049166-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47531049166/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46326121742-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46326121742/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49073946646-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49073946646/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49530431852-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49530431852/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507258003-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507258003/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47553835227-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47553835227/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49446129024: Collection request/time budget exhausted; observation is incomplete.
- jobs-49446129024-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49446129024/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49526349718-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49526349718/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49444360463-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49444360463/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43300716081-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43300716081/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48482510772-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48482510772/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48595454022-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48595454022/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47530371085-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47530371085/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-45197962568-1-1: Collection request/time budget exhausted; observation is incomplete.
- 45197962568/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49038715315-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49038715315/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49530211614-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49530211614/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49507030888-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49507030888/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47552867930-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47552867930/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49445860811: Collection request/time budget exhausted; observation is incomplete.
- jobs-49445860811-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49445860811/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49524366576-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49524366576/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49444050551-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49444050551/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43299496063-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43299496063/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48481217161-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48481217161/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48594213362-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48594213362/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47526501781-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47526501781/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-44329911330-1-1: Collection request/time budget exhausted; observation is incomplete.
- 44329911330/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49019432801-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49019432801/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49529689571-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49529689571/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49506876158-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49506876158/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47539424652-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47539424652/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49441090918: Collection request/time budget exhausted; observation is incomplete.
- jobs-49441090918-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49441090918/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49522833679-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49522833679/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49437887594-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49437887594/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43298228220-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43298228220/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48480283759-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48480283759/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48592965638-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48592965638/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47522226572-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47522226572/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-44096815479-1-1: Collection request/time budget exhausted; observation is incomplete.
- 44096815479/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49006926339-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49006926339/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49528527566-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49528527566/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49506388831-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49506388831/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47537099715-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47537099715/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49439625785: Collection request/time budget exhausted; observation is incomplete.
- jobs-49439625785-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49439625785/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49520987594-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49520987594/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49436234179-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49436234179/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43296049376-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43296049376/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48479068450-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48479068450/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48592645012-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48592645012/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47519016095-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47519016095/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-44096579397-1-1: Collection request/time budget exhausted; observation is incomplete.
- 44096579397/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48991882230-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48991882230/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49528252117-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49528252117/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49505997731-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49505997731/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47536671446-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47536671446/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49439623165: Collection request/time budget exhausted; observation is incomplete.
- jobs-49439623165-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49439623165/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49520094053-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49520094053/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49435834989-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435834989/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43292416323-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43292416323/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48478186661-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48478186661/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48591172097-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48591172097/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47518361948-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47518361948/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43870225020-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43870225020/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48973233955-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48973233955/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49527369368-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49527369368/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49499644991-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49499644991/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47527942176-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47527942176/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49436638359: Collection request/time budget exhausted; observation is incomplete.
- jobs-49436638359-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49436638359/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49520064154-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49520064154/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49435481315-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435481315/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43290511402-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43290511402/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48477203890-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48477203890/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48584327128-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48584327128/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47375222087-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47375222087/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43548899626-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43548899626/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48966100271-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48966100271/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49526891389-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49526891389/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49499239603-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49499239603/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47524652292-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47524652292/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49435153333: Collection request/time budget exhausted; observation is incomplete.
- jobs-49435153333-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435153333/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49518837547-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49518837547/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49435123710-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49435123710/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43288630997-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43288630997/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48476325263-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48476325263/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48581005216-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48581005216/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47075613327-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47075613327/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43525618102-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43525618102/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48961215183-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48961215183/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49526426716-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49526426716/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49495587597-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49495587597/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-47509097058-1-1: Collection request/time budget exhausted; observation is incomplete.
- 47509097058/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49434817676: Collection request/time budget exhausted; observation is incomplete.
- jobs-49434817676-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434817676/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49518363053-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49518363053/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434736739-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434736739/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43288132884-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43288132884/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48475340627-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48475340627/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48576131235-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48576131235/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46813506297-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46813506297/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43525436991-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43525436991/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48953615602-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48953615602/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49524599704-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49524599704/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49491494681-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49491494681/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46959399088-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46959399088/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49432878751: Collection request/time budget exhausted; observation is incomplete.
- jobs-49432878751-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49432878751/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434401832-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434401832/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43284511770-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43284511770/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48474196042-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48474196042/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48569654422-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48569654422/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46518961449-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46518961449/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-43525186040-1-1: Collection request/time budget exhausted; observation is incomplete.
- 43525186040/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48947923151-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48947923151/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49523390781-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49523390781/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49486484103-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49486484103/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-46955404116-1-1: Collection request/time budget exhausted; observation is incomplete.
- 46955404116/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49431315139: Collection request/time budget exhausted; observation is incomplete.
- jobs-49431315139-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49431315139/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49434053442-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49434053442/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- collection: 136 additional collection notes omitted from the summary; all remain in notes.tsv.
- collection: At most 40 runs per workflow/event/time window; all reported conclusions retained. API attempts 443/600, unavailable responses 336; log reads 24/24. Unread CPU/lock values remain unknown.

Main backlog age and coverage remain owned by [#1439](https://github.com/buster14a/buster/issues/1439) and the [existing nightly ledger reports](https://github.com/buster14a/buster-performance/tree/nightly-ledger/nightly/reports). This is not another nightly ledger. Main pushes currently run no checks; historical main-push observations remain a separate cohort.

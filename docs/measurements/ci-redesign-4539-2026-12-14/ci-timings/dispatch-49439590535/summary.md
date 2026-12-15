# CI phase and capacity accounting

Snapshot epoch: 1797298569. Observed 629 workflow runs, 629 attempts and 6759 jobs. All outcomes and available attempts are retained.

Before/after split epoch: 1797279756 (run creation, not job completion). Cohorts are reported separately.
## Feedback, completion and consumption

One sample per workflow run, with every collected attempt charged to it. Quantiles use available observations across **all outcomes**, not just successful runs; `known / runs` exposes missing feedback and censored tails. p50 is the median and p95 is nearest rank.

First useful feedback is the first observed completed correctness/measurement step, or an actionable step/job failure. Checkout and successful setup alone do not count. Completion is the last allocated job's completion in a fully observed terminal latest attempt: a **job-completion proxy**, never the mutable run `updated_at`.

| Workflow | Event | Cohort | Metric | Known / runs | p50 (s) | p95 (s) |
| --- | --- | --- | --- | ---: | ---: | ---: |
| 9700x.yml | full | before | first useful feedback | 28 / 29 | 57.0 | 1209 |
| 9700x.yml | full | before | completion proxy | 29 / 29 | 2541.0 | 5436 |
| 9700x.yml | full | before | longest job queue wait | 29 / 29 | 12.0 | 1980 |
| 9700x.yml | main | before | first useful feedback | 39 / 39 | 20.0 | 43 |
| 9700x.yml | main | before | completion proxy | 39 / 39 | 821.0 | 944 |
| 9700x.yml | main | before | longest job queue wait | 39 / 39 | 3.0 | 3 |
| 9700x.yml | other | before | first useful feedback | 0 / 1 | unknown | unknown |
| 9700x.yml | other | before | completion proxy | 0 / 1 | unknown | unknown |
| 9700x.yml | other | before | longest job queue wait | 0 / 1 | unknown | unknown |
| 9700x.yml | targeted | before | first useful feedback | 22 / 22 | 23.0 | 26 |
| 9700x.yml | targeted | before | completion proxy | 22 / 22 | 452.5 | 575 |
| 9700x.yml | targeted | before | longest job queue wait | 22 / 22 | 2.0 | 3 |
| 9700x.yml | queue | before | first useful feedback | 23 / 40 | 139.0 | 179 |
| 9700x.yml | queue | before | completion proxy | 22 / 40 | 1428.0 | 1707 |
| 9700x.yml | queue | before | longest job queue wait | 23 / 40 | 3.0 | 8 |
| 9700x.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| 9700x.yml | queue | after | first useful feedback | 0 / 29 | unknown | unknown |
| 9700x.yml | queue | after | completion proxy | 0 / 29 | unknown | unknown |
| 9700x.yml | queue | after | longest job queue wait | 0 / 29 | unknown | unknown |
| 9700x.yml | full | after | first useful feedback | 0 / 2 | unknown | unknown |
| 9700x.yml | full | after | completion proxy | 0 / 2 | unknown | unknown |
| 9700x.yml | full | after | longest job queue wait | 0 / 2 | unknown | unknown |
| 9700x.yml | pr | after | first useful feedback | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | after | completion proxy | 0 / 40 | unknown | unknown |
| 9700x.yml | pr | after | longest job queue wait | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| build-pgo.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| build.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| build.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| build.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| build.yml | pr | after | first useful feedback | 0 / 5 | unknown | unknown |
| build.yml | pr | after | completion proxy | 0 / 5 | unknown | unknown |
| build.yml | pr | after | longest job queue wait | 0 / 5 | unknown | unknown |
| ci-timings.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| ci-timings.yml | reporting | after | first useful feedback | 0 / 2 | unknown | unknown |
| ci-timings.yml | reporting | after | completion proxy | 0 / 2 | unknown | unknown |
| ci-timings.yml | reporting | after | longest job queue wait | 0 / 2 | unknown | unknown |
| hosted-inputs-drill.yml | pr | before | first useful feedback | 0 / 36 | unknown | unknown |
| hosted-inputs-drill.yml | pr | before | completion proxy | 0 / 36 | unknown | unknown |
| hosted-inputs-drill.yml | pr | before | longest job queue wait | 0 / 36 | unknown | unknown |
| hosted-inputs-drill.yml | full | before | first useful feedback | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | full | before | completion proxy | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | full | before | longest job queue wait | 0 / 4 | unknown | unknown |
| hosted-inputs-drill.yml | full | after | first useful feedback | 0 / 1 | unknown | unknown |
| hosted-inputs-drill.yml | full | after | completion proxy | 0 / 1 | unknown | unknown |
| hosted-inputs-drill.yml | full | after | longest job queue wait | 0 / 1 | unknown | unknown |
| hotfix.yml | pr | before | first useful feedback | 0 / 2 | unknown | unknown |
| hotfix.yml | pr | before | completion proxy | 0 / 2 | unknown | unknown |
| hotfix.yml | pr | before | longest job queue wait | 0 / 2 | unknown | unknown |
| nightly-backfill.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| nightly-backfill.yml | reporting | after | first useful feedback | 0 / 1 | unknown | unknown |
| nightly-backfill.yml | reporting | after | completion proxy | 0 / 1 | unknown | unknown |
| nightly-backfill.yml | reporting | after | longest job queue wait | 0 / 1 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | before | first useful feedback | 0 / 4 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | before | completion proxy | 0 / 4 | unknown | unknown |
| publish-hosted-inputs.yml | preparation | before | longest job queue wait | 0 / 4 | unknown | unknown |
| rerun.yml | reporting | before | first useful feedback | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | before | completion proxy | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | before | longest job queue wait | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | first useful feedback | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | completion proxy | 0 / 40 | unknown | unknown |
| rerun.yml | reporting | after | longest job queue wait | 0 / 40 | unknown | unknown |
| selfhost.yml | pr | before | first useful feedback | 0 / 37 | unknown | unknown |
| selfhost.yml | pr | before | completion proxy | 0 / 37 | unknown | unknown |
| selfhost.yml | pr | before | longest job queue wait | 0 / 37 | unknown | unknown |
| selfhost.yml | full | before | first useful feedback | 0 / 3 | unknown | unknown |
| selfhost.yml | full | before | completion proxy | 0 / 3 | unknown | unknown |
| selfhost.yml | full | before | longest job queue wait | 0 / 3 | unknown | unknown |
| selfhost.yml | pr | after | first useful feedback | 0 / 9 | unknown | unknown |
| selfhost.yml | pr | after | completion proxy | 0 / 9 | unknown | unknown |
| selfhost.yml | pr | after | longest job queue wait | 0 / 9 | unknown | unknown |
| selfhost.yml | full | after | first useful feedback | 0 / 1 | unknown | unknown |
| selfhost.yml | full | after | completion proxy | 0 / 1 | unknown | unknown |
| selfhost.yml | full | after | longest job queue wait | 0 / 1 | unknown | unknown |
| vector-claim-race.yml | pr | before | first useful feedback | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | before | completion proxy | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | before | longest job queue wait | 0 / 40 | unknown | unknown |
| vector-claim-race.yml | pr | after | first useful feedback | 0 / 2 | unknown | unknown |
| vector-claim-race.yml | pr | after | completion proxy | 0 / 2 | unknown | unknown |
| vector-claim-race.yml | pr | after | longest job queue wait | 0 / 2 | unknown | unknown |

| Workflow | Event | Cohort | Runs | Attempts seen / expected | Complete resource records | Available runner-min | Hosted runner-min | Retry runner-min | Distinct head SHAs | Runner-min / sampled SHA |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9700x.yml | full | before | 29 | 29 / 29 | 29 / 29 | 8587.467 | 8355.783 | 0.000 | 24 | 357.811 |
| 9700x.yml | main | before | 39 | 39 / 39 | 39 / 39 | 2583.133 | 2583.133 | 0.000 | 39 | 66.234 |
| 9700x.yml | other | before | 1 | 1 / 1 | 1 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| 9700x.yml | targeted | before | 22 | 22 / 22 | 22 / 22 | 180.533 | 28.867 | 0.000 | 22 | 8.206 |
| 9700x.yml | queue | before | 40 | 40 / 40 | 22 / 40 | 6446.183 | 6446.183 | 0.000 | 40 | 161.155 |
| 9700x.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| 9700x.yml | queue | after | 29 | 29 / 29 | 0 / 29 | 0.000 | 0.000 | 0.000 | 29 | 0.000 |
| 9700x.yml | full | after | 2 | 2 / 2 | 0 / 2 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| 9700x.yml | pr | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build-pgo.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| build.yml | pr | after | 5 | 5 / 5 | 0 / 5 | 0.000 | 0.000 | 0.000 | 5 | 0.000 |
| ci-timings.yml | reporting | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| ci-timings.yml | reporting | after | 2 | 2 / 2 | 0 / 2 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| hosted-inputs-drill.yml | pr | before | 36 | 36 / 36 | 0 / 36 | 0.000 | 0.000 | 0.000 | 36 | 0.000 |
| hosted-inputs-drill.yml | full | before | 4 | 4 / 4 | 0 / 4 | 0.000 | 0.000 | 0.000 | 4 | 0.000 |
| hosted-inputs-drill.yml | full | after | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| hotfix.yml | pr | before | 2 | 2 / 2 | 0 / 2 | 0.000 | 0.000 | 0.000 | 2 | 0.000 |
| nightly-backfill.yml | reporting | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 29 | 0.000 |
| nightly-backfill.yml | reporting | after | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| publish-hosted-inputs.yml | preparation | before | 4 | 4 / 4 | 0 / 4 | 0.000 | 0.000 | 0.000 | 4 | 0.000 |
| rerun.yml | reporting | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 4 | 0.000 |
| rerun.yml | reporting | after | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 6 | 0.000 |
| selfhost.yml | pr | before | 37 | 37 / 37 | 0 / 37 | 0.000 | 0.000 | 0.000 | 37 | 0.000 |
| selfhost.yml | full | before | 3 | 3 / 3 | 0 / 3 | 0.000 | 0.000 | 0.000 | 3 | 0.000 |
| selfhost.yml | pr | after | 9 | 9 / 9 | 0 / 9 | 0.000 | 0.000 | 0.000 | 9 | 0.000 |
| selfhost.yml | full | after | 1 | 1 / 1 | 0 / 1 | 0.000 | 0.000 | 0.000 | 1 | 0.000 |
| vector-claim-race.yml | pr | before | 40 | 40 / 40 | 0 / 40 | 0.000 | 0.000 | 0.000 | 40 | 0.000 |
| vector-claim-race.yml | pr | after | 2 | 2 / 2 | 0 / 2 | 0.000 | 0.000 | 0.000 | 2 | 0.000 |

Available resource totals include elapsed and step-only lower bounds; missing jobs/attempts are **not zero cost**. Retry work is the observed work of attempts greater than one, already included in the total. Per-SHA ratios describe the sampled head SHAs, not unobserved revisions or marginal change cost. Before/after cohorts must have comparable workflow/event/CPU coverage; bounded latest-run samples do not establish an arrival rate or a causal speedup.

| Workflow | Event | Cohort | Latest outcome | Runs |
| --- | --- | --- | --- | ---: |
| 9700x.yml | full | before | success | 11 |
| 9700x.yml | full | before | failure | 13 |
| 9700x.yml | full | before | cancelled | 5 |
| 9700x.yml | main | before | success | 39 |
| 9700x.yml | other | before | failure | 1 |
| 9700x.yml | targeted | before | success | 22 |
| 9700x.yml | queue | before | success | 24 |
| 9700x.yml | queue | before | cancelled | 16 |
| 9700x.yml | pr | before | success | 17 |
| 9700x.yml | pr | before | failure | 6 |
| 9700x.yml | pr | before | cancelled | 17 |
| 9700x.yml | queue | after | success | 24 |
| 9700x.yml | queue | after | cancelled | 3 |
| 9700x.yml | queue | after | partial | 2 |
| 9700x.yml | full | after | success | 1 |
| 9700x.yml | full | after | failure | 1 |
| 9700x.yml | pr | after | success | 16 |
| 9700x.yml | pr | after | failure | 19 |
| 9700x.yml | pr | after | cancelled | 5 |
| build-pgo.yml | pr | before | success | 40 |
| build.yml | pr | before | success | 31 |
| build.yml | pr | before | cancelled | 9 |
| build.yml | pr | after | success | 3 |
| build.yml | pr | after | cancelled | 2 |
| ci-timings.yml | reporting | before | success | 40 |
| ci-timings.yml | reporting | after | partial | 2 |
| hosted-inputs-drill.yml | pr | before | success | 30 |
| hosted-inputs-drill.yml | pr | before | cancelled | 6 |
| hosted-inputs-drill.yml | full | before | success | 4 |
| hosted-inputs-drill.yml | full | after | success | 1 |
| hotfix.yml | pr | before | success | 2 |
| nightly-backfill.yml | reporting | before | success | 39 |
| nightly-backfill.yml | reporting | before | cancelled | 1 |
| nightly-backfill.yml | reporting | after | success | 1 |
| publish-hosted-inputs.yml | preparation | before | success | 4 |
| rerun.yml | reporting | before | success | 6 |
| rerun.yml | reporting | before | skipped | 34 |
| rerun.yml | reporting | after | success | 15 |
| rerun.yml | reporting | after | skipped | 25 |
| selfhost.yml | pr | before | success | 33 |
| selfhost.yml | pr | before | cancelled | 4 |
| selfhost.yml | full | before | success | 3 |
| selfhost.yml | pr | after | success | 8 |
| selfhost.yml | pr | after | cancelled | 1 |
| selfhost.yml | full | after | success | 1 |
| vector-claim-race.yml | pr | before | success | 37 |
| vector-claim-race.yml | pr | before | cancelled | 3 |
| vector-claim-race.yml | pr | after | success | 1 |
| vector-claim-race.yml | pr | after | cancelled | 1 |

## Reconciled job phases

Each allocated job is partitioned once. Step spans are clipped to its observed execution interval; conflicting spans go to `overlap`. Missing steps and gaps go to `unclassified`. Skipped steps and unallocated/skipped jobs consume no reported execution. Setup/build is the sum of actual setup/build spans and does not depend on a native-test endpoint. `Compare`, `Time` and `Gauge` count with `Benchmark`, `Measure`, `Attribute`, `Profile` and the two Zen 5 sample reproduction steps.

Classification uses whole step names. A combined build-and-qualify step stays in one bucket; these are administrative phase groups, not instrumentation of commands inside a step. Unknown/new names remain unclassified.

| Runner class | Cohort | Observation | Jobs | Execution (s) | setup/build | correctness | measurement | uploads/reporting | other overhead | lock wait | unclassified | overlap | Residual (s) |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| hosted | before | complete interval | 3852 | 1044838 | 415386 | 581109 | 64 | 13182 | 16181 | 0 | 18916 | 0 | 0 |
| self-hosted | before | complete interval | 91 | 23001 | 2679 | 4912 | 11683 | 278 | 876 | 0 | 2573 | 0 | 0 |

Unknown execution: 0 allocated/possibly allocated jobs. Unallocated/skipped jobs: 2816. Missing step intervals: 0; unavailable step lists: 0; currently running step intervals: 0. These counts remain visible even when an available total reconciles.

Lock-log observations: wait 0 s in 0 jobs; hold 0 s in 0 jobs. A missing log/acquisition/release is unknown. Hold is an overlapping occupation metric, **not added** to execution phases. Whole-second logs and API timestamps can differ at the boundaries; the additive wait is clipped to the job.

## Observed runner classes and CPUs

CPU model comes from a job's log when available. Runner labels, CPU models and observed peak are not the account's configured concurrency limit. Unknown CPU/model/class stays explicit.

| Class | Labels | CPU model | Cohort | Jobs | Complete intervals | Available runner-min |
| --- | --- | --- | --- | ---: | ---: | ---: |
| self-hosted | self-hosted,Linux,X64,buster-zen5,ryzen-9700x | unknown | before | 91 | 91 | 383.350 |
| hosted | ubuntu-26.04 | unknown | before | 3852 | 3852 | 17413.967 |

## Merge queue, discarded work and finite capacity

Queue fate and test outcome are independent. A successful candidate may still be live. `invalidated` requires a deleted/moved candidate branch **and** an observed commit not on main; an unreadable API gives `unknown`. Invalidated work is discarded validation (rebuild/drop), not proof that a failure caused a rebuild.

| Fate | Queue runs | Available hosted runner-min | Available total runner-min |
| --- | ---: | ---: | ---: |
| merged | 9 | 3069.933 | 3069.933 |
| invalidated | 14 | 3376.250 | 3376.250 |
| unknown | 46 | 0.000 | 0.000 |

All sampled queue work / observed merged candidates: 716.243 hosted runner-min per merge (9 observed merges). This window ratio includes discarded work and retries; incomplete or unmatched cohorts make it a lower-bound accounting ratio, not an isolated candidate cost.

Potential supersession: 48 cancelled older PR runs have newer same-PR/workflow observations, consuming 0.000 available runner-min. Cancellation cause is not in the Actions snapshot, so **confirmed superseded waste is unknown**. Failure-attributed rebuild work is also unknown without queue lifecycle evidence; discarded candidate work and observed retry work are reported separately above.

Observed peak simultaneous hosted jobs: **178**, a lower bound on capacity exercised by this bounded repository sample, not the organization/account limit.

Actual configured account hosted concurrency: **unknown**. Published plan defaults and observed runner peaks are not an administrator's record. Supply the verified limit and its dated source before recommending numeric admission changes.

For `C_available` eligible runner slots, `W` hosted runner-minutes per candidate, `T` candidate critical-path/completion minutes, and `K` in-flight candidates, a necessary ceiling is `min(60*C_available/W, 60*K/T)` candidates/hour. Stability requires arrival rate below that ceiling **with headroom**. `C_available` must subtract simultaneous PR, nightly, preparation, reporting and other-repository demand; this latest-run sample is not an exhaustive account utilization window. Per-workflow `max-parallel` does not reserve account slots.

The 22 fully observed terminal candidates with known runner classes average W = 278.518 hosted runner-min and T = 19.500 min (all outcomes). The corresponding **sample-based upper-bound model**, not a safe admission setting, is `min(0.2154 * C_available, 3.0769 * K)` candidates/hour. Successful and failed candidates can have very different work; rerun this comparison by matched cohort before tuning.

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
| [48466085577](https://github.com/buster14a/buster/actions/runs/48466085577) | before | success / na | yes | 8.617 | 24 | 480 | 472 | 8 | [148881696894](https://github.com/buster14a/buster/actions/runs/48466085577/job/148881696894) Coverage record | [148878576662](https://github.com/buster14a/buster/actions/runs/48466085577/job/148878576662) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (435 s) |
| [48467164490](https://github.com/buster14a/buster/actions/runs/48467164490) | before | success / na | yes | 7.400 | 23 | 410 | 402 | 8 | [148884781857](https://github.com/buster14a/buster/actions/runs/48467164490/job/148884781857) Coverage record | [148882202257](https://github.com/buster14a/buster/actions/runs/48467164490/job/148882202257) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (365 s) |
| [48468096220](https://github.com/buster14a/buster/actions/runs/48468096220) | before | success / na | yes | 7.433 | 22 | 414 | 406 | 8 | [148887942498](https://github.com/buster14a/buster/actions/runs/48468096220/job/148887942498) Coverage record | [148885340601](https://github.com/buster14a/buster/actions/runs/48468096220/job/148885340601) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (368 s) |
| [48469033172](https://github.com/buster14a/buster/actions/runs/48469033172) | before | success / na | yes | 7.833 | 22 | 439 | 431 | 8 | [148891313378](https://github.com/buster14a/buster/actions/runs/48469033172/job/148891313378) Coverage record | [148888497048](https://github.com/buster14a/buster/actions/runs/48469033172/job/148888497048) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (391 s) |
| [48469995491](https://github.com/buster14a/buster/actions/runs/48469995491) | before | success / na | yes | 7.667 | 22 | 427 | 419 | 8 | [148894431832](https://github.com/buster14a/buster/actions/runs/48469995491/job/148894431832) Coverage record | [148891700753](https://github.com/buster14a/buster/actions/runs/48469995491/job/148891700753) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (382 s) |
| [48470943167](https://github.com/buster14a/buster/actions/runs/48470943167) | before | success / na | yes | 6.267 | 23 | 345 | 337 | 8 | [148897005615](https://github.com/buster14a/buster/actions/runs/48470943167/job/148897005615) Coverage record | [148894864787](https://github.com/buster14a/buster/actions/runs/48470943167/job/148894864787) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (302 s) |
| [48471733801](https://github.com/buster14a/buster/actions/runs/48471733801) | before | success / na | yes | 9.267 | 23 | 523 | 514 | 9 | [148900955733](https://github.com/buster14a/buster/actions/runs/48471733801/job/148900955733) Coverage record | [148897577642](https://github.com/buster14a/buster/actions/runs/48471733801/job/148897577642) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (477 s) |
| [48472873943](https://github.com/buster14a/buster/actions/runs/48472873943) | before | success / na | yes | 10.817 | 22 | 615 | 606 | 9 | [148905383082](https://github.com/buster14a/buster/actions/runs/48472873943/job/148905383082) Coverage record | [148901407447](https://github.com/buster14a/buster/actions/runs/48472873943/job/148901407447) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (566 s) |
| [48474196042](https://github.com/buster14a/buster/actions/runs/48474196042) | before | success / na | yes | 9.000 | 22 | 510 | 502 | 8 | [148909048801](https://github.com/buster14a/buster/actions/runs/48474196042/job/148909048801) Coverage record | [148905817396](https://github.com/buster14a/buster/actions/runs/48474196042/job/148905817396) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (462 s) |
| [48475340627](https://github.com/buster14a/buster/actions/runs/48475340627) | before | success / na | yes | 8.317 | 26 | 466 | 458 | 8 | [148912472933](https://github.com/buster14a/buster/actions/runs/48475340627/job/148912472933) Coverage record | [148909598553](https://github.com/buster14a/buster/actions/runs/48475340627/job/148909598553) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (423 s) |
| [48476325263](https://github.com/buster14a/buster/actions/runs/48476325263) | before | success / na | yes | 6.850 | 26 | 382 | 373 | 9 | [148915227997](https://github.com/buster14a/buster/actions/runs/48476325263/job/148915227997) Coverage record | [148912842490](https://github.com/buster14a/buster/actions/runs/48476325263/job/148912842490) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (338 s) |
| [48477203890](https://github.com/buster14a/buster/actions/runs/48477203890) | before | success / na | yes | 7.500 | 22 | 419 | 411 | 8 | [148918514272](https://github.com/buster14a/buster/actions/runs/48477203890/job/148918514272) Coverage record | [148915789310](https://github.com/buster14a/buster/actions/runs/48477203890/job/148915789310) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (375 s) |
| [48478186661](https://github.com/buster14a/buster/actions/runs/48478186661) | before | success / na | yes | 6.783 | 23 | 376 | 368 | 8 | [148921408615](https://github.com/buster14a/buster/actions/runs/48478186661/job/148921408615) Coverage record | [148919039573](https://github.com/buster14a/buster/actions/runs/48478186661/job/148919039573) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (330 s) |
| [48479068450](https://github.com/buster14a/buster/actions/runs/48479068450) | before | success / na | yes | 9.733 | 23 | 554 | 547 | 7 | [148925670424](https://github.com/buster14a/buster/actions/runs/48479068450/job/148925670424) Coverage record | [148921990101](https://github.com/buster14a/buster/actions/runs/48479068450/job/148921990101) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (511 s) |
| [48480283759](https://github.com/buster14a/buster/actions/runs/48480283759) | before | success / na | yes | 7.617 | 23 | 421 | 413 | 8 | [148928735694](https://github.com/buster14a/buster/actions/runs/48480283759/job/148928735694) Coverage record | [148926090959](https://github.com/buster14a/buster/actions/runs/48480283759/job/148926090959) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (377 s) |
| [48481217161](https://github.com/buster14a/buster/actions/runs/48481217161) | before | success / na | yes | 10.083 | 21 | 575 | 566 | 9 | [148932977614](https://github.com/buster14a/buster/actions/runs/48481217161/job/148932977614) Coverage record | [148929231684](https://github.com/buster14a/buster/actions/runs/48481217161/job/148929231684) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (525 s) |
| [48482510772](https://github.com/buster14a/buster/actions/runs/48482510772) | before | success / na | yes | 9.083 | 21 | 513 | 504 | 9 | [148936774261](https://github.com/buster14a/buster/actions/runs/48482510772/job/148936774261) Coverage record | [148933551716](https://github.com/buster14a/buster/actions/runs/48482510772/job/148933551716) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (456 s) |
| [48483653845](https://github.com/buster14a/buster/actions/runs/48483653845) | before | success / na | yes | 8.817 | 23 | 498 | 489 | 9 | [148940653209](https://github.com/buster14a/buster/actions/runs/48483653845/job/148940653209) Coverage record | [148937318652](https://github.com/buster14a/buster/actions/runs/48483653845/job/148937318652) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (454 s) |
| [48484795648](https://github.com/buster14a/buster/actions/runs/48484795648) | before | success / na | yes | 7.033 | 24 | 385 | 377 | 8 | [148943661545](https://github.com/buster14a/buster/actions/runs/48484795648/job/148943661545) Coverage record | [148941109222](https://github.com/buster14a/buster/actions/runs/48484795648/job/148941109222) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (339 s) |
| [48485735518](https://github.com/buster14a/buster/actions/runs/48485735518) | before | success / na | yes | 8.967 | 24 | 502 | 494 | 8 | [148947659822](https://github.com/buster14a/buster/actions/runs/48485735518/job/148947659822) Coverage record | [148944233056](https://github.com/buster14a/buster/actions/runs/48485735518/job/148944233056) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (457 s) |
| [48486878995](https://github.com/buster14a/buster/actions/runs/48486878995) | before | success / na | yes | 6.900 | 25 | 375 | 368 | 7 | [148950573022](https://github.com/buster14a/buster/actions/runs/48486878995/job/148950573022) Coverage record | [148948067956](https://github.com/buster14a/buster/actions/runs/48486878995/job/148948067956) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (331 s) |
| [48487735752](https://github.com/buster14a/buster/actions/runs/48487735752) | before | success / na | yes | 8.550 | 23 | 479 | 471 | 8 | [148954259651](https://github.com/buster14a/buster/actions/runs/48487735752/job/148954259651) Coverage record | [148950937967](https://github.com/buster14a/buster/actions/runs/48487735752/job/148950937967) Native tests and benchmarks on Benchpress (Ryzen 7 9700X) (436 s) |
| [48646853116](https://github.com/buster14a/buster/actions/runs/48646853116) | before | success / na | yes | 417.150 | 65 | 2295 | 2284 | 11 | [149536838568](https://github.com/buster14a/buster/actions/runs/48646853116/job/149536838568) Coverage record | [149512147935](https://github.com/buster14a/buster/actions/runs/48646853116/job/149512147935) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 3 (sqlite-full) (2179 s) |
| [48672041384](https://github.com/buster14a/buster/actions/runs/48672041384) | before | failure / na | yes | 399.433 | 51 | 2147 | 2133 | 14 | [149619549873](https://github.com/buster14a/buster/actions/runs/48672041384/job/149619549873) Coverage record | [149601027556](https://github.com/buster14a/buster/actions/runs/48672041384/job/149601027556) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 3 (sqlite-full) (2028 s) |
| [48686889837](https://github.com/buster14a/buster/actions/runs/48686889837) | before | failure / na | yes | 437.400 | 59 | 4335 | 3603 | 732 | [149685331724](https://github.com/buster14a/buster/actions/runs/48686889837/job/149685331724) Coverage record | [149652557170](https://github.com/buster14a/buster/actions/runs/48686889837/job/149652557170) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2199 s) |
| [48686960799](https://github.com/buster14a/buster/actions/runs/48686960799) | before | success / na | yes | 50.450 | 1149 | 4084 | 2991 | 1093 | [149683723694](https://github.com/buster14a/buster/actions/runs/48686960799/job/149683723694) compiler-portfolio-report | [149652413390](https://github.com/buster14a/buster/actions/runs/48686960799/job/149652413390) prepare-zen5 / prepare (1045 s) |
| [48696122886](https://github.com/buster14a/buster/actions/runs/48696122886) | before | failure / na | yes | 457.983 | 55 | 3837 | 3806 | 31 | [149711520880](https://github.com/buster14a/buster/actions/runs/48696122886/job/149711520880) Coverage record | [149684206424](https://github.com/buster14a/buster/actions/runs/48696122886/job/149684206424) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 3 (sqlite-full) (2137 s) |
| [48875251074](https://github.com/buster14a/buster/actions/runs/48875251074) | before | success / na | yes | 429.367 | 48 | 2263 | 2253 | 10 | [150324570972](https://github.com/buster14a/buster/actions/runs/48875251074/job/150324570972) Coverage record | [150302748091](https://github.com/buster14a/buster/actions/runs/48875251074/job/150302748091) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2169 s) |
| [48910009570](https://github.com/buster14a/buster/actions/runs/48910009570) | before | failure / na | yes | 40.767 | 1113 | 2421 | 2396 | 25 | [150437895111](https://github.com/buster14a/buster/actions/runs/48910009570/job/150437895111) Coverage record | [150422829797](https://github.com/buster14a/buster/actions/runs/48910009570/job/150422829797) prepare-zen5 / prepare (1022 s) |
| [49025876740](https://github.com/buster14a/buster/actions/runs/49025876740) | before | failure / na | yes | 443.917 | 60 | 3024 | 3015 | 9 | [150814416425](https://github.com/buster14a/buster/actions/runs/49025876740/job/150814416425) Coverage record | [150798525655](https://github.com/buster14a/buster/actions/runs/49025876740/job/150798525655) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 1 (sqlite-full) (2920 s) |
| [49048888888](https://github.com/buster14a/buster/actions/runs/49048888888) | before | failure / na | yes | 41.667 | 1189 | 2501 | 2472 | 29 | [150884937931](https://github.com/buster14a/buster/actions/runs/49048888888/job/150884937931) Coverage record | [150873052086](https://github.com/buster14a/buster/actions/runs/49048888888/job/150873052086) prepare-zen5 / prepare (1090 s) |
| [49163645599](https://github.com/buster14a/buster/actions/runs/49163645599) | before | success / na | yes | 422.883 | 56 | 2223 | 2214 | 9 | [151250712241](https://github.com/buster14a/buster/actions/runs/49163645599/job/151250712241) Coverage record | [151238509796](https://github.com/buster14a/buster/actions/runs/49163645599/job/151238509796) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 3 (sqlite-full) (2121 s) |
| [49188940416](https://github.com/buster14a/buster/actions/runs/49188940416) | before | failure / na | yes | 21.033 | 1209 | 1242 | 1233 | 9 | [151326825893](https://github.com/buster14a/buster/actions/runs/49188940416/job/151326825893) Coverage record | [151319420425](https://github.com/buster14a/buster/actions/runs/49188940416/job/151319420425) prepare-zen5 / prepare (1148 s) |
| [49239951557](https://github.com/buster14a/buster/actions/runs/49239951557) | before | cancelled / na | yes | 97.633 | 51 | 330 | 318 | 12 | [151486361486](https://github.com/buster14a/buster/actions/runs/49239951557/job/151486361486) Coverage record | [151484362842](https://github.com/buster14a/buster/actions/runs/49239951557/job/151484362842) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 4 (Clang 23, none address thread memory, O3) (220 s) |
| [49240027287](https://github.com/buster14a/buster/actions/runs/49240027287) | before | cancelled / na | yes | 84.133 | 58 | 304 | 292 | 12 | [151486393478](https://github.com/buster14a/buster/actions/runs/49240027287/job/151486393478) Coverage record | [151484702161](https://github.com/buster14a/buster/actions/runs/49240027287/job/151484702161) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 33 (Clang 23, none address thread memory, O3) (187 s) |
| [49241796933](https://github.com/buster14a/buster/actions/runs/49241796933) | before | failure / na | yes | 443.867 | 52 | 3006 | 2947 | 59 | [151516824741](https://github.com/buster14a/buster/actions/runs/49241796933/job/151516824741) Coverage record | [151490458918](https://github.com/buster14a/buster/actions/runs/49241796933/job/151490458918) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2508 s) |
| [49241802539](https://github.com/buster14a/buster/actions/runs/49241802539) | before | failure / na | yes | 428.450 | 58 | 2672 | 2655 | 17 | [151513694438](https://github.com/buster14a/buster/actions/runs/49241802539/job/151513694438) Coverage record | [151490511465](https://github.com/buster14a/buster/actions/runs/49241802539/job/151490511465) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2215 s) |
| [49254985690](https://github.com/buster14a/buster/actions/runs/49254985690) | before | failure / na | yes | 441.200 | 49 | 2780 | 2766 | 14 | [151562341569](https://github.com/buster14a/buster/actions/runs/49254985690/job/151562341569) Coverage record | [151534920085](https://github.com/buster14a/buster/actions/runs/49254985690/job/151534920085) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2653 s) |
| [49262650768](https://github.com/buster14a/buster/actions/runs/49262650768) | before | cancelled / na | yes | 217.000 | 56 | 646 | 634 | 12 | [151566638403](https://github.com/buster14a/buster/actions/runs/49262650768/job/151566638403) Coverage record | [151561191611](https://github.com/buster14a/buster/actions/runs/49262650768/job/151561191611) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 4 (Clang 23, none address thread memory, O3) (514 s) |
| [49265951826](https://github.com/buster14a/buster/actions/runs/49265951826) | before | failure / na | yes | 414.283 | 66 | 2541 | 2525 | 16 | [151596957466](https://github.com/buster14a/buster/actions/runs/49265951826/job/151596957466) Coverage record | [151572542422](https://github.com/buster14a/buster/actions/runs/49265951826/job/151572542422) Tests on Ubuntu 26.04 (native, none, O3) / SQLite's full Tcl suite by both tiers against clang's (Clang 23, native, none) / Vector draw 1, candidate 2 (sqlite-full) (2387 s) |
| [49281131835](https://github.com/buster14a/buster/actions/runs/49281131835) | before | cancelled / invalidated | yes | 348.000 | 44 | 1180 | 1170 | 10 | [151635823240](https://github.com/buster14a/buster/actions/runs/49281131835/job/151635823240) Coverage record | [151624479371](https://github.com/buster14a/buster/actions/runs/49281131835/job/151624479371) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 8 (Clang 23, none address thread memory, O3) (1045 s) |
| [49287121893](https://github.com/buster14a/buster/actions/runs/49287121893) | before | cancelled / invalidated | yes | 292.883 | 52 | 899 | 893 | 6 | [151653736637](https://github.com/buster14a/buster/actions/runs/49287121893/job/151653736637) Coverage record | [151645193377](https://github.com/buster14a/buster/actions/runs/49287121893/job/151645193377) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 3 (fuzz) (769 s) |
| [49288942123](https://github.com/buster14a/buster/actions/runs/49288942123) | before | cancelled / invalidated | yes | 123.600 | 178 | 408 | 400 | 8 | [151655059847](https://github.com/buster14a/buster/actions/runs/49288942123/job/151655059847) Coverage record | [151651506050](https://github.com/buster14a/buster/actions/runs/49288942123/job/151651506050) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 22 (Clang 23, none address thread memory, O3) (279 s) |
| [49289841955](https://github.com/buster14a/buster/actions/runs/49289841955) | before | cancelled / invalidated | yes | 250.783 | 128 | 794 | 787 | 7 | [151662247637](https://github.com/buster14a/buster/actions/runs/49289841955/job/151662247637) Coverage record | [151654716007](https://github.com/buster14a/buster/actions/runs/49289841955/job/151654716007) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 2 (fuzz) (658 s) |
| [49290086111](https://github.com/buster14a/buster/actions/runs/49290086111) | before | cancelled / invalidated | yes | 284.050 | 57 | 834 | 826 | 8 | [151663601195](https://github.com/buster14a/buster/actions/runs/49290086111/job/151663601195) Coverage record | [151655572877](https://github.com/buster14a/buster/actions/runs/49290086111/job/151655572877) libFuzzer (ASan + UBSan + leaks) / Vector draw 1, candidate 6 (fuzz) (702 s) |
| [49292309654](https://github.com/buster14a/buster/actions/runs/49292309654) | before | cancelled / invalidated | yes | 361.867 | 54 | 1414 | 1405 | 9 | [151677926775](https://github.com/buster14a/buster/actions/runs/49292309654/job/151677926775) Coverage record | [151663217247](https://github.com/buster14a/buster/actions/runs/49292309654/job/151663217247) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 9 (Clang 23, none address thread memory, O3) (1269 s) |
| [49297474084](https://github.com/buster14a/buster/actions/runs/49297474084) | before | success / merged | yes | 369.283 | 32 | 1591 | 1582 | 9 | [151698390782](https://github.com/buster14a/buster/actions/runs/49297474084/job/151698390782) Coverage record | [151680864453](https://github.com/buster14a/buster/actions/runs/49297474084/job/151680864453) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 2 (regressions) (1523 s) |
| [49302444910](https://github.com/buster14a/buster/actions/runs/49302444910) | before | success / merged | yes | 332.283 | 55 | 1444 | 1434 | 10 | [151714965874](https://github.com/buster14a/buster/actions/runs/49302444910/job/151714965874) Coverage record | [151698826195](https://github.com/buster14a/buster/actions/runs/49302444910/job/151698826195) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 7 (Clang 23, none address thread memory, O3) (1327 s) |
| [49307575735](https://github.com/buster14a/buster/actions/runs/49307575735) | before | success / merged | yes | 328.017 | 146 | 1442 | 1431 | 11 | [151733717670](https://github.com/buster14a/buster/actions/runs/49307575735/job/151733717670) Coverage record | [151716718127](https://github.com/buster14a/buster/actions/runs/49307575735/job/151716718127) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 6 (Clang 23, none address thread memory, O3) (1345 s) |
| [49318224161](https://github.com/buster14a/buster/actions/runs/49318224161) | before | success / merged | yes | 337.783 | 150 | 1617 | 1609 | 8 | [151774888454](https://github.com/buster14a/buster/actions/runs/49318224161/job/151774888454) Coverage record | [151754630637](https://github.com/buster14a/buster/actions/runs/49318224161/job/151754630637) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 11 (Clang 23, none address thread memory, O3) (1515 s) |
| [49318244534](https://github.com/buster14a/buster/actions/runs/49318244534) | before | success / merged | yes | 341.900 | 150 | 1648 | 1637 | 11 | [151775345547](https://github.com/buster14a/buster/actions/runs/49318244534/job/151775345547) Coverage record | [151754878984](https://github.com/buster14a/buster/actions/runs/49318244534/job/151754878984) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 15 (Clang 23, none address thread memory, O3) (1532 s) |
| [49318345414](https://github.com/buster14a/buster/actions/runs/49318345414) | before | cancelled / invalidated | yes | 273.167 | 161 | 972 | 965 | 7 | [151766826844](https://github.com/buster14a/buster/actions/runs/49318345414/job/151766826844) Coverage record | [151755302136](https://github.com/buster14a/buster/actions/runs/49318345414/job/151755302136) libFuzzer (ASan + UBSan + leaks) / Vector draw 2, candidate 1 (fuzz) (827 s) |
| [49318413595](https://github.com/buster14a/buster/actions/runs/49318413595) | before | cancelled / invalidated | yes | 373.800 | 33 | 1707 | 1699 | 8 | [151776721571](https://github.com/buster14a/buster/actions/runs/49318413595/job/151776721571) Coverage record | [151754906952](https://github.com/buster14a/buster/actions/runs/49318413595/job/151754906952) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 1 (regressions) (1614 s) |
| [49324264206](https://github.com/buster14a/buster/actions/runs/49324264206) | before | success / merged | yes | 383.400 | 33 | 1750 | 1741 | 9 | [151798217882](https://github.com/buster14a/buster/actions/runs/49324264206/job/151798217882) Coverage record | [151775949780](https://github.com/buster14a/buster/actions/runs/49324264206/job/151775949780) Auxiliary (build.yml) / Fresh, incremental, failed and switched builds (Clang 23, native) / Vector draw 1, candidate 3 (regressions) (1685 s) |
| [49335205168](https://github.com/buster14a/buster/actions/runs/49335205168) | before | success / merged | yes | 323.983 | 138 | 1597 | 1586 | 11 | [151835715968](https://github.com/buster14a/buster/actions/runs/49335205168/job/151835715968) Coverage record | [151815971876](https://github.com/buster14a/buster/actions/runs/49335205168/job/151815971876) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 29 (Clang 23, none address thread memory, O3) (1470 s) |
| [49336059649](https://github.com/buster14a/buster/actions/runs/49336059649) | before | success / merged | yes | 334.500 | 175 | 1706 | 1694 | 12 | [151840062386](https://github.com/buster14a/buster/actions/runs/49336059649/job/151840062386) Coverage record | [151819114935](https://github.com/buster14a/buster/actions/runs/49336059649/job/151819114935) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 13 (Clang 23, none address thread memory, O3) (1573 s) |
| [49340286175](https://github.com/buster14a/buster/actions/runs/49340286175) | before | cancelled / invalidated | yes | 329.817 | 180 | 1609 | 1600 | 9 | [151853744637](https://github.com/buster14a/buster/actions/runs/49340286175/job/151853744637) Coverage record | [151834245258](https://github.com/buster14a/buster/actions/runs/49340286175/job/151834245258) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 14 (Clang 23, none address thread memory, O3) (1488 s) |
| [49340775490](https://github.com/buster14a/buster/actions/runs/49340775490) | before | cancelled / invalidated | yes | 307.150 | 139 | 1521 | 1514 | 7 | [151854495242](https://github.com/buster14a/buster/actions/runs/49340775490/job/151854495242) Coverage record | [151835976740](https://github.com/buster14a/buster/actions/runs/49340775490/job/151835976740) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 11 (Clang 23, none address thread memory, O3) (1386 s) |
| [49344331320](https://github.com/buster14a/buster/actions/runs/49344331320) | before | cancelled / invalidated | yes | 155.500 | 126 | 532 | 525 | 7 | [151854558910](https://github.com/buster14a/buster/actions/runs/49344331320/job/151854558910) Coverage record | [151848710836](https://github.com/buster14a/buster/actions/runs/49344331320/job/151848710836) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 16 (Clang 23, none address thread memory, O3) (398 s) |
| [49345898459](https://github.com/buster14a/buster/actions/runs/49345898459) | before | cancelled / invalidated | yes | 92.150 | 146 | 365 | 352 | 13 | [151857886342](https://github.com/buster14a/buster/actions/runs/49345898459/job/151857886342) Coverage record | [151854299095](https://github.com/buster14a/buster/actions/runs/49345898459/job/151854299095) Tests on Ubuntu 26.04 (native, none, O3) / Vector draw 1, candidate 8 (Clang 23, none, O3) (220 s) |
| [49345903500](https://github.com/buster14a/buster/actions/runs/49345903500) | before | cancelled / invalidated | yes | 92.567 | 157 | 354 | 346 | 8 | [151857851535](https://github.com/buster14a/buster/actions/runs/49345903500/job/151857851535) Coverage record | [151854300346](https://github.com/buster14a/buster/actions/runs/49345903500/job/151854300346) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 17 (Clang 23, none address thread memory, O3) (221 s) |
| [49345908157](https://github.com/buster14a/buster/actions/runs/49345908157) | before | cancelled / invalidated | yes | 90.917 | 179 | 356 | 348 | 8 | [151857860015](https://github.com/buster14a/buster/actions/runs/49345908157/job/151857860015) Coverage record | [151854438031](https://github.com/buster14a/buster/actions/runs/49345908157/job/151854438031) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 18 (Clang 23, none address thread memory, O3) (213 s) |
| [49346780948](https://github.com/buster14a/buster/actions/runs/49346780948) | before | success / merged | partial/unknown | 318.783 | 143 | unknown | unknown | unknown | [151857640668](https://github.com/buster14a/buster/actions/runs/49346780948/job/151857640668) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 17 (Clang 23, none address thread memory, O3) | [151857640668](https://github.com/buster14a/buster/actions/runs/49346780948/job/151857640668) Tests on Ubuntu 26.04 (vector, none address thread memory, O3) / Vector draw 1, candidate 17 (Clang 23, none address thread memory, O3) (1491 s) |
| [49346784661](https://github.com/buster14a/buster/actions/runs/49346784661) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49346793105](https://github.com/buster14a/buster/actions/runs/49346793105) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49348922946](https://github.com/buster14a/buster/actions/runs/49348922946) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353559451](https://github.com/buster14a/buster/actions/runs/49353559451) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49357355413](https://github.com/buster14a/buster/actions/runs/49357355413) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49357789042](https://github.com/buster14a/buster/actions/runs/49357789042) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49357883691](https://github.com/buster14a/buster/actions/runs/49357883691) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49359151659](https://github.com/buster14a/buster/actions/runs/49359151659) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49361762686](https://github.com/buster14a/buster/actions/runs/49361762686) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49362854466](https://github.com/buster14a/buster/actions/runs/49362854466) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49364699159](https://github.com/buster14a/buster/actions/runs/49364699159) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49370005953](https://github.com/buster14a/buster/actions/runs/49370005953) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49370307927](https://github.com/buster14a/buster/actions/runs/49370307927) | before | cancelled / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49370544590](https://github.com/buster14a/buster/actions/runs/49370544590) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49370753895](https://github.com/buster14a/buster/actions/runs/49370753895) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371174652](https://github.com/buster14a/buster/actions/runs/49371174652) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371448771](https://github.com/buster14a/buster/actions/runs/49371448771) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372072017](https://github.com/buster14a/buster/actions/runs/49372072017) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372429654](https://github.com/buster14a/buster/actions/runs/49372429654) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372592958](https://github.com/buster14a/buster/actions/runs/49372592958) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372882182](https://github.com/buster14a/buster/actions/runs/49372882182) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373499609](https://github.com/buster14a/buster/actions/runs/49373499609) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373533021](https://github.com/buster14a/buster/actions/runs/49373533021) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373854916](https://github.com/buster14a/buster/actions/runs/49373854916) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373856868](https://github.com/buster14a/buster/actions/runs/49373856868) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49374118887](https://github.com/buster14a/buster/actions/runs/49374118887) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49374592104](https://github.com/buster14a/buster/actions/runs/49374592104) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375016710](https://github.com/buster14a/buster/actions/runs/49375016710) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375093556](https://github.com/buster14a/buster/actions/runs/49375093556) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375330719](https://github.com/buster14a/buster/actions/runs/49375330719) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375546673](https://github.com/buster14a/buster/actions/runs/49375546673) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375842824](https://github.com/buster14a/buster/actions/runs/49375842824) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49376173637](https://github.com/buster14a/buster/actions/runs/49376173637) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49376434601](https://github.com/buster14a/buster/actions/runs/49376434601) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49376854192](https://github.com/buster14a/buster/actions/runs/49376854192) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49377292937](https://github.com/buster14a/buster/actions/runs/49377292937) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49377730382](https://github.com/buster14a/buster/actions/runs/49377730382) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49378168985](https://github.com/buster14a/buster/actions/runs/49378168985) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49378674100](https://github.com/buster14a/buster/actions/runs/49378674100) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379003124](https://github.com/buster14a/buster/actions/runs/49379003124) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379084038](https://github.com/buster14a/buster/actions/runs/49379084038) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379534560](https://github.com/buster14a/buster/actions/runs/49379534560) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379736034](https://github.com/buster14a/buster/actions/runs/49379736034) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380149298](https://github.com/buster14a/buster/actions/runs/49380149298) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380559328](https://github.com/buster14a/buster/actions/runs/49380559328) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380768143](https://github.com/buster14a/buster/actions/runs/49380768143) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380899131](https://github.com/buster14a/buster/actions/runs/49380899131) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49381105968](https://github.com/buster14a/buster/actions/runs/49381105968) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49381523901](https://github.com/buster14a/buster/actions/runs/49381523901) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49381981957](https://github.com/buster14a/buster/actions/runs/49381981957) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49382447967](https://github.com/buster14a/buster/actions/runs/49382447967) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49382773051](https://github.com/buster14a/buster/actions/runs/49382773051) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49382981624](https://github.com/buster14a/buster/actions/runs/49382981624) | before | failure / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383171893](https://github.com/buster14a/buster/actions/runs/49383171893) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383514762](https://github.com/buster14a/buster/actions/runs/49383514762) | before | success / unknown | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383694199](https://github.com/buster14a/buster/actions/runs/49383694199) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383941502](https://github.com/buster14a/buster/actions/runs/49383941502) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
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
| [48284576619](https://github.com/buster14a/buster/actions/runs/48284576619) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48284854445](https://github.com/buster14a/buster/actions/runs/48284854445) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48288451792](https://github.com/buster14a/buster/actions/runs/48288451792) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48288889395](https://github.com/buster14a/buster/actions/runs/48288889395) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290104649](https://github.com/buster14a/buster/actions/runs/48290104649) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290138591](https://github.com/buster14a/buster/actions/runs/48290138591) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290322459](https://github.com/buster14a/buster/actions/runs/48290322459) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290860144](https://github.com/buster14a/buster/actions/runs/48290860144) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48291276578](https://github.com/buster14a/buster/actions/runs/48291276578) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48291348966](https://github.com/buster14a/buster/actions/runs/48291348966) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48295273779](https://github.com/buster14a/buster/actions/runs/48295273779) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48301701117](https://github.com/buster14a/buster/actions/runs/48301701117) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48302112039](https://github.com/buster14a/buster/actions/runs/48302112039) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48313194819](https://github.com/buster14a/buster/actions/runs/48313194819) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48370426434](https://github.com/buster14a/buster/actions/runs/48370426434) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48569653690](https://github.com/buster14a/buster/actions/runs/48569653690) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48576131136](https://github.com/buster14a/buster/actions/runs/48576131136) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48581005331](https://github.com/buster14a/buster/actions/runs/48581005331) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48584326469](https://github.com/buster14a/buster/actions/runs/48584326469) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48591171750](https://github.com/buster14a/buster/actions/runs/48591171750) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592645018](https://github.com/buster14a/buster/actions/runs/48592645018) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592965592](https://github.com/buster14a/buster/actions/runs/48592965592) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48594213208](https://github.com/buster14a/buster/actions/runs/48594213208) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595453787](https://github.com/buster14a/buster/actions/runs/48595453787) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595787174](https://github.com/buster14a/buster/actions/runs/48595787174) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48659102221](https://github.com/buster14a/buster/actions/runs/48659102221) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386164](https://github.com/buster14a/buster/actions/runs/49108386164) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769914](https://github.com/buster14a/buster/actions/runs/49112769914) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377723](https://github.com/buster14a/buster/actions/runs/49114377723) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614480](https://github.com/buster14a/buster/actions/runs/49117614480) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131470](https://github.com/buster14a/buster/actions/runs/49153131470) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806319](https://github.com/buster14a/buster/actions/runs/49241806319) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622094](https://github.com/buster14a/buster/actions/runs/49290622094) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315829945](https://github.com/buster14a/buster/actions/runs/49315829945) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49321507468](https://github.com/buster14a/buster/actions/runs/49321507468) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49323179370](https://github.com/buster14a/buster/actions/runs/49323179370) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49324386487](https://github.com/buster14a/buster/actions/runs/49324386487) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49327922012](https://github.com/buster14a/buster/actions/runs/49327922012) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49342206773](https://github.com/buster14a/buster/actions/runs/49342206773) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49344308005](https://github.com/buster14a/buster/actions/runs/49344308005) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290138666](https://github.com/buster14a/buster/actions/runs/48290138666) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290322061](https://github.com/buster14a/buster/actions/runs/48290322061) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48290859807](https://github.com/buster14a/buster/actions/runs/48290859807) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48291276751](https://github.com/buster14a/buster/actions/runs/48291276751) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48291348923](https://github.com/buster14a/buster/actions/runs/48291348923) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48295273947](https://github.com/buster14a/buster/actions/runs/48295273947) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48301701102](https://github.com/buster14a/buster/actions/runs/48301701102) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48302111850](https://github.com/buster14a/buster/actions/runs/48302111850) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48313194824](https://github.com/buster14a/buster/actions/runs/48313194824) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48347396868](https://github.com/buster14a/buster/actions/runs/48347396868) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48370426898](https://github.com/buster14a/buster/actions/runs/48370426898) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48569654422](https://github.com/buster14a/buster/actions/runs/48569654422) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48576131235](https://github.com/buster14a/buster/actions/runs/48576131235) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48581005216](https://github.com/buster14a/buster/actions/runs/48581005216) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48584327128](https://github.com/buster14a/buster/actions/runs/48584327128) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48591172097](https://github.com/buster14a/buster/actions/runs/48591172097) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592645012](https://github.com/buster14a/buster/actions/runs/48592645012) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48592965638](https://github.com/buster14a/buster/actions/runs/48592965638) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48594213362](https://github.com/buster14a/buster/actions/runs/48594213362) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595454022](https://github.com/buster14a/buster/actions/runs/48595454022) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48595787185](https://github.com/buster14a/buster/actions/runs/48595787185) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48659102255](https://github.com/buster14a/buster/actions/runs/48659102255) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386218](https://github.com/buster14a/buster/actions/runs/49108386218) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769928](https://github.com/buster14a/buster/actions/runs/49112769928) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377831](https://github.com/buster14a/buster/actions/runs/49114377831) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614477](https://github.com/buster14a/buster/actions/runs/49117614477) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131632](https://github.com/buster14a/buster/actions/runs/49153131632) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806549](https://github.com/buster14a/buster/actions/runs/49241806549) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49245942133](https://github.com/buster14a/buster/actions/runs/49245942133) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49249473526](https://github.com/buster14a/buster/actions/runs/49249473526) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622121](https://github.com/buster14a/buster/actions/runs/49290622121) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830454](https://github.com/buster14a/buster/actions/runs/49315830454) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49321507460](https://github.com/buster14a/buster/actions/runs/49321507460) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49323179496](https://github.com/buster14a/buster/actions/runs/49323179496) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49324386966](https://github.com/buster14a/buster/actions/runs/49324386966) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49327922615](https://github.com/buster14a/buster/actions/runs/49327922615) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49342206926](https://github.com/buster14a/buster/actions/runs/49342206926) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49343159690](https://github.com/buster14a/buster/actions/runs/49343159690) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49344308096](https://github.com/buster14a/buster/actions/runs/49344308096) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353430401](https://github.com/buster14a/buster/actions/runs/49353430401) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49417826183](https://github.com/buster14a/buster/actions/runs/49417826183) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49418369224](https://github.com/buster14a/buster/actions/runs/49418369224) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419943037](https://github.com/buster14a/buster/actions/runs/49419943037) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420237131](https://github.com/buster14a/buster/actions/runs/49420237131) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49427345748](https://github.com/buster14a/buster/actions/runs/49427345748) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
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
| [48135552861](https://github.com/buster14a/buster/actions/runs/48135552861) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093285](https://github.com/buster14a/buster/actions/runs/48145093285) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145600082](https://github.com/buster14a/buster/actions/runs/48145600082) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48423313196](https://github.com/buster14a/buster/actions/runs/48423313196) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48683063480](https://github.com/buster14a/buster/actions/runs/48683063480) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48908358184](https://github.com/buster14a/buster/actions/runs/48908358184) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49039563378](https://github.com/buster14a/buster/actions/runs/49039563378) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386187](https://github.com/buster14a/buster/actions/runs/49108386187) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769995](https://github.com/buster14a/buster/actions/runs/49112769995) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377725](https://github.com/buster14a/buster/actions/runs/49114377725) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614526](https://github.com/buster14a/buster/actions/runs/49117614526) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131548](https://github.com/buster14a/buster/actions/runs/49153131548) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49176515937](https://github.com/buster14a/buster/actions/runs/49176515937) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806458](https://github.com/buster14a/buster/actions/runs/49241806458) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439587488](https://github.com/buster14a/buster/actions/runs/49439587488) | after | partial / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49439590535](https://github.com/buster14a/buster/actions/runs/49439590535) | after | partial / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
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
| [48135553040](https://github.com/buster14a/buster/actions/runs/48135553040) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093454](https://github.com/buster14a/buster/actions/runs/48145093454) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48347396677](https://github.com/buster14a/buster/actions/runs/48347396677) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830180](https://github.com/buster14a/buster/actions/runs/49315830180) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49391549603](https://github.com/buster14a/buster/actions/runs/49391549603) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [43454495664](https://github.com/buster14a/buster/actions/runs/43454495664) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48759743141](https://github.com/buster14a/buster/actions/runs/48759743141) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48745197760](https://github.com/buster14a/buster/actions/runs/48745197760) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48756480725](https://github.com/buster14a/buster/actions/runs/48756480725) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48767861131](https://github.com/buster14a/buster/actions/runs/48767861131) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48778184680](https://github.com/buster14a/buster/actions/runs/48778184680) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48823117783](https://github.com/buster14a/buster/actions/runs/48823117783) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48856794147](https://github.com/buster14a/buster/actions/runs/48856794147) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48877618773](https://github.com/buster14a/buster/actions/runs/48877618773) | before | cancelled / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48907073420](https://github.com/buster14a/buster/actions/runs/48907073420) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48947923151](https://github.com/buster14a/buster/actions/runs/48947923151) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48953615602](https://github.com/buster14a/buster/actions/runs/48953615602) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48961215183](https://github.com/buster14a/buster/actions/runs/48961215183) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48966100271](https://github.com/buster14a/buster/actions/runs/48966100271) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48973233955](https://github.com/buster14a/buster/actions/runs/48973233955) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48991882230](https://github.com/buster14a/buster/actions/runs/48991882230) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49006926339](https://github.com/buster14a/buster/actions/runs/49006926339) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49019432801](https://github.com/buster14a/buster/actions/runs/49019432801) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49038715315](https://github.com/buster14a/buster/actions/runs/49038715315) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49073946646](https://github.com/buster14a/buster/actions/runs/49073946646) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49078588990](https://github.com/buster14a/buster/actions/runs/49078588990) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49084471817](https://github.com/buster14a/buster/actions/runs/49084471817) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49090512163](https://github.com/buster14a/buster/actions/runs/49090512163) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49095540120](https://github.com/buster14a/buster/actions/runs/49095540120) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386185](https://github.com/buster14a/buster/actions/runs/49108386185) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769953](https://github.com/buster14a/buster/actions/runs/49112769953) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377790](https://github.com/buster14a/buster/actions/runs/49114377790) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614529](https://github.com/buster14a/buster/actions/runs/49117614529) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49120770377](https://github.com/buster14a/buster/actions/runs/49120770377) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49140153576](https://github.com/buster14a/buster/actions/runs/49140153576) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131579](https://github.com/buster14a/buster/actions/runs/49153131579) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153151622](https://github.com/buster14a/buster/actions/runs/49153151622) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49175476914](https://github.com/buster14a/buster/actions/runs/49175476914) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49220519808](https://github.com/buster14a/buster/actions/runs/49220519808) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49231669888](https://github.com/buster14a/buster/actions/runs/49231669888) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806366](https://github.com/buster14a/buster/actions/runs/49241806366) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49245347935](https://github.com/buster14a/buster/actions/runs/49245347935) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49254600992](https://github.com/buster14a/buster/actions/runs/49254600992) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49267293745](https://github.com/buster14a/buster/actions/runs/49267293745) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622045](https://github.com/buster14a/buster/actions/runs/49290622045) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49322352523](https://github.com/buster14a/buster/actions/runs/49322352523) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49366553170](https://github.com/buster14a/buster/actions/runs/49366553170) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49397049983](https://github.com/buster14a/buster/actions/runs/49397049983) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [42476815746](https://github.com/buster14a/buster/actions/runs/42476815746) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [42480834192](https://github.com/buster14a/buster/actions/runs/42480834192) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48153100676](https://github.com/buster14a/buster/actions/runs/48153100676) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49330582899](https://github.com/buster14a/buster/actions/runs/49330582899) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371344388](https://github.com/buster14a/buster/actions/runs/49371344388) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371434630](https://github.com/buster14a/buster/actions/runs/49371434630) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371517972](https://github.com/buster14a/buster/actions/runs/49371517972) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371744559](https://github.com/buster14a/buster/actions/runs/49371744559) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49371859119](https://github.com/buster14a/buster/actions/runs/49371859119) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372609282](https://github.com/buster14a/buster/actions/runs/49372609282) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372619794](https://github.com/buster14a/buster/actions/runs/49372619794) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49372953831](https://github.com/buster14a/buster/actions/runs/49372953831) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373523593](https://github.com/buster14a/buster/actions/runs/49373523593) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49373880521](https://github.com/buster14a/buster/actions/runs/49373880521) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49374013342](https://github.com/buster14a/buster/actions/runs/49374013342) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375004192](https://github.com/buster14a/buster/actions/runs/49375004192) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375093783](https://github.com/buster14a/buster/actions/runs/49375093783) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375200987](https://github.com/buster14a/buster/actions/runs/49375200987) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375497478](https://github.com/buster14a/buster/actions/runs/49375497478) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49375992131](https://github.com/buster14a/buster/actions/runs/49375992131) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49376356882](https://github.com/buster14a/buster/actions/runs/49376356882) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49376584246](https://github.com/buster14a/buster/actions/runs/49376584246) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49376736328](https://github.com/buster14a/buster/actions/runs/49376736328) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49377661310](https://github.com/buster14a/buster/actions/runs/49377661310) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49378065893](https://github.com/buster14a/buster/actions/runs/49378065893) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49378106835](https://github.com/buster14a/buster/actions/runs/49378106835) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49378896296](https://github.com/buster14a/buster/actions/runs/49378896296) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379154477](https://github.com/buster14a/buster/actions/runs/49379154477) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379259652](https://github.com/buster14a/buster/actions/runs/49379259652) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379277341](https://github.com/buster14a/buster/actions/runs/49379277341) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379306829](https://github.com/buster14a/buster/actions/runs/49379306829) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49379955002](https://github.com/buster14a/buster/actions/runs/49379955002) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380481370](https://github.com/buster14a/buster/actions/runs/49380481370) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380505458](https://github.com/buster14a/buster/actions/runs/49380505458) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380507466](https://github.com/buster14a/buster/actions/runs/49380507466) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380698429](https://github.com/buster14a/buster/actions/runs/49380698429) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49380907400](https://github.com/buster14a/buster/actions/runs/49380907400) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49381021200](https://github.com/buster14a/buster/actions/runs/49381021200) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49381891201](https://github.com/buster14a/buster/actions/runs/49381891201) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49382125466](https://github.com/buster14a/buster/actions/runs/49382125466) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49382242106](https://github.com/buster14a/buster/actions/runs/49382242106) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49382931603](https://github.com/buster14a/buster/actions/runs/49382931603) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383116006](https://github.com/buster14a/buster/actions/runs/49383116006) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49383534647](https://github.com/buster14a/buster/actions/runs/49383534647) | before | skipped / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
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
| [48734029200](https://github.com/buster14a/buster/actions/runs/48734029200) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48736296027](https://github.com/buster14a/buster/actions/runs/48736296027) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48752739763](https://github.com/buster14a/buster/actions/runs/48752739763) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48753726094](https://github.com/buster14a/buster/actions/runs/48753726094) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48889006696](https://github.com/buster14a/buster/actions/runs/48889006696) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48952792261](https://github.com/buster14a/buster/actions/runs/48952792261) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48953549743](https://github.com/buster14a/buster/actions/runs/48953549743) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48954020711](https://github.com/buster14a/buster/actions/runs/48954020711) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48969503679](https://github.com/buster14a/buster/actions/runs/48969503679) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49012634320](https://github.com/buster14a/buster/actions/runs/49012634320) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49026014620](https://github.com/buster14a/buster/actions/runs/49026014620) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49033013672](https://github.com/buster14a/buster/actions/runs/49033013672) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386295](https://github.com/buster14a/buster/actions/runs/49108386295) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769958](https://github.com/buster14a/buster/actions/runs/49112769958) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377833](https://github.com/buster14a/buster/actions/runs/49114377833) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614487](https://github.com/buster14a/buster/actions/runs/49117614487) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49130817453](https://github.com/buster14a/buster/actions/runs/49130817453) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131578](https://github.com/buster14a/buster/actions/runs/49153131578) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49159303409](https://github.com/buster14a/buster/actions/runs/49159303409) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806446](https://github.com/buster14a/buster/actions/runs/49241806446) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49254963762](https://github.com/buster14a/buster/actions/runs/49254963762) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49260485425](https://github.com/buster14a/buster/actions/runs/49260485425) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49262257907](https://github.com/buster14a/buster/actions/runs/49262257907) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49268832725](https://github.com/buster14a/buster/actions/runs/49268832725) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49269994679](https://github.com/buster14a/buster/actions/runs/49269994679) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49272494606](https://github.com/buster14a/buster/actions/runs/49272494606) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49274660449](https://github.com/buster14a/buster/actions/runs/49274660449) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49279133929](https://github.com/buster14a/buster/actions/runs/49279133929) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49285051300](https://github.com/buster14a/buster/actions/runs/49285051300) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622198](https://github.com/buster14a/buster/actions/runs/49290622198) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49296953282](https://github.com/buster14a/buster/actions/runs/49296953282) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315830366](https://github.com/buster14a/buster/actions/runs/49315830366) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49321507462](https://github.com/buster14a/buster/actions/runs/49321507462) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49323179703](https://github.com/buster14a/buster/actions/runs/49323179703) | before | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49324386732](https://github.com/buster14a/buster/actions/runs/49324386732) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49327922599](https://github.com/buster14a/buster/actions/runs/49327922599) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49342207116](https://github.com/buster14a/buster/actions/runs/49342207116) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49343159477](https://github.com/buster14a/buster/actions/runs/49343159477) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49344308216](https://github.com/buster14a/buster/actions/runs/49344308216) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353430339](https://github.com/buster14a/buster/actions/runs/49353430339) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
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
| [48135552697](https://github.com/buster14a/buster/actions/runs/48135552697) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48145093183](https://github.com/buster14a/buster/actions/runs/48145093183) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48147015600](https://github.com/buster14a/buster/actions/runs/48147015600) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48148016599](https://github.com/buster14a/buster/actions/runs/48148016599) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [48344358670](https://github.com/buster14a/buster/actions/runs/48344358670) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49108386199](https://github.com/buster14a/buster/actions/runs/49108386199) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49112769937](https://github.com/buster14a/buster/actions/runs/49112769937) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49114377762](https://github.com/buster14a/buster/actions/runs/49114377762) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49117614509](https://github.com/buster14a/buster/actions/runs/49117614509) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49153131563](https://github.com/buster14a/buster/actions/runs/49153131563) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49241806464](https://github.com/buster14a/buster/actions/runs/49241806464) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49290622089](https://github.com/buster14a/buster/actions/runs/49290622089) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49296953289](https://github.com/buster14a/buster/actions/runs/49296953289) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49315829899](https://github.com/buster14a/buster/actions/runs/49315829899) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49343159395](https://github.com/buster14a/buster/actions/runs/49343159395) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49353430396](https://github.com/buster14a/buster/actions/runs/49353430396) | before | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49419942808](https://github.com/buster14a/buster/actions/runs/49419942808) | after | cancelled / superseded-possible | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |
| [49420236987](https://github.com/buster14a/buster/actions/runs/49420236987) | after | success / na | partial/unknown | 0.000 | unknown | unknown | unknown | unknown | unknown | unknown |

## Collection limits and existing backlog reporting

The collector's raw API responses and normalized facts preserve the sampled run links, attempts, cohorts and incomplete reads. A missing/expired/unreadable page or log is unknown, never a successful zero. The report reader refuses malformed, duplicate or over-capacity facts instead of silently truncating.

- 9700x.yml/pull\_request/before: Sample: latest 40 of 2500 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- 9700x.yml/pull\_request/after: Sample: latest 40 of 136 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/before: Sample: latest 40 of 2279 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- 9700x.yml/merge\_group/after: Sample: latest 29 of 29 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/before: Sample: latest 40 of 2193 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- 9700x.yml/workflow\_dispatch/after: Sample: latest 2 of 2 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/before: Sample: latest 11 of 11 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- 9700x.yml/schedule/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- 9700x.yml/push/before: Sample: latest 40 of 1628 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- 9700x.yml/push/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- build.yml/all/before: Sample: latest 40 of 438 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- build.yml/all/after: Sample: latest 5 of 5 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- build-pgo.yml/all/before: Sample: latest 40 of 237 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- build-pgo.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- selfhost.yml/all/before: Sample: latest 40 of 984 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- selfhost.yml/all/after: Sample: latest 10 of 10 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- publish-hosted-inputs.yml/all/before: Sample: latest 4 of 4 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- publish-hosted-inputs.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/before: Sample: latest 0 of 0 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- prepare-hosted-tools.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- nightly-backfill.yml/all/before: Sample: latest 40 of 450 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- nightly-backfill.yml/all/after: Sample: latest 1 of 1 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- ci-timings.yml/all/before: Sample: latest 40 of 97 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- ci-timings.yml/all/after: Sample: latest 2 of 2 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- vector-claim-race.yml/all/before: Sample: latest 40 of 111 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- vector-claim-race.yml/all/after: Sample: latest 2 of 2 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- hosted-inputs-drill.yml/all/before: Sample: latest 40 of 52 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- hosted-inputs-drill.yml/all/after: Sample: latest 1 of 1 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- hotfix.yml/all/before: Sample: latest 2 of 2 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- hotfix.yml/all/after: Sample: latest 0 of 0 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
- rerun.yml/all/before: Sample: latest 40 of 2500 runs returned, limit 40, created filter - to 2026-12-14T20:22:35Z; jobs and attempts have their own completeness flags.
- rerun.yml/all/after: Sample: latest 40 of 171 runs returned, limit 40, created filter 2026-12-14T20:22:36Z to -; jobs and attempts have their own completeness flags.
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
- branch-49281131835: API response unavailable after bounded collection; observation is incomplete.
- branch-49287121893: API response unavailable after bounded collection; observation is incomplete.
- branch-49288942123: API response unavailable after bounded collection; observation is incomplete.
- branch-49289841955: API response unavailable after bounded collection; observation is incomplete.
- branch-49290086111: API response unavailable after bounded collection; observation is incomplete.
- branch-49292309654: API response unavailable after bounded collection; observation is incomplete.
- branch-49318345414: API response unavailable after bounded collection; observation is incomplete.
- branch-49318413595: API response unavailable after bounded collection; observation is incomplete.
- branch-49340286175: API response unavailable after bounded collection; observation is incomplete.
- branch-49340775490: API response unavailable after bounded collection; observation is incomplete.
- branch-49344331320: API response unavailable after bounded collection; observation is incomplete.
- branch-49345898459: API response unavailable after bounded collection; observation is incomplete.
- branch-49345903500: API response unavailable after bounded collection; observation is incomplete.
- branch-49345908157: API response unavailable after bounded collection; observation is incomplete.
- jobs-49346780948-1-2: Collection request/time budget exhausted; observation is incomplete.
- 49346780948/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49346784661: Collection request/time budget exhausted; observation is incomplete.
- jobs-49346784661-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49346784661/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49346793105: Collection request/time budget exhausted; observation is incomplete.
- jobs-49346793105-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49346793105/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49348922946: Collection request/time budget exhausted; observation is incomplete.
- jobs-49348922946-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49348922946/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49353559451: Collection request/time budget exhausted; observation is incomplete.
- jobs-49353559451-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49353559451/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49357355413: Collection request/time budget exhausted; observation is incomplete.
- jobs-49357355413-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49357355413/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49357789042: Collection request/time budget exhausted; observation is incomplete.
- jobs-49357789042-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49357789042/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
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
- jobs-49370005953-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49370005953/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49370307927: Collection request/time budget exhausted; observation is incomplete.
- jobs-49370307927-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49370307927/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49370544590-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49370544590/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49370753895-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49370753895/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49371174652-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49371174652/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49371448771-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49371448771/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49372072017-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49372072017/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49372429654-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49372429654/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49372592958-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49372592958/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49372882182-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49372882182/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49373499609-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49373499609/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49373533021: Collection request/time budget exhausted; observation is incomplete.
- jobs-49373533021-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49373533021/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49373854916-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49373854916/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49373856868: Collection request/time budget exhausted; observation is incomplete.
- jobs-49373856868-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49373856868/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49374118887-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49374118887/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49374592104-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49374592104/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49375016710-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49375016710/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49375093556: Collection request/time budget exhausted; observation is incomplete.
- jobs-49375093556-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49375093556/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49375330719-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49375330719/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49375546673-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49375546673/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49375842824-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49375842824/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49376173637-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49376173637/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49376434601-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49376434601/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49376854192-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49376854192/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49377292937-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49377292937/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49377730382-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49377730382/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49378168985-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49378168985/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49378674100-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49378674100/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49379003124-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49379003124/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49379084038-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49379084038/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49379534560: Collection request/time budget exhausted; observation is incomplete.
- jobs-49379534560-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49379534560/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49379736034-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49379736034/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49380149298-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49380149298/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49380559328-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49380559328/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49380768143-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49380768143/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49380899131-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49380899131/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49381105968-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49381105968/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49381523901-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49381523901/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49381981957-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49381981957/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49382447967-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49382447967/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49382773051-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49382773051/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49382981624-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49382981624/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49383171893-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49383171893/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- compare-49383514762: Collection request/time budget exhausted; observation is incomplete.
- jobs-49383514762-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49383514762/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49383694199-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49383694199/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49383941502-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49383941502/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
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
- jobs-48284576619-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48284576619/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48284854445-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48284854445/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48288451792-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48288451792/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48288889395-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48288889395/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290104649-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290104649/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290138591-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290138591/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290322459-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290322459/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290860144-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290860144/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48291276578-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48291276578/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48291348966-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48291348966/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48295273779-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48295273779/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48301701117-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48301701117/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48302112039-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48302112039/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48313194819-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48313194819/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48370426434-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48370426434/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48569653690-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48569653690/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48576131136-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48576131136/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48581005331-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48581005331/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48584326469-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48584326469/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48591171750-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48591171750/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48592645018-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48592645018/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48592965592-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48592965592/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48594213208-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48594213208/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48595453787-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48595453787/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48595787174-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48595787174/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48659102221-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48659102221/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49108386164-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49108386164/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49112769914-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49112769914/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49114377723-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49114377723/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49117614480-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49117614480/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49153131470-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49153131470/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49241806319-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49241806319/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49290622094-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49290622094/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49315829945-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49315829945/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49321507468-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49321507468/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49323179370-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49323179370/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49324386487-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49324386487/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49327922012-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49327922012/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49342206773-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49342206773/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49344308005-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49344308005/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290138666-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290138666/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290322061-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290322061/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48290859807-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48290859807/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48291276751-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48291276751/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48291348923-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48291348923/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48295273947-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48295273947/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48301701102-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48301701102/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48302111850-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48302111850/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48313194824-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48313194824/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48347396868-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48347396868/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48370426898-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48370426898/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48569654422-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48569654422/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48576131235-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48576131235/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48581005216-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48581005216/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48584327128-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48584327128/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48591172097-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48591172097/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48592645012-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48592645012/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48592965638-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48592965638/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48594213362-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48594213362/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48595454022-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48595454022/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48595787185-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48595787185/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-48659102255-1-1: Collection request/time budget exhausted; observation is incomplete.
- 48659102255/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- jobs-49108386218-1-1: Collection request/time budget exhausted; observation is incomplete.
- 49108386218/1: Attempt metadata or jobs pagination incomplete; available jobs retained once.
- collection: 651 additional collection notes omitted from the summary; all remain in notes.tsv.
- collection: At most 40 runs per workflow/event/time window; all reported conclusions retained. API attempts 281/600, unavailable responses 601; log reads 24/24. Unread CPU/lock values remain unknown.

Main backlog age and coverage remain owned by [#1439](https://github.com/buster14a/buster/issues/1439) and the [existing nightly ledger reports](https://github.com/buster14a/buster-performance/tree/nightly-ledger/nightly/reports). This is not another nightly ledger. Main pushes currently run no checks; historical main-push observations remain a separate cohort.

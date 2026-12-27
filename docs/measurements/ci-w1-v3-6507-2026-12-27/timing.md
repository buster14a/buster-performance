# Does v3-2 finish in time?

A trusted result has to be available when w1 makes its choice. In the later window, **12 of 62 PRs and 6 of 25 candidates** already miss that cutoff on job completion alone. Two ties count as late. A 15-second delivery margin increases those counts to 18 and 9. On that assumption the handoff's central scenario misses the 30-second target in both groups. The hosted comparison would have to establish how long the remaining work, proof generation, delivery and verification actually take.

## Observations

The windows reproduce the [December 27 handoff](https://github.com/buster14a/buster/issues/6269#issuecomment-8116738331). Use UTC creation times on 26 December 2026 from midnight to 15:20, then from 15:20 to 08:55 on 27 December. Both intervals exclude their upper endpoint. Of 143 successful workflows, seven PR workflows had no w1 comparison. They remain in [the export](history.tsv) with dashes. Each run had one attempt. Among the 136 with a comparison, all 4,240 allocated jobs succeeded. The sample selection precludes measuring failure rates or the effect of changes on qualification. Runs may be related, or from the same PR.

In the [joined observations](observed.tsv), each pair below is p50 / p95, sorted ranks `ceil(n × p)`. Check latency is in seconds to the later required check. Runner minutes cover the whole workflow. CPU seconds cover w1's second build only. The last column takes just the 12 names that overlap at the pinned checkout.

| Time and event | Runs | Allocated jobs | Check latency | Runner minutes | Second build CPU | CPU for 12 names |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Initial PR | 35 | 830 | 574 / 642 | 33.42 / 36.32 | 438.55 / 504.13 | 276.62 / 316.71 |
| Initial candidate | 14 | 686 | 541 / 689 | 58.70 / 63.00 | 411.39 / 543.94 | 258.23 / 343.39 |
| Later PR | 62 | 1,461 | 580 / 682 | 33.15 / 37.35 | 439.57 / 531.69 | 282.95 / 343.48 |
| Later candidate | 25 | 1,263 | 567 / 599 | 67.07 / 72.50 | 426.95 / 477.81 | 271.78 / 306.06 |
| Of those, five AVX2 jobs | 12 | 624 | 573 / 638 | 70.68 / 75.37 | 436.42 / 529.56 | 280.00 / 341.20 |

[The issue's example](https://github.com/buster14a/buster/actions/runs/51965368532/job/160668183851) is run `51965368532` in both exports. At `8671b803c` the 24 compiles took 466.15 CPU seconds and the build took 129.05 wall seconds. The 12 overlapping names account for 296.12 CPU seconds. [v3-2](https://github.com/buster14a/buster/actions/runs/51965368532/job/160668183769) finished 50 seconds before the comparison step, which lasted 131 seconds. This is a timing observation on a third revision.

The initial comparison step medians were 122 and 116 seconds. Its 12 matching names totaled 9,568.95 + 3,787.09 = **13,356.04 CPU seconds**. Across the two initial groups, 43 of 49 comparisons had positive slack over both peers. Later the counts were 61/62 and 22/25. All initial runs with a comparison had two AVX2 jobs. Of the later candidates, 12 had two, one had four and 12 had five. The five-job subset overlaps the later group. These are historical observations from evolving workflows. They give no evidence of equal inputs across hosts or policy compliance on those runs.

## Which host can supply an answer?

For each [pair of job finishes](owner-leads.tsv), subtract the end of the host job from the start of w1's comparison. A positive lead means the job finished in time for a hypothetical instant delivery. Zero or negative requires the full build. There is no assumption of input equality in this count.

| Window | Runs | v3-1 early | v3-2 early | Both early | Median lead v3-1 / v3-2 (s) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Initial PR | 35 | 5 | 32 | 5 | −82 / 55 |
| Initial candidate | 14 | 2 | 10 | 2 | −45 / 35 |
| Later PR | 62 | 17 | 50 | 15 | −36 / 52 |
| Later candidate | 25 | 3 | 19 | 1 | −93 / 46 |
| Of those, five AVX2 jobs | 12 | 3 | 8 | 1 | −73 / 26 |

The [Mod 2 observation](post/README.md) gives v3-1 a lead of −60 seconds versus +120 for v3-2. On [#6552](changed/README.md) the leads were −13 and +129 seconds. Across all six detailed observations at the end of the export, v3-1 finished late every time. Asking both owners to finish before w1 could omit anything would remove most of the opportunities. For just four additional outputs outside the three comparison drivers and the shared corpus test, a second independent decision would need its own evidence, cases and overhead.

To reproduce the last two columns, join the same checked job pages to [history.tsv](history.tsv) by run, w1 job ID and v3-2 job ID. Also require exactly one allocated, successful `Other hosts / Linux x86-64 AVX2 (v3-1)` with a successful `Run the AVX2 wavefront gates` step. Read the three UTC timestamps and take differences in seconds. For the last six rows use the corresponding `jobs.tsv` and `steps.tsv`. In each historical group sort the leads numerically and use rank `ceil(n/2)` for each median. Count early results with the following command.

```sh
awk -F '\t' 'BEGIN {OFS="\t"}
    NR==1 {next}
    $1=="initial" || $1=="later" {
        group=$1 OFS $2
        n[group]++
        one[group]+=($9>0)
        two[group]+=($12>0)
        both[group]+=($9>0 && $12>0)
    }
    END {for (g in n) print g,n[g],one[g],two[g],both[g]}
' owner-leads.tsv | LC_ALL=C sort
```

## Timing sensitivity

For each run, take the smaller of two differences in seconds. Use w1's finish minus the last other allocated Wavefront draw candidate's finish, then the Wavefront verdict's finish minus the last independent competing row's finish. Clip below zero. This is the **cap** on a hypothetical reduction. With step duration `D` and assumed residual `R`, use `min(cap, max(0, D − R))`. The mean reductions in the initial groups with `R = 65` and no availability requirement are 43.43 and 50.64 seconds, matching the handoff.

Now require the v3-2 job to have finished **strictly before** the comparison step starts by more than the given margin. Otherwise use zero. Recompute the distribution after subtracting those reductions from each observed latency. A shift in the median differs from the mean reduction or the median of the individual reductions. See [all scenarios](sensitivity.tsv) including 40 and 85 seconds remaining.

| Later window | Margin (s) | Finished in time | Model p50 / p95 (s) at R = 65 | Model p50 reduction (s) |
| --- | ---: | ---: | ---: | ---: |
| PR | 0 | 50/62 | 542 / 597 | 38 |
| PR | 15 | 44/62 | 554 / 602 | 26 |
| Candidate | 0 | 19/25 | 536 / 577 | 31 |
| Candidate | 9 | 18/25 | 536 / 577 | 31 |
| Candidate | 10 | 17/25 | 539 / 579 | 28 |
| Candidate | 15 | 16/25 | 541 / 579 | 26 |
| Five AVX2 jobs | 0 | 8/12 | 539 / 579 | 34 |
| Five AVX2 jobs | 15 | 7/12 | 548 / 588 | 25 |

The earlier window has a different result. At zero margin and `R = 65`, ten of the first 14 candidate owners were early. Their group median moves from 541 to 533 seconds, only **eight seconds**, even though the mean reduction with this rule is 40 seconds. Initial PRs move from 574 to 536. The first and later windows differ in both membership and job selection.

**One run moves the candidate median across the target.** [Candidate 52027311740](https://github.com/buster14a/buster/actions/runs/52027311740) finished v3-2 at second 397 and started the comparison at 407. The step took 130 seconds with a 137-second cap. At `R = 65` and a nine-second margin this run contributes 65 seconds. At ten seconds it contributes zero. The later candidate median moves from 536 to 539 seconds. Even setting `R = 0` as an upper bound on the possible reduction leaves only 28 seconds off the median at a ten-second margin and 26 seconds at 15. With no delivery delay the central 31-second gain leaves just one second for a uniform additive increase in qualification latency. The discontinuity is sample-specific. Measure delivery, local verification and other overhead separately.

The model holds everything else fixed and charges no overhead. By construction it cannot predict a regression. The margin only reduces eligibility. A job that finishes early may still lack valid evidence at the decision point. No proof was delivered, no production job changed and no trial ran. Do not apply these estimates to landings per day.

### How short must the remaining step be?

[The bounds](bounds.tsv) answer that question for a common residual and the same two slacks. Let `T` be the observed median time to both checks minus 30 seconds. At least `ceil(n/2)` runs must finish within `T`. Count the runs already there. For each slower run the reduction needed is `d = observed − T`. It can count only if the owner was early enough and both the cap and step duration are at least `d`. It then allows at most `step − d` seconds to remain. If `k` more runs are needed, take the `k`th largest such allowance. A dash means even removing the whole step would not suffice. I also enumerated every whole-second residual from zero through the longest step to check the 25 bounds.

| Group | Required lead (s) | Already within target | Further runs needed / possible | Largest common residual (s) |
| --- | ---: | ---: | ---: | ---: |
| Initial PR | >0 | 7 | 11 / 19 | 74 |
| Initial candidate | >0 | 1 | 6 / 7 | 24 |
| Later PR | >0 | 13 | 18 / 37 | 79 |
| Later candidate | >0 | 1 | 12 / 12 | 67 |
| Later candidate | >10 | 1 | 12 / 11 | — |
| Five AVX2 jobs | >0 | 1 | 5 / 5 | 73 |
| Five AVX2 jobs | >10 | 1 | 5 / 4 | — |

The first candidate window turns on the [issue's example](https://github.com/buster14a/buster/actions/runs/51965368532). Reaching 511 seconds from 618 requires 107 seconds off its 131-second step. The [later limiting candidate](https://github.com/buster14a/buster/actions/runs/52079899524) had 596 seconds to qualification. It needs to save 59 seconds to reach 537, leaving 67 of 126 seconds. These are sample-specific limits with no new overhead.

The `ready_overlap_cpu_s` column sums w1 CPU seconds for the 12 names **only** on runs with the required lead. In the later candidate group the zero-margin sum is 5,248.63 of 6,816.81 CPU seconds. At ten seconds it is 4,708.35. Neither sum implies equivalent inputs, reduced runner demand or a qualifying median.

### Does the remaining CPU work fit?

For three runs I checked [the four-CPU runner and second build in the logs](budget.tsv). Sum the 12 retained [slot CPU times](w1-cpu.tsv) in columns `slot_0`, `slot_1`, `slot_6`, `slot_17` through `slot_21` and `slot_23` through `slot_26`. If these costs stay the same, four CPUs working continuously need at least that sum divided by four. The last column also retains `slot_2` and `slot_22`, the two sanitized drivers. The allowed step length is `step − (observed − T)`. Figures use the rounded rows.

| Candidate | Allowed step (s) | CPU retained (s) | Ideal compile time (s) | Ideal time with both extra drivers (s) |
| --- | ---: | ---: | ---: | ---: |
| [51965368532](https://github.com/buster14a/buster/actions/runs/51965368532/job/160668183851) | 24 | 170.05 | 42.51 | 59.45 |
| [52044835959](https://github.com/buster14a/buster/actions/runs/52044835959/job/160922296854) | 69 | 163.81 | 40.95 | 57.19 |
| [52079899524](https://github.com/buster14a/buster/actions/runs/52079899524/job/161034313041) | 67 | 156.45 | 39.11 | 54.54 |

The first run sets the common residual limit for the initial candidates. Even this idealized compile time exceeds it. Both later runs are among the 12 needed to hit the later median. On `52044835959`, omitting only the ten test compiles leaves about 12 seconds for everything else. Including both matching sanitizer drivers in v3-2's responsibility leaves about 28 seconds. No test or sanitizer run moves. These are conditional budgets. Real CPU costs can change with concurrency, and the step still pays for uneven work, links, audits, QEMU, comparison and verification.

## What to collect in a future trial

The following is a proposal. None of the observations above were assigned to trial arms. Start only after isolated full-vs-full and full-vs-subset runs on the moved build establish identical coverage, measured savings and the expected failures on planted faults. Obtain the module owner's agreement for a separate experiment and any authorization needed for live work. Freeze the build contract and stop the trial at a module transition. The queue, its order, scheduler, hosts and required checks stay in place.

1. Pre-register enrollment, the sample size, the common follow-up horizon, matching rules and the decision before observing outcomes. Use the existing stream of code PRs and full candidates. Enroll at creation, without waiting to see if the run succeeds or the owner will finish in time. Keep PRs and candidates in separate cohorts. Use at least **20 pairs in each cohort**. Each pair has different changes, one assigned A (current full build), one B (the w1 experiment). This gives at least 20 PRs and 20 candidates per arm. Do not retry or delay a change to obtain a match.
2. A concrete pilot would use 12-hour UTC blocks. Match on the frozen workflow, toolchain and runner image specification, expected rows, corpus and ordered seed hashes, auxiliary and reader selection, change area and tracked file count (one, two to ten, over ten). Use the same change classifier on both arms. Record recent pickup delays before enrollment. In each stratum randomly assign the first entry and give the next match the other arm. Save the draw before either outcome can affect it. Record actual image, CPU, load, pickup latency and contention separately. No pairing by realized timing, success or owner readiness. Repeated PR revisions or replacements of a candidate do not create new independent pairs. Keep retries in the original arm and cluster related changes.
3. Stop enrolling each cohort at the first block boundary with at least 20 pairs, including the whole last block. Limit enrollment to 14 days. If a cohort falls short or the contract changes, report it as incomplete. Record the assigned arm of each leftover entry and report all assignments as well as complete pairs. Follow each enrollment for 24 hours for the main endpoint. Report coverage states at 24 hours, 48 hours and seven days. The windows are proposed design choices. They confer no authority to alter CI.
4. For each enrolled key record all run IDs, checked-out commits and trees, attempts, item and job IDs, allocation, start, end, terminal states and the two check completions on the correct revision. Record the owner finish time, when its authenticated result became readable, when w1 decided, the chosen inventory and any fallback reason. Account for publishing, reading, hashing and validation, even when the owner is late. Measure observer cost on both arms before the comparison. Never give B the cost of a reduced run when it actually fell back.
5. Per entry compute elapsed time from original workflow creation to the later required success. If it never qualifies within the common horizon, retain the failure or censoring reason. Use the full assigned denominator for each arm. Place entries still unqualified at the horizon beyond every observed success. Report a percentile only if that rank has qualified by the horizon. A failed or superseded SHA cannot borrow a later SHA's success. Also give successful-only percentiles, time to failure, unqualified fraction and maximum. Sum actual allocated seconds once per job ID across all attempts, including unproductive draws, failures and cancellations. Divide by 60 for runner minutes. Sum user plus system compile CPU seconds across both tiers. Itemize separate links, proof generation, other CPU and unavailable counters. Report per-entry p50 and p95 demand, the total, and the total divided by all enrolled and by successful changes. A zero denominator is undefined.
6. Tabulate assigned, attempted, allocated, passed, failed, cancelled and retried counts by row. Compare expected and actual inventories, unique tests, every case and every decision before interpreting timing. Report the marginal arm medians and p95s and the distribution of within-pair differences. Give 95% intervals by resampling whole matched blocks, keeping related changes together. Report the number of independent blocks. Where too few remain for inference, keep the full build. At 20 entries the nearest-rank p95 is observation 19. Even for independent samples from a continuous distribution, `0.95^20 ≈ 36%` of such samples miss the entire top 5%. An inconclusive tail cannot support expansion.
7. In **each** cohort require at least 30 seconds off the median time to both checks and no increase in p95, failure rate, CPU or runner minutes. Stop on coverage drift, a changed verdict, absent or stale proof, an unauthorized queue action or starvation. Fall back to the full build and obtain fresh evidence. Do not switch on an inconclusive interval, a missing cost or a favorable result only among successful or reduced runs. Keep review, provenance and eligible native coverage separate from the check-latency result.

## Reproduction

Use the GitHub Actions API for `buster14a/buster`, repository 1421805693. Page `actions/workflows/9700x.yml/runs` separately for `event=pull_request` and `event=merge_group`, with `status=success` and `created` bounded by each UTC day and the cutoffs above. For each run, fetch all pages of `actions/runs/RUN/jobs?filter=all`. Verify the total and unique job IDs, run, attempt 1, completed status and API head SHA on each job. The PR API head can identify a branch tip. A real parity check also needs the tested merge SHA and tree. The [run columns](history.tsv) give the event, head, creation time, attempt, total and allocated job counts, allocated job seconds and seconds from creation for each required check. Use the exact names `Measurement storage policy` and `Integration qualification`. Count each allocated job once, including losing draws and any work after the checks. Exclude skipped jobs and jobs with no runner ID. Sum `completed_at − started_at`, divide by 60 for minutes. UTC timestamps have one-second resolution here.

Count completed, successful `Other hosts / Linux x86-64 AVX2 (v3-*)` jobs. Find the Wavefront draw candidate with the successful `Compare Zen 5 and AVX2 objects, messages and C++ output` step and the v3-2 job with a successful `Run the AVX2 wavefront gates` step. Store both IDs. Remaining columns are offsets in seconds from creation for that step's start and end on w1, both job ends, the last other Wavefront draw candidate, the Wavefront verdict, and the last competing job. Competitors include the other row verdicts, AVX2 jobs, auxiliary jobs, analyzer, glue, performance readers and storage policy. Do not use the dependent coverage record or qualification as an independent competing job.

For [the CPU export](w1-cpu.tsv), read `actions/jobs/W1_JOB/logs`. Require the v3 target and successful comparison. Extract the single `GATE [build]: PASS` duration after `host version: v3`, the total `CPU seconds in 24 compiles` and the 24 ordered `[build]` rows whose waiting gate is `build`. Check the names against [the pinned table](pre/targets.tsv) with slots 3, 4 and 5 absent. Require the printed sum to agree within accumulated two-decimal rounding. The last column marks three later PR jobs with the moved labels for the C, optimizer and C++ programs, including their sanitizer and alternate-ABI variants where present. Slots 2, 7 through 16 and 22 give `overlap_cpu_s`. Join by run **and** w1 job ID. A name match alone earns no coverage credit.

From this directory, compile the sensitivity calculation and check the result.

```sh
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/windows.c -o /tmp/windows-6507
/tmp/windows-6507 < history.tsv | cmp - sensitivity.tsv
/tmp/windows-6507 w1-cpu.tsv < history.tsv | cmp - observed.tsv
/tmp/windows-6507 --bounds w1-cpu.tsv < history.tsv | cmp - bounds.tsv
```

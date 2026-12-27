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

The initial comparison step medians were 122 and 116 seconds. Its 12 matching names totaled 9,568.95 + 3,787.09 = **13,356.04 CPU seconds**. Across the two initial groups, 43 of 49 comparisons had positive slack over both peers. Later the counts were 61/62 and 22/25. All initial runs with a comparison had two AVX2 jobs. Of the later candidates, 12 had two, one had four and 12 had five. The five-job subset overlaps the later group. These are historical observations from evolving workflows. They give no evidence of equal inputs across hosts or policy compliance on those runs.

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

**One run moves the candidate median across the target.** [Candidate 52027311740](https://github.com/buster14a/buster/actions/runs/52027311740) finished v3-2 at second 397 and started the comparison at 407. The step took 130 seconds with a 137-second cap. At `R = 65` and a nine-second margin this run contributes 65 seconds. At ten seconds it contributes zero. The later candidate median moves from 536 to 539 seconds. Even setting `R = 0` as an upper bound on the possible reduction leaves only 28 seconds off the median at a ten-second margin and 26 seconds at 15. With no delivery delay the central 31-second gain leaves just one second for a uniform additive increase in qualification latency. The discontinuity is sample-specific. Measure delivery, local verification and other overhead separately.

The model holds everything else fixed and charges no overhead. By construction it cannot predict a regression. The margin only reduces eligibility. A job that finishes early may still lack valid evidence at the decision point. No proof was delivered, no production job changed and no trial ran. Do not apply these estimates to landings per day.

## Reproduction

Use the GitHub Actions API for `buster14a/buster`, repository 1421805693. Page `actions/workflows/9700x.yml/runs` separately for `event=pull_request` and `event=merge_group`, with `status=success` and `created` bounded by each UTC day and the cutoffs above. For each run, fetch all pages of `actions/runs/RUN/jobs?filter=all`. Verify the total and unique job IDs, run, attempt 1, completed status and API head SHA on each job. The PR API head can identify a branch tip. A real parity check also needs the tested merge SHA and tree. The [run columns](history.tsv) give the event, head, creation time, attempt, total and allocated job counts, allocated job seconds and seconds from creation for each required check. Use the exact names `Measurement storage policy` and `Integration qualification`. Count each allocated job once, including losing draws and any work after the checks. Exclude skipped jobs and jobs with no runner ID. Sum `completed_at − started_at`, divide by 60 for minutes. UTC timestamps have one-second resolution here.

Count completed, successful `Other hosts / Linux x86-64 AVX2 (v3-*)` jobs. Find the Wavefront draw candidate with the successful `Compare Zen 5 and AVX2 objects, messages and C++ output` step and the v3-2 job with a successful `Run the AVX2 wavefront gates` step. Store both IDs. Remaining columns are offsets in seconds from creation for that step's start and end on w1, both job ends, the last other Wavefront draw candidate, the Wavefront verdict, and the last competing job. Competitors include the other row verdicts, AVX2 jobs, auxiliary jobs, analyzer, glue, performance readers and storage policy. Do not use the dependent coverage record or qualification as an independent competing job.

For [the CPU export](w1-cpu.tsv), read `actions/jobs/W1_JOB/logs`. Require the v3 target and successful comparison. Extract the single `GATE [build]: PASS` duration after `host version: v3`, the total `CPU seconds in 24 compiles` and the 24 ordered `[build]` rows whose waiting gate is `build`. Check the names against [the pinned table](pre/targets.tsv) with slots 3, 4 and 5 absent. Require the printed sum to agree within accumulated two-decimal rounding. The last column marks three later PR jobs with the moved labels for the C, optimizer and C++ programs, including their sanitizer and alternate-ABI variants where present. Slots 2, 7 through 16 and 22 give `overlap_cpu_s`. Join by run **and** w1 job ID. A name match alone earns no coverage credit.

From this directory, compile the sensitivity calculation and check the result.

```sh
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/windows.c -o /tmp/windows-6507
/tmp/windows-6507 < history.tsv | cmp - sensitivity.tsv
/tmp/windows-6507 w1-cpu.tsv < history.tsv | cmp - observed.tsv
```

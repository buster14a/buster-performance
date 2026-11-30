# Hosted Actions capacity and admission, 30 November 2026

The maintainer supplied a GitHub **Settings → Actions → Runners → GitHub-hosted runners** reading for Buster on 30 November 2026. **All jobs usage** showed **16/360**, with 16 active Linux jobs, zero Windows jobs, and zero macOS jobs. The denominator is the shared limit displayed for those hosted classes. The merge-queue job sample below used Linux `ubuntu-26.04`. Separate class limits, custom larger-runner limits and sustained account-wide utilization are unknown. [GitHub's usage view](https://docs.github.com/en/actions/how-tos/manage-runners/github-hosted-runners/view-current-jobs) · [Issue #2034](https://github.com/buster14a/buster/issues/2034)

The [CI latency report](https://github.com/buster14a/buster/actions/runs/46408878093) passed with `hosted_capacity=360`, the dated `capacity_source` and up to ten runs per workflow and event. Its phase table reconciles **557,014 observed runner-seconds** with a zero residual in every row. This includes 9,258 seconds from partial observations and 18,078 unclassified seconds. The [17 November capture](README.md#before-and-after-with-denominators) preserves the before/after feedback and resource totals from the original accounting work.

## Queue demand

The REST API returned 452 unique `9700x.yml` runs created on `gh-readonly-queue/main/` from 23 through 29 November in Europe/Madrid. Of those, 360 succeeded and 92 were cancelled. Every run showed one attempt. Counts include rebuilt candidates and other cancellations visible in Actions. Time waiting to enter a queue build is outside this workload measure.

| November date | 23 | 24 | 25 | 26 | 27 | 28 | 29 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Candidate runs created | 151 | 132 | 15 | 45 | 9 | 27 | 73 |

The busiest rolling 60-minute window began at **09:43:37 CET on 24 November**. All 24 candidates created in that window had complete job listings and usable intervals for their 2,011 allocated jobs. The calculation includes the full lifetime of those candidates, including work after the arrival window.

| Observation | Result |
| --- | ---: |
| Outcomes | 15 successful, 9 cancelled |
| Hosted runner-minutes, all 24 candidates | 7,516.3 |
| Hosted runner-minutes on cancelled candidates | 1,628.2 |
| Hosted runner-minutes per successful candidate, including cancelled work | 501.1 |
| Completion proxy p50 / p95, all 24 candidates | 25m 18s / 30m 31s |
| Longest job queue wait per candidate, p50 / p95 | 3s / 8s |
| Observed peak simultaneous hosted jobs from these candidates | 330 at 10:16:36 CET |

At the observed peak, at most **30 of the 360 slots** were available for PRs, other queue candidates, nightly work, preparation, reporting and other repositories. The nine cancelled candidates account for 21.7% of the cohort's runner-minutes. Actions metadata alone leaves the reasons for those cancellations and the failure-attributed rebuild cost unknown.

## Admission

- Keep the [main merge queue](https://github.com/buster14a/buster/rules/25225502) at **eight builds in flight**. Successful candidates in the burst averaged **392.5 runner-minutes** and **27.3 minutes** to the last allocated job endpoint. At those averages, eight builds give a planning ceiling of about **17.6 full candidates per hour**, or less if the available runner slots divided by the observed cost gives a lower ceiling. The 24-arrival hour included nine cancellations. A sustained arrival stream of 24 full candidates per hour would create backlog at the current build limit.
- Keep the measured shard and vector draw fan-out. The [full vector row](https://github.com/buster14a/buster/blob/eaa582836e416131a497c6e52f9a14d1ff5a9713/.github/workflows/hosted-correctness.yml#L100-L113) starts up to 48 jobs in its first draw per candidate. Eight simultaneous draws could request 384 jobs before other CI. A per-workflow `max-parallel` caps that workflow's fan-out and confers zero reserved account slots. Compare full-candidate p95 completion, total runner-minutes and overlaps across jobs before adjusting fan-out.
- Schedule optional manual preparations outside observed queue bursts. Use the existing [serialized hosted-input publication](https://github.com/buster14a/buster/blob/eaa582836e416131a497c6e52f9a14d1ff5a9713/.github/workflows/publish-hosted-inputs.yml#L12-L15) and admit discretionary work only within measured residual capacity after concurrent PR, queue, nightly, reporting and other repository demand. Track main backlog age through [the existing #1439 nightly ledger](https://github.com/buster14a/buster/issues/1439).

## Evidence and replay

[Compressed evidence](hosted-capacity-evidence-2026-11-30.json.gz) contains projected fields from the paginated Actions responses. It carries 452 run IDs and creation timestamps, plus all 2,700 job records for attempt 1 of the 24 busiest-window candidates. Its SHA-256 is `71bde795b021cd6e261711acbe48b960819c8d45a1dd69bca07b6cb8b03de67b`. The API reported the same total counts as the retained pages. Query the source responses with:

```sh
gh api --paginate '/repos/buster14a/buster/actions/workflows/9700x.yml/runs?created=2026-11-22T23%3A00%3A00Z..2026-11-29T22%3A59%3A59Z&event=merge_group&per_page=100'
gh api --paginate "/repos/buster14a/buster/actions/runs/${run_id}/attempts/1/jobs?per_page=100"
```

Sum `completed_at - started_at` for allocated Linux jobs. Ignore the 689 unallocated jobs for resource use. Use the latest allocated completion minus run creation as the completion proxy and the maximum of `started_at - created_at` across a candidate's allocated jobs as its longest job queue wait. Sweep job start and end times in chronological order, processing ends before starts at equal timestamps, for the peak concurrency. The cohorts use the median for p50 and nearest rank for p95.

# Merge-queue latency and runner time, December 5, 2026

The original passing candidate took 32.8 minutes wall and 962 rounded runner-minutes. Half is 984 seconds and 481 rounded runner-minutes. Four of the five successive baseline candidates below took 1,401–1,467 seconds and 430–440 rounded job-minutes. The candidate that also checked fresh, incremental, failed and switched builds took 2,026 seconds and 508 rounded job-minutes. [Issue #2658](https://github.com/buster14a/buster/issues/2658) · [Original run](https://github.com/buster14a/buster/actions/runs/43481767714)

| Passing queue run | Wall | Sum of rounded job minutes | Potential preparation overlap |
| --- | ---: | ---: | ---: |
| [47512925047](https://github.com/buster14a/buster/actions/runs/47512925047) | 24m 27s | 439 | 11 s |
| [47512966769](https://github.com/buster14a/buster/actions/runs/47512966769) | 23m 45s | 430 | 17 s |
| [47512968475](https://github.com/buster14a/buster/actions/runs/47512968475) | 33m 46s | 508 | 19 s |
| [47513710657](https://github.com/buster14a/buster/actions/runs/47513710657) | 23m 21s | 433 | 19 s |
| [47514021872](https://github.com/buster14a/buster/actions/runs/47514021872) | 23m 43s | 440 | 33 s |

## Test work by sanitizer

Average CPU seconds per candidate, summing every part of each command family. The runner reports child CPU for commands run in parallel. Each command record includes its actual CPU model. Each candidate uses a mixture of runner models. [Per-command data](commands.tsv) · [Per-step data](vector-steps.tsv)

| Family | Address | Memory | Thread |
| --- | ---: | ---: | ---: |
| Semantic driver diagnostics and emission against Clang | 1,729 | 2,140 | 2,741 |
| Typed postorder checking and source fixtures | 654 | 768 | 1,129 |

## Verified first-parent build reuse

Of 240 passing merge-group workflows returned from December 1 through collection on December 5, local Git could resolve 234 first parents. For 233, the parent had a passing workflow in the same window. Only 44 of those parents had finished when the child started. At 150 seconds after each child's creation, 52 parents had finished. In the five baselines, all 15 address, thread and memory sanitizer build steps started 1,013–1,368 seconds before their first parent finished. [Queue parents](candidate-parents.tsv) · [Sanitizer builders](builder-parents.tsv)

As a sensitivity check, subtract the complete thread-sanitizer build step's duration from the last thread shard's completion time, relative to workflow creation. The resulting 988–1,200 seconds already exceed 984 seconds in all five candidates, even granting an instantaneous build and omitting final qualification. This replay holds other scheduling constant. [Per-run calculation](thread-lower-bound.tsv)

## Measurement method

The Actions workflow-runs endpoint for `9700x.yml` supplies the merge-group SHA, creation, and update times. Use the job timestamps from the matching attempt and the logged times from the step files in the Actions log archive. The five baselines above are attempt 1. Compute wall as workflow update minus creation. Sum elapsed seconds over all non-skipped jobs for the unrounded measure. Round each job up independently to minutes before summing for the historical runner-minute comparison. These elapsed-time estimates include self-hosted jobs. [Workflow totals](baseline.tsv) · [All job timestamps](jobs.tsv)

For the overlap replay, take the smaller of the preparation job duration and the time from the later of selector and evidence completion to measurement-policy completion. Actual scheduling and runner dispatch can alter the result. PR #4142 makes this overlap possible. [Workflow change](https://github.com/buster14a/buster/pull/4142)

To reproduce the first-parent calculation, request all pages of `actions/workflows/9700x.yml/runs` with `event=merge_group`, `status=success` and `created=2026-12-01..2026-12-05`. Resolve each candidate's first parent with `git rev-parse <head-sha>^1` and join to the passing workflow by exact SHA. A positive parent lead means the parent finished before the child started. Later queries for this date range include later candidates. For job-level evidence, request all pages of `actions/runs/<run>/attempts/1/jobs` and the archive from `actions/runs/<run>/attempts/1/logs`. For vector commands, use the job's selected `BUSTER_VECTOR_ITEM`, recorded CPU model and inventory's “passed in … s, … s of CPU” lines. The same draw candidate number occurs in several matrices, so match the full matrix name when joining a sanitizer job.

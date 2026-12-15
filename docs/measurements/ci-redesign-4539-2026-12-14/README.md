# CI redesign #4539: before and after, December 8 to 15, 2026

Every phase of [#4539](https://github.com/buster14a/buster/issues/4539) against the December 8 baseline, with a zero-coverage-loss audit. The final cohort covers the runs after Phase 5 ([#5112](https://github.com/buster14a/buster/pull/5112)) merged at 2026-12-14 20:22 UTC, collected at 01:35 UTC on December 15: 26 passing merge-queue runs and 63 passing pull-request runs. [Issue #4619](https://github.com/buster14a/buster/issues/4619)

## Summary

Passing first attempts of `9700x.yml`. A pull request counts only if its rows ran. Quantiles are nearest-rank. Runner-minutes sum each hosted job's elapsed time; that sum reproduces the issue's baseline figures (49 and 354-369).

| Metric | Baseline | After Phase 4 | After Phase 5 | Change | #4539's projection |
| --- | ---: | ---: | ---: | ---: | ---: |
| PR wall p50 (p90) | 11.6 (12.5) min, n=72 | 10.9 (12.7), n=77 | 10.5 (11.7), n=63 | -9% | 6.5-7.5 min |
| PR runner-minutes p50 | 48.9 | 40.4 | 39.2 | -20% | - |
| Queue wall p50 (p90, max) | 21.7 (31.5, 39.5) min, n=32 | 26.6 (29.2, 39.0), n=17 | 20.2 (22.2, 23.9), n=26 | -7% (p90 -30%) | 10-12 min |
| Queue runner-minutes p50 | 358.7 | 317.1 | 311.4 | -13% | 165-195 |
| Queue jobs that ran, p50 | 84 | 78 | 78 | -6 | - |
| Queue draws that took no item, p50 | 46 | 42 | 42 | -4 | - |
| Queue artifacts per run, p50 | 287, 1.83 GB | 266, 1.59 GB | 266, 1.59 GB | -13% | ~0.9 GB |
| `build.yml` wall p50, pull requests | 35.8 min, n=19 | 27.8, n=1 | 14.8, n=3 | -59% | 11-13 min |
| `selfhost.yml` wall p50, pull requests | 9.9 min, n=30 | 8.0, n=2 | 6.2, n=8 | -37% | 4-6 min |
| Runs failed at an artifact transfer | 1 of 200 | 0 of 174 | 0 of 179 | | - |
| Inventory headings run per configuration | all 176, 20 runs | all, 16 runs | all 165, 26 runs | none lost | all |

- **Near the projections:** `build.yml` and `selfhost.yml`.
- **Better, but far from them:** PR runner time fell a fifth and PR latency 1.1 minutes. Queue latency is back to 20.2 minutes at the median, with a much shorter tail (p90 31.5 → 22.2, max 39.5 → 23.9). Neither latency, nor queue runner time, nor artifact volume is near #4539's projection.
- **The queue's critical path** is now the three sanitizer rows' last items, all ending within a minute of each other at about 18 minutes ([below](#latency)).
- **Queue runner time** fell 13%, from 6 fewer fuzz jobs and faster plain builds. Its big costs, the sanitizer suites and every row's draws, stayed.

Every configuration ran every heading of the inventory at its own commit in all 78 sampled queue runs, before and after. The one coverage that moved is the benchmark units' link and `benchmark-preprocessor`'s option check: from every hosted candidate to the 9700X's runs (Phase 4, [below](#zero-coverage-loss-audit)).

These cohorts also differ in everything else that landed between December 8 and 15. The inventory went from 176 to 165 headings and other tests changed cost, so the comparison is not of the CI changes alone.

## Cohorts

Each run belongs to the phase whose code it tested ([`classify.sh`](classify.sh)):

| Phase | Merged (UTC) | Commit |
| --- | --- | --- |
| 1 [#4541](https://github.com/buster14a/buster/pull/4541) | 2026-12-08 20:22:55 | `1c4f2307` |
| 2 [#4546](https://github.com/buster14a/buster/pull/4546) | 2026-12-08 20:40:00 | `80e4fa4d` |
| 3 [#5078](https://github.com/buster14a/buster/pull/5078) | 2026-12-14 13:55:54 | `8eead783` |
| 4 [#5090](https://github.com/buster14a/buster/pull/5090) | 2026-12-14 16:07:22 | `72c4848f` |
| 5 [#5112](https://github.com/buster14a/buster/pull/5112) | 2026-12-14 20:22:36 | `66346560` |

- A merge-queue candidate belongs to the number of these merges that are ancestors of its commit. A candidate queued behind a phase's pull request contains that phase before it merges, so creation time alone would misfile it: 2 runs created before Phase 5 merged, #5112's own included, contain it. Merged candidates' commits are on main; others fall back to creation time.
- Any other run belongs to the phases merged before it was created. Runs of the five pull requests' own branches are left out.
- Phases 1 and 2 merged 17 minutes apart, so no cohort holds Phase 1 alone.

Collected with [`collect.sh`](collect.sh): the baseline through Phase 4 at 21:00-21:25 UTC on December 14, Phase 5 at 01:35 UTC on December 15.

| Window | `9700x.yml` queue runs | `9700x.yml` PR runs | `build.yml` / `selfhost.yml` PR runs |
| --- | --- | --- | --- |
| Baseline | latest 60 created 2026-12-07 to 2026-12-08 18:49:59 (the issue's split, before #4541 opened) | latest 80, same window | latest 30 each, from 2026-12-01 |
| Phases 1-2 | latest 60 created before Phase 3 merged | latest 80, same window | - |
| Phase 3 | all 6 | all 10 | - |
| Phase 4 | all 26 | all 147 | all 4 each |
| Phase 5 | all 27 | all 136 | all 5 / all 9 |

## Latency

The last job to end, apart from the qualification and record jobs that wait for all the others ([summary.md](summary.md#critical-path-of-passing-first-attempt-queue-runs)):

| Phase | runs | vector row | `build.yml` | fuzz row | native row |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 32 | 25 | 4 | 3 | 0 |
| 1-2 | 14 | 13 | 1 | 0 | 0 |
| 4 | 17 | 15 | 2 | 0 | 0 |
| 5 | 26 | 22 | 0 | 3 | 1 |

When each vector configuration's last item ended, in minutes after the run's creation (p50 over the runs whose logs were read), and which configuration ended last:

| Phase | runs | none | ASan | TSan | MSan | last: ASan / TSan / MSan |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 20 | 11.9 | 21.0 | 18.7 | 18.3 | 17 / 2 / 1 |
| 1-2 | 14 | 13.5 | 25.8 | 24.6 | 22.0 | 6 / 7 / 1 |
| 4 | 16 | 12.3 | 25.4 | 24.7 | 21.6 | 11 / 5 / 0 |
| 5 | 26 | 10.4 | 17.8 | 18.1 | 17.5 | 12 / 8 / 6 |

- **Before Phase 5:** between December 8 and 14 the sanitizer rows' last items ended 3-6 minutes later. In #4618's runs, the stale cost tables gave ASan's third shard 852-1,034 s while its second ran one 20 s command.
- **Phase 5:** its recollected tables bring the three sanitizer rows within a minute of each other and ASan's end 3.2 minutes under the baseline's.
- **`build.yml`:** the auxiliary build no longer sets the end of the runs that select it. Its three shards took 15.5 and 16.9 minutes in the queue, where the single job took 25.6-38 minutes.

## Runner time, draws and qualification

| Phase | Queue runner-min p50 (min-max) | rounded per job | PR runner-min p50 | Queue candidates / throwaway p50 | AVX-512 qualification, queue / PR |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 358.7 (302.6-403.5) | 412 | 48.9 | 69 / 46 | 63.5% of 2,241 / 60.3% of 864 |
| 1-2 | 371.0 (323.0-433.5) | 434 | 45.6 | 69 / 46 | 71.4% / 71.2% |
| 3 | 337.8 (328.0-369.3) | 391 | 48.1 | 63 / 42 | 67.6% / 72.2% |
| 4 | 317.1 (309.4-383.4) | 372 | 40.4 | 63 / 42 | 67.4% / 67.2% |
| 5 | 311.4 (253.3-377.8) | 365 | 39.2 | 63 / 42 | 69.0% of 1,670 / 68.7% of 760 |

- **Candidates.** The fuzz row draws 3 candidates for its one item instead of 9 for three (Phase 3), so every queue run starts 6 fewer jobs and has 4 fewer throwaway draws. The other rows' draws are unchanged.
- **Qualification.** 60-75% of probed runners had the AVX-512 features, against the issue's 66.7% sample. It is the hosted pool's draw, not something the redesign set.
- **PR runner time.** It fell at Phase 4 (48.1 → 40.4). The plain rows build 22 units without the benchmark units, and the plain builder reads parent objects.

## Artifacts

From every upload line in the sampled runs' logs ([`runlogs.sh`](runlogs.sh)). The artifact listings no longer show the baseline's 1-day artifacts (`compiler-objects-*`, `sanitizer-checker-*`, offline inputs), so they would undercount it by half; the logs still have them.

| Phase | runs | artifacts p50 | GB p50 (min-max) |
| --- | ---: | ---: | ---: |
| Baseline | 20 | 287 | 1.83 (1.83-1.91) |
| 1-2 | 14 | 287 | 2.06 (1.96-2.06) |
| 3 | 2 | 279 | 1.64 (1.64-1.65) |
| 4 | 16 | 266 | 1.59 (1.59-1.69) |
| 5 | 26 | 266 | 1.59 (1.59-1.69) |

- **Removed:** the three `libfuzzer-*` campaign archives, 363 MB a run at baseline and 427 MB at Phases 1-2. Phase 3 uploads the executable only on failure.
- **Kept:** the compiler objects for the next candidate, about 770 MB a run. Phase 4 added the plain row's archive (`compiler-objects-vector-none`, 65 MB).
- **Grew:** the offline inputs, from 78 to 104 MB between the baseline and the Phases 1-2 cohort.

Per-family means are in [summary.md](summary.md).

## Reliability

- **Transfer failures.** Of 200 baseline runs, one failed at a transfer step: `Download the vector row's draws, assignments and evidence`, #4537's failure. None of the 506 runs after Phase 1 failed at one (every outcome counted). In the 78 sampled queue runs' logs, all retries recovered: `download-artifact-retry` retried once (Phase 4), and `parent-objects.sh` retried an archive download twice (Phases 1-2).
- **Destroyed candidates.** `cancel-destroyed-queue.yml` ran 450 times from December 8 to 15 ([cancels.tsv](cancels.tsv)):
  - 245 were skipped because the candidate merged;
  - 33 were superseded in its concurrency group;
  - the other 172 swept: 73 of them cancelled at least one run, 109 runs in all, and no cancel failed.
- **Parent objects.** Every sanitizer builder in the samples restored its ancestor's objects, except 4 of 20 ASan and 2 of 20 MSan builders at baseline and 1 of 14 TSan builders in Phases 1-2. The plain vector builder gained parent objects in Phase 4, and its build steps fell from 219 to 158 s p50.

| Phase | ASan hits / calls | TSan | MSan | plain vector | ASan build s p50 | plain vector build s p50 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 218 / 588 (37%) | 302 / 760 (40%) | 245 / 588 (42%) | none | 371 | 219 |
| 1-2 | 192 / 441 (44%) | 190 / 567 (34%) | 196 / 441 (44%) | none | 366 | 235 |
| 4 | 161 / 513 (31%) | 178 / 640 (28%) | 180 / 496 (36%) | 185 / 640 (29%) | 326 | 163 |
| 5 | 361 / 810 (45%) | 406 / 1,040 (39%) | 398 / 816 (49%) | 411 / 1,040 (40%) | 329 | 158 |

## Zero-coverage-loss audit

Each redesign merge was compared with its own first parent, so that other pull requests' changes during the week stay out of it ([`audit-diffs.sh`](audit-diffs.sh), output in [coverage/diffs.txt](coverage/diffs.txt)). Each claim was then checked in the runs' logs.

- **Inventory.** In all five merges, `tools/ci/correctness.tests` changed only comments and `[N CPUs]` budgets (Phase 2 recalibrated 19). No heading or command changed.
  - In each of the 78 sampled queue runs, each of the five configurations (native none, vector none, ASan, TSan, MSan) ran every heading of the inventory at the run's own commit, with none missing and none extra ([coverage/headings.tsv](coverage/headings.tsv)).
  - Two headings repeat by design: `Test the early driver feedback corpus` also runs in each shard's early-feedback step, and `Check unity fixture ownership without rebuilding` skips on the shard dealt it and runs in the builder's own step.
  - Other pull requests took the inventory from 176 to 165 headings during the week.
  - #4618 dropped the issue's `test-checker-asm --shard` split: the command takes 17-21 s.
- **Removed or merged steps.**
  - Phase 1 replaced the vector product's one-shot second download with the 3-attempt `download-artifact-retry` action.
  - Phase 2 merged three policy steps (Git hooks, tailnet hook, all-core gauge fixtures) into one parallel step that runs the same commands. It moved the policy job's fixtures into `CI glue fixtures`, and the two jobs together run the same scripts and self-tests before and after.
  - Phase 3 replaced the per-campaign fuzz items with per-campaign build and fuzz steps in one job.
- **Steps allowed to fail.** Phase 1 added `continue-on-error` to five kinds of step, and to no test step:
  - the retry action's first two attempts (the third stays fatal);
  - the cancel sweep;
  - the optional sanitizer-checker transfer, which builds locally when the helper is absent;
  - four diagnostic uploads.
- **Fuzzing.** The frontend and the ELF override keep `-seed=133`, `-runs=10000` (`100000` on schedule and dispatch), the dictionary and the limits. The crash-replay proof keeps its planted crash, `cmp` of the preserved input and exact replay. Phase 3 builds the fuzz row for the vector target (`BUSTER_HOST_ARCH=vector`) instead of native. In each sampled run's logs, both fuzzing campaigns end `Done 10000 runs` at seed 133 (once 10001, in Phases 1-2), one of them on the ELF import's entry ([logs/fuzz.tsv](logs/fuzz.tsv)).
- **Sanitizer detectors.** No redesign merge touched the detector steps. In every passing queue run of every phase, all 12 sanitizer items (ASan, TSan and MSan, 4 shards each) passed `Set fatal sanitizer policy and verify every enabled detector` and `Reject sanitizer reports even from expected-failure subprocesses`.
- **`build.yml`.** Phase 5's three shards own the old full run's 13 steps between them, each once ([coverage/diffs.txt](coverage/diffs.txt)).
  - By the logs, the single job's 168 `build-regression: ok:` checks on #5112's base equal its shards' 139 + 15 + 14 in queue run [49379534560](https://github.com/buster14a/buster/actions/runs/49379534560).
  - Every later run passed all three shards, with 168-170 checks: [#5003](https://github.com/buster14a/buster/pull/5003) added two sources' ownership records.
  - The baseline's single job ran 178 checks on December 8's tree ([coverage/auxiliary.tsv](coverage/auxiliary.tsv)).
- **`selfhost.yml`.** The same 14 stage 2 smoke commands, now run at once. Every sampled bootstrap passed 14 of 14 smoke commands and 10 probe executions, before and after.
- **The analyzer, `build-pgo.yml`, `tier1-problem.yml` and the C policy self-tests.** No redesign merge changed what they run. Phase 1 added the new retry action's path to `tier1-problem.yml`'s triggers.
- **What moved: benchmark units (Phase 4).** With `BUSTER_OMIT_BENCHMARKS=1`, no hosted row's executable has the 23 benchmark units, as no sanitizer row's ever had. `test-preprocessor` and `test-executable` now accept the stand-in's refusal for those commands, as they do on sanitizer rows.
  - Still compiled with Release's `-Wall -Werror`: by `Clang Static Analyzer` on every pull request and candidate (all 43 sources of `build.sh print-sources`), and by the self-host stage 2.
  - Their link, and `benchmark-preprocessor`'s location-option check, now run only on the 9700X's builds, not on every hosted candidate. Those builds leave nothing out and run the whole inventory natively on scheduled and dispatched runs.

## ci-timings receipts

[`ci-timings/`](ci-timings/) holds four receipts of `tools/ci/timings.sh`, the collector `ci-timings.yml` runs:

| Receipt | Window | Complete? |
| --- | --- | --- |
| [`dispatch-49439587488`](ci-timings/dispatch-49439587488/) | `ci-timings.yml` on main, `split_at=2026-12-08T18:50:00Z`, `run_limit=40` | Before side partly; after side not read |
| [`dispatch-49439590535`](ci-timings/dispatch-49439590535/) | `ci-timings.yml` on main, `split_at=2026-12-14T20:22:36Z`, `run_limit=40` | Before side partly; after side not read |
| [`baseline-local`](ci-timings/baseline-local/) | local, `CI_TIMINGS_UNTIL=2026-12-08T18:49:59Z`, `run_limit=50` | Yes (461 of 10,000 requests) |
| [`after-local`](ci-timings/after-local/) | local, `CI_TIMINGS_SINCE=2026-12-14T20:22:36Z`, `run_limit=50` | Yes (179 of 10,000 requests) |

- **Dispatch limits.** The workflow's collector stops at 600 API requests and 600 seconds, and its dispatch inputs can't raise them. Both dispatches spent the budget on the before window, leaving 779 and 563 observations unread and every after-side run unknown. [artifacts.sha256](ci-timings/artifacts.sha256) holds the two artifacts' SHA-256.
- **Local runs.** Run through the API with the four workflows the issue names, `CI_TIMINGS_LOG_LIMIT=0` and a budget of 10,000 requests and 3,600 s.

The local receipts count every outcome and every pull request, documentation-only ones and early failures included, so they don't match this record's passing first attempts with rows:

| `timings --accounting`, p50 | Baseline queue | After Phase 5 queue | Baseline PR | After Phase 5 PR |
| --- | ---: | ---: | ---: | ---: |
| First useful feedback | 44.5 s | 162.5 s | 62.5 s | 129.5 s |
| Completion proxy | 1,239 s | 1,188 s | 696.5 s | 457.5 s |
| Longest job queue wait | 3 s | 3 s | 3 s | 3 s |
| Runner-minutes per sampled commit | 313.4 | 281.9 | 48.9 | 29.2 |

The first useful feedback rose because of a step name, not slower feedback:
- `timings.c` counts the first completed step whose name starts with one of its correctness prefixes.
- At baseline that was the policy job's `Check the all-core gauge's reductions against fixtures`, done 35 s after creation.
- Phase 2 merged it into `Exercise Git hooks, tailnet hook and all-core gauge fixtures`, which no prefix matches. The first match is now `CI glue fixtures`'s step, at about 160 s.

## Reproduce

```sh
R=/tmp/ci-redesign; B=path/to/buster   # B: a checkout with history back to 2026-12-07
git -C "$B" fetch --shallow-since=2026-12-06T00:00:00Z origin main
bash collect.sh "$R" B0 9700x.yml merge_group 2026-12-07T00:00:00Z..2026-12-08T18:49:59Z 60
bash collect.sh "$R" B0 9700x.yml pull_request 2026-12-07T00:00:00Z..2026-12-08T18:49:59Z 80
bash collect.sh "$R" B0 build.yml pull_request 2026-12-01T00:00:00Z..2026-12-08T18:49:59Z 30
bash collect.sh "$R" B0 selfhost.yml pull_request 2026-12-01T00:00:00Z..2026-12-08T18:49:59Z 30
bash collect.sh "$R" P2 9700x.yml merge_group 2026-12-08T20:40:00Z..2026-12-14T13:55:53Z 60
bash collect.sh "$R" P2 9700x.yml pull_request 2026-12-08T20:40:00Z..2026-12-14T13:55:53Z 80
bash collect.sh "$R" P3 9700x.yml merge_group 2026-12-14T13:55:54Z..2026-12-14T16:07:21Z 100
bash collect.sh "$R" P3 9700x.yml pull_request 2026-12-14T13:55:54Z..2026-12-14T16:07:21Z 100
bash collect.sh "$R" P4 9700x.yml merge_group 2026-12-14T16:07:22Z..2026-12-14T20:22:35Z 100
bash collect.sh "$R" P4 9700x.yml pull_request 2026-12-14T16:07:22Z..2026-12-14T20:22:35Z 200
bash collect.sh "$R" P4 build.yml pull_request 2026-12-14T16:07:22Z..2026-12-14T20:22:35Z 100
bash collect.sh "$R" P4 selfhost.yml pull_request 2026-12-14T16:07:22Z..2026-12-14T20:22:35Z 100
bash collect.sh "$R" P5 9700x.yml merge_group 2026-12-14T20:22:36Z..2026-12-15T01:35:00Z 100
bash collect.sh "$R" P5 9700x.yml pull_request 2026-12-14T20:22:36Z..2026-12-15T01:35:00Z 300
bash collect.sh "$R" P5 build.yml pull_request 2026-12-14T20:22:36Z..2026-12-15T01:35:00Z 100
bash collect.sh "$R" P5 selfhost.yml pull_request 2026-12-14T20:22:36Z..2026-12-15T01:35:00Z 100
bash classify.sh "$R" "$B" > phases.tsv
bash normalize.sh "$R" . phases.tsv
for c in B0 P2 P4; do bash runlogs.sh "$R" "$c" 20 logs; done
bash runlogs.sh "$R" P5 40 logs   # then xz -9 logs/uploads.tsv logs/headings.tsv
bash coverage.sh "$R" logs/headings.tsv.xz "$B" > coverage/headings.tsv
bash audit-diffs.sh "$B" > coverage/diffs.txt
bash cancels.sh > cancels.tsv
bash summarize.sh . > summary.md
```

The Phase 5 window was collected with `>=2026-12-14T20:22:36Z` at 01:35 UTC, which then held the runs above. [coverage/auxiliary.tsv](coverage/auxiliary.tsv) comes from [`auxiliary.sh`](auxiliary.sh):
- the baseline's latest 5 `build.yml` and `selfhost.yml` pull-request runs, and the latest 4 queue runs that ran an auxiliary workflow;
- the Phase 4 window's runs, `#5112`'s own included;
- the Phase 5 window's latest 5 of each, and the latest 6 queue runs that ran one.

Run logs expire after 90 days.

## Files

- [summary.md](summary.md): every table, generated by [`summarize.sh`](summarize.sh).
- [runs.tsv](runs.tsv): one line per run with its phase and accounting. [phases.tsv](phases.tsv): each run's phase and how it was decided.
- [jobs.tsv.xz](jobs.tsv.xz), [artifacts.tsv.xz](artifacts.tsv.xz): every job, and every artifact still listed.
- [logs/](logs/): what [`runlogs.sh`](runlogs.sh) kept from the sampled queue runs' logs: uploads, retries, builders, headings and fuzz campaigns.
- [coverage/](coverage/): the merge diffs, the heading audit and the auxiliary checks.
- [cancels.tsv](cancels.tsv): every `cancel-destroyed-queue.yml` run.
- [ci-timings/](ci-timings/): `timings.sh` receipts.
- [raw.sha256](raw.sha256): the SHA-256 of the raw API responses' archive, which is not kept here.

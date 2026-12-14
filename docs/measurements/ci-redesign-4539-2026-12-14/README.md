# CI redesign #4539: before and after, December 14, 2026

**Status: interim.** Phase 5 ([#5112](https://github.com/buster14a/buster/pull/5112)) merged at 20:22 UTC today. This record holds the baseline, the cohorts between phases, and the coverage audit. The post-Phase-5 cohort has 4 passing queue runs and 7 passing pull-request runs so far, against the issue's n ≥ 20. It will be filled in once 20 of each exist, with the same scripts. Until then, the post-Phase-4 cohort is the largest sample after the redesign. [Issue #4619](https://github.com/buster14a/buster/issues/4619) · [Tracking issue #4539](https://github.com/buster14a/buster/issues/4539)

## Summary

Passing first attempts of `9700x.yml`. A pull request counts only if its rows ran. Quantiles are nearest-rank. Runner-minutes sum each hosted job's elapsed time; that sum reproduces the issue's baseline figures (49 and 354-369).

| Metric | Baseline | After Phase 4 | After Phase 5 (interim) | #4539's projection |
| --- | ---: | ---: | ---: | ---: |
| PR wall p50 (p90) | 11.6 (12.5) min, n=72 | 10.9 (12.7) min, n=77 | 10.9 (12.6) min, n=7 | 6.5-7.5 min |
| PR runner-minutes p50 | 48.9 | 40.4 | 39.8 | - |
| Queue wall p50 (p90) | 21.7 (31.5) min, n=32 | 26.6 (29.2) min, n=17 | 20.6 (21.9) min, n=4 | 10-12 min |
| Queue runner-minutes p50 | 358.7 | 317.1 | 308.1 | 165-195 |
| Queue jobs that ran, p50 | 84 | 78 | 78 | - |
| Queue draws that took no item, p50 | 46 | 42 | 42 | - |
| Queue artifacts per run, p50 | 287, 1.83 GB | 266, 1.59 GB | 266, 1.59 GB | ~0.9 GB |
| `build.yml` | 35.8 min p50 alone (n=19); 30.6 min in the queue (n=4) | 27.9 min in the queue (n=2) | 15.5 min in the queue (n=1) | 11-13 min |
| `selfhost.yml` | 9.9 min p50 alone (n=30); 9.9 min in the queue (n=7) | 7.4 min in the queue (n=2) | 10.9 min in the queue (n=1) | 4-6 min |
| Runs failed at an artifact transfer | 1 of 200 | 0 of 174 | 0 of 28 | - |
| Inventory headings run per configuration | all 176 of 176, n=20 | all, n=16 | all 165 of 165, n=2 | all |

Against the baseline, PR runner time fell 17-19% and queue runner time 12-14%. Queue artifact volume fell 13% (0.24 GB): Phase 3 removed the fuzz row's 363 MB of `libfuzzer-*` artifacts, and Phase 4's plain-row compiler objects (65 MB) and larger offline inputs took back part of it. PR latency fell 0.7 min. Queue latency rose to 26-27 min between Phase 2 and Phase 4, then came back to 20.6 min after Phase 5. Neither latency is near #4539's projection, and neither is the queue's runner time. Every configuration ran every heading of the inventory at its own commit in every sampled queue run, before and after. The one coverage that moved is the benchmark units' link and `benchmark-preprocessor`'s option check: from every hosted candidate to the 9700X runs (Phase 4, [below](#zero-coverage-loss-audit)).

These cohorts also differ in everything else that landed between December 8 and 14: the inventory went from 176 to 165 headings, with other tests changing cost, so the comparison is not of the CI changes alone.

## Cohorts

Each run belongs to the phase whose code it tested ([`classify.sh`](classify.sh)):

| Phase | Merged | Commit |
| --- | --- | --- |
| 1 [#4541](https://github.com/buster14a/buster/pull/4541) | 2026-12-08 20:22:55 | `1c4f2307` |
| 2 [#4546](https://github.com/buster14a/buster/pull/4546) | 2026-12-08 20:40:00 | `80e4fa4d` |
| 3 [#5078](https://github.com/buster14a/buster/pull/5078) | 2026-12-14 13:55:54 | `8eead783` |
| 4 [#5090](https://github.com/buster14a/buster/pull/5090) | 2026-12-14 16:07:22 | `72c4848f` |
| 5 [#5112](https://github.com/buster14a/buster/pull/5112) | 2026-12-14 20:22:36 | `66346560` |

- A merge-queue candidate belongs to the number of these merges that are ancestors of its commit. A candidate queued behind a phase's pull request contains that phase before it merges, so creation time alone would misfile it. Merged candidates' commits are on main; others fall back to creation time.
- Any other run belongs to the phases merged before it was created. Runs of the five pull requests' own branches are left out.
- Phases 1 and 2 merged 17 minutes apart, so no cohort holds Phase 1 alone.

Collected ([`collect.sh`](collect.sh), at 21:00-21:25 UTC):

| Cohort | `9700x.yml` queue runs | `9700x.yml` PR runs | `build.yml` / `selfhost.yml` PR runs |
| --- | --- | --- | --- |
| Baseline | latest 60 created 2026-12-07 to 2026-12-08 18:49:59 (the issue's split, before #4541 opened) | latest 80, same window | latest 30 each, from 2026-12-01 |
| Phases 1-2 | latest 60 created before Phase 3 merged | latest 80, same window | - |
| Phase 3 | all 6 | all 10 | - |
| Phase 4 | all 26 | all 147 | all 4 each |
| Phase 5 | all, so far 4 | all, so far 27 | none yet |

## Latency

The vector row's verdict was the last job to end in 60 of the 72 passing queue runs; the auxiliary `build.yml` ended 8 and the fuzz row's verdict 4. In the 54 runs whose logs were read, the configuration whose last item finished last was ASan in 34, TSan in 17 and MSan in 3. The p50 time from a run's creation to the end of each configuration's last item:

| Phase | none | address | thread | memory |
| --- | ---: | ---: | ---: | ---: |
| Baseline (n=20) | 11.8 min | 20.9 | 18.7 | 18.3 |
| 1-2 (n=14) | 13.4 | 25.7 | 24.5 | 21.9 |
| 4 (n=16) | 12.2 | 25.4 | 24.7 | 21.5 |
| 5 (n=2) | 10.4 | 16.8 | 17.4 | 17.4 |

Between December 8 and 14 the sanitizer rows' last items ended 3-6 minutes later. In #4618's runs, the stale cost tables gave ASan's third shard 852-1,034 s while its second ran one 20 s command. Phase 5's recollected tables are the first to cut that path. After the sanitizer rows, the auxiliary `build.yml` sets the end of the runs that select it. Its sharded form took 15.5 minutes in the one queue run so far, against 25.6-38 minutes for the single job.

The full tables, with min, p90 and max, are in [summary.md](summary.md).

## Runner time, draws and qualification

| Phase | Queue runner-min p50 (min-max) | rounded per job | PR runner-min p50 | Queue candidates / throwaway p50 | AVX-512 qualification, queue |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | 358.7 (302.6-403.5) | 412 | 48.9 | 69 / 46 | 63.5% of 2,241 probes |
| 1-2 | 371.0 (323.0-433.5) | 434 | 45.6 | 69 / 46 | 71.4% of 975 |
| 3 | 337.8 (328.0-369.3) | 391 | 48.1 | 63 / 42 | 67.6% of 324 |
| 4 | 317.1 (309.4-383.4) | 372 | 40.4 | 63 / 42 | 67.4% of 1,083 |
| 5 (interim) | 308.1 (302.5-377.8) | 363 | 39.8 | 63 / 42 | 65.2% of 264 |

- **Candidates.** The fuzz row draws 3 candidates for its one item instead of 9 for three (Phase 3), so every run starts 6 fewer jobs and has 4 fewer throwaway draws. The others' draws are unchanged.
- **Qualification.** 60-75% of probed runners had the AVX-512 features, against the issue's 66.7% sample. It is the hosted pool's draw, not something the redesign set.
- **PR runner time.** It fell at Phase 4 (48.9 → 40.4): the plain rows build 22 units without the benchmark units, and the plain builder reads parent objects.

## Artifacts

From every upload line in the sampled runs' logs ([`runlogs.sh`](runlogs.sh)). The artifact listings no longer show the baseline's 1-day artifacts (`compiler-objects-*`, `sanitizer-checker-*`, offline inputs), so they would undercount it by half; the logs still have them.

| Phase | runs | artifacts p50 | GB p50 (min-max) |
| --- | ---: | ---: | ---: |
| Baseline | 20 | 287 | 1.83 (1.83-1.91) |
| 1-2 | 14 | 287 | 2.06 (1.96-2.06) |
| 3 | 2 | 279 | 1.64 (1.64-1.65) |
| 4 | 16 | 266 | 1.59 (1.59-1.69) |
| 5 (interim) | 2 | 266 | 1.59 (1.59-1.69) |

The three `libfuzzer-*` campaign archives (363 MB a run at baseline, 427 MB at Phases 1-2) are gone; Phase 3 uploads the executable only on failure. The compiler objects for the next candidate (about 770 MB a run) stay: Phase 4 added the plain row's archive (`compiler-objects-vector-none`, 65 MB). The offline inputs grew from 78 to 104 MB between the baseline and the Phases 1-2 cohort. Per-family means are in [summary.md](summary.md).

## Reliability

- **Transfer failures.** Of 200 baseline runs, one failed at a transfer step: `Download the vector row's draws, assignments and evidence`, #4537's failure. None of the 355 runs after Phase 1 failed at one (every outcome counted). In the 54 sampled queue runs' logs, `download-artifact-retry` retried once (Phase 4) and `parent-objects.sh` retried an archive download twice (Phases 1-2); all recovered.
- **Destroyed candidates.** `cancel-destroyed-queue.yml` ran 423 times from December 8 to 14. 223 were skipped because the candidate merged, and 33 were superseded in its concurrency group. The other 167 swept: 70 of them cancelled at least one run, 106 runs in all, and no cancel failed ([cancels.tsv](cancels.tsv)).
- **Parent objects.** Every sanitizer builder in the samples restored its ancestor's objects, except 4 of 20 ASan and 2 of 20 MSan builders at baseline and 1 of 14 TSan builders in Phases 1-2. The remote-storage hit rates were 37-42% at baseline and 28-36% after Phase 4, of 31-40 cacheable calls. The plain vector builder gained parent objects in Phase 4: 29% hits, and its build steps fell from 219 s to 163 s p50.

| Phase | ASan hits / calls | TSan | MSan | plain vector | ASan build s p50 | plain vector build s p50 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 218 / 588 | 302 / 760 | 245 / 588 | none | 371 | 219 |
| 1-2 | 192 / 441 | 190 / 567 | 196 / 441 | none | 366 | 235 |
| 4 | 161 / 513 | 178 / 640 | 180 / 496 | 185 / 640 | 326 | 163 |
| 5 (interim) | 27 / 62 | 29 / 80 | 30 / 62 | 31 / 80 | 306 | 155 |

## Zero-coverage-loss audit

Each redesign merge was compared with its own first parent, so that other pull requests' changes during the week stay out of it ([`audit-diffs.sh`](audit-diffs.sh), output in [coverage/diffs.txt](coverage/diffs.txt)). Each claim was then checked in the runs' logs.

- **Inventory.** In all five merges, `tools/ci/correctness.tests` changed only comments and `[N CPUs]` budgets (Phase 2 recalibrated 19). No heading, command or directive changed. In each of the 54 sampled queue runs, each of the five configurations (native none, vector none, ASan, TSan, MSan) ran every heading of the inventory at the run's own commit, with none missing and none extra ([coverage/headings.tsv](coverage/headings.tsv)). Two headings repeat by design: `Test the early driver feedback corpus` also runs in each shard's early-feedback step, and `Check unity fixture ownership without rebuilding` skips on the shard dealt it and runs in the builder's own step. The inventory's own size went from 176 to 165 headings through other pull requests during the week. #4618 dropped the `test-checker-asm --shard` split the issue named: the command takes 17-21 s.
- **Removed or merged steps.** Phase 1 replaced the vector product's one-shot second download with the 3-attempt `download-artifact-retry` action. Phase 2 merged three policy steps (Git hooks, tailnet hook, all-core gauge fixtures) into one parallel step that runs the same commands. Phase 3 replaced the per-campaign fuzz steps with per-campaign build and fuzz steps in one job.
- **Steps allowed to fail.** Phase 1 added `continue-on-error` to the retry action's first two attempts (the third stays fatal) and to the sweep. It added it to the optional sanitizer-checker transfer, which builds locally when the helper is absent, and to four diagnostic uploads. No test step got it.
- **Fuzzing.** The same `-seed=133`, `-runs=10000` (`100000` on schedule and dispatch), dictionary and limits, for the frontend and the ELF override. The crash-replay proof keeps its planted crash, `cmp` of the preserved input and exact replay. Phase 3 builds the fuzz row for the vector target (`BUSTER_HOST_ARCH=vector`) instead of native. Each sampled run's logs show both fuzzing campaigns ending `Done 10000 runs` at seed 133 (once 10001, in Phases 1-2), one on the ELF import's entry ([logs/fuzz.tsv](logs/fuzz.tsv)).
- **Sanitizer detectors.** No redesign merge touched the detector steps. In every passing queue run of every phase, all 12 sanitizer items (ASan, TSan and MSan, 4 shards each) passed `Set fatal sanitizer policy and verify every enabled detector` and `Reject sanitizer reports even from expected-failure subprocesses`.
- **`build.yml`.** Phase 5's three shards own the old full run's 13 steps between them, each once ([coverage/diffs.txt](coverage/diffs.txt)). By the logs, the single job's 168 `build-regression: ok:` checks on December 14 equal the shards' 139 + 15 + 14 in queue run [49379534560](https://github.com/buster14a/buster/actions/runs/49379534560). The baseline's single job ran 178 checks on December 8's tree ([coverage/auxiliary.tsv](coverage/auxiliary.tsv)).
- **`selfhost.yml`.** The same 14 stage 2 smoke commands, now run at once. Every sampled bootstrap passed 14 of 14 smoke commands and 10 probe executions, before and after.
- **The analyzer, `build-pgo.yml`, `tier1-problem.yml` and the C policy self-tests.** No redesign merge changed what they run. Phase 1 added one path to `tier1-problem.yml`'s triggers, the new retry action. Phase 2 moved the policy job's fixtures into `CI glue fixtures`, run in parallel: the glue and policy jobs together run the same fixture scripts and self-tests before and after (a comment naming `tools/ci/hosted-product.sh` is the only difference).
- **What moved: benchmark units (Phase 4).** With `BUSTER_OMIT_BENCHMARKS=1`, no hosted row's executable has the 23 benchmark units, as no sanitizer row's ever had. `test-preprocessor` and `test-executable` now take the stand-in's refusal for their commands, as they do on sanitizer rows. The units are still compiled with Release's `-Wall -Werror` by `Clang Static Analyzer` (all 43 sources of `build.sh print-sources`) on every pull request and candidate, and by the self-host stage 2. Their link, and `benchmark-preprocessor`'s location-option check, now run only on the 9700X's builds, which leave nothing out and run the whole inventory natively on its scheduled and dispatched runs, not on every hosted candidate.

## ci-timings receipts

[`ci-timings/baseline-local/`](ci-timings/baseline-local/) holds `tools/ci/timings.sh`'s receipts for the baseline window, run locally through the API with `CI_TIMINGS_UNTIL=2026-12-08T18:49:59Z`, `CI_TIMINGS_RUN_LIMIT=50` and the four workflows the issue names. `ci-timings.yml`'s dispatch inputs have no upper bound on the window, so it cannot read a baseline that ended before the latest runs. Its summary's queue sample, 313.4 runner-minutes a run, counts every outcome, cancelled runs included. The post-Phase-5 dispatch will be added with the final cohort.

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
bash collect.sh "$R" P5 9700x.yml merge_group '>=2026-12-14T20:22:36Z' 100
bash collect.sh "$R" P5 9700x.yml pull_request '>=2026-12-14T20:22:36Z' 200
bash classify.sh "$R" "$B" > phases.tsv
bash normalize.sh "$R" . phases.tsv
for c in B0 P2 P4 P5; do bash runlogs.sh "$R" "$c" 20 logs; done   # then xz -9 logs/uploads.tsv logs/headings.tsv
bash coverage.sh "$R" logs/headings.tsv.xz "$B" > coverage/headings.tsv
bash audit-diffs.sh "$B" > coverage/diffs.txt
bash cancels.sh > cancels.tsv
bash summarize.sh . > summary.md
```

`auxiliary.sh` produced [coverage/auxiliary.tsv](coverage/auxiliary.tsv) from the baseline's latest 5 `build.yml` and `selfhost.yml` pull-request runs, and from the Phase 4 window's runs, `#5112`'s own included. A later collection returns the same runs for the closed windows. The Phase 5 window keeps growing, and run logs expire after 90 days.

## Files

- [summary.md](summary.md): every table, generated by [`summarize.sh`](summarize.sh).
- [runs.tsv](runs.tsv): one line per run with its phase and accounting; [phases.tsv](phases.tsv): each run's phase and how it was decided.
- [jobs.tsv.xz](jobs.tsv.xz), [artifacts.tsv.xz](artifacts.tsv.xz): every job and listed artifact.
- [logs/](logs/): what [`runlogs.sh`](runlogs.sh) kept from the sampled queue runs' logs: uploads, retries, builders, headings and fuzz campaigns.
- [coverage/](coverage/): the merge diffs, the heading audit and the auxiliary checks.
- [cancels.tsv](cancels.tsv): every `cancel-destroyed-queue.yml` run.
- [ci-timings/](ci-timings/): `timings.sh` receipts.
- [raw.sha256](raw.sha256): the SHA-256 of the raw API responses' archive, which is not kept here (358 MB).

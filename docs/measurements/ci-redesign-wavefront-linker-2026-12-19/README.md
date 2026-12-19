# CI redesign Phase 7: Wavefront and linker before/after record, 2026-12-19

Before/after measurement and coverage audit for the Wavefront/linker CI redesign
in [#5463](https://github.com/buster14a/buster/issues/5463), answering
[#5470](https://github.com/buster14a/buster/issues/5470). The live snapshot
cutoff is **2026-12-19T13:30:00Z**. At that time no pull request was open, so
the post-Phase-6 cohort is small (two merge-queue candidates and one pull
request); the combined post-Phase-5/6 hosted contract has five passing
merge-queue candidates and five passing pull-request runs.

The changes measured are the six merged phases:

| Phase | PR / merge | Merge commit | Merged (GitHub mergedAt, UTC) |
| --- | --- | --- | --- |
| 1 | [#5479](https://github.com/buster14a/buster/pull/5479) (`#5464`) | `2d855648c` | 2026-12-18 19:44:58 |
| 2 | [#5482](https://github.com/buster14a/buster/pull/5482) (`#5465`) | `b287dca36` | 2026-12-18 21:07:36 |
| 3 | [#5508](https://github.com/buster14a/buster/pull/5508) (`#5466`) | `8816c9f22` | 2026-12-19 08:04:57 |
| 3 follow-up | [#5510](https://github.com/buster14a/buster/pull/5510) (`#5466`) | `38e1874d6` | 2026-12-19 08:30:14 |
| 4 | [#5512](https://github.com/buster14a/buster/pull/5512) (`#5467`) | `2b7962afb` | 2026-12-19 09:04:28 |
| 5 | [#5516](https://github.com/buster14a/buster/pull/5516) (`#5468`) | `a724ab86e` | 2026-12-19 11:12:58 |
| 5 follow-up | [#5517](https://github.com/buster14a/buster/pull/5517) | `e4a9cac6d` | 2026-12-19 11:32:38 |
| 6 | [#5518](https://github.com/buster14a/buster/pull/5518) (`#5469`) | `3ed3b8c4a` | 2026-12-19 12:48:26 |

The documentation consolidation and the `timings-worker` no-split accounting fix
from this work are in [buster PR #5526](https://github.com/buster14a/buster/pull/5526).

## Summary

Passing first attempts of `9700x.yml`; pull requests count only when their rows
ran. Wall time is `updated_at - created_at`. Runner-minutes sum each GitHub-hosted
job's `completed_at - started_at`. Throwaway redraws are draw-candidate jobs whose
checkout-triggering-commit step did not succeed (all under 35 s). Artifact volume
counts every successful upload line in the sampled runs' logs, including 1-day
artifacts already expired from the API listings. Draw qualification is qualified
probe artifacts over all probe artifacts.

The **Published baseline** column is the sample in [#5463](https://github.com/buster14a/buster/issues/5463)
(n=12 PR code-changing, n=10 queue, collected before the issue was filed at
18:28 UTC on 2026-12-18). The **Recomputed baseline** column is this record's
uniform full-day cohort (all first-attempt passing code-changing PR and
merge-queue runs created 2026-12-18 before Phase 1 merged). It matches the
published baseline's p50 wall times and runner-minutes within about 1%.

| Metric | Published baseline (#5463) | Recomputed baseline (n=110 PR / 51 MQ) | Post-Phase-5 (n=4 / 3) | Post-Phase-6 (n=1 / 2) | Post-Phase-5/6 (n=5 / 5) | Change (recomputed → post-5/6) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PR wall p50 (p90 / max), s | 209 (221 / 233) | 212 (233 / 401) | 227 (257 / 257) | 266 (266 / 266) | 235 (266 / 266) | +11% |
| PR runner-min p50 (p90 / max) | 12.5 (12.8 / 14.4) | 12.6 (13.7 / 15.4) | 8.6 (8.8 / 8.8) | 10.6 (10.6 / 10.6) | 8.6 (10.6 / 10.6) | -32% |
| PR active jobs p50 (p90) | 22 (22) | 22 (22) | 18 (18) | 23 (23) | 18 (23) | -18% |
| PR throwaway redraws p50 (p90) | 8 (8) | 8 (8) | 4 (4) | 8 (8) | 4 (8) | -50% |
| PR AVX-512 draw qualification | — | 68.8% of 1,320 probes | 70.8% of 24 | 60.0% of 10 | 67.6% of 34 | -1.2 pts |
| PR artifacts p50 / GB p50 | — | 50 / 0.01 GB | 29 / 0.07 GB | 43 / 0.07 GB | 29 / 0.07 GB | -42% count / ~12→71 MB |
| Queue wall p50 (p90 / max), s | 278 (330 / 338) | 279 (338 / 440) | 282 (332 / 332) | 269 (293 / 293) | 282 (332 / 332) | +1% |
| Queue runner-min p50 (p90 / max) | 53.4 (67.4 / 69.5) | 53.5 (67.1 / 71.6) | 29.1 (42.4 / 42.4) | 30.6 (31.0 / 31.0) | 30.6 (42.4 / 42.4) | -43% |
| Queue active jobs p50 (p90) | 78 (90) | 78 (90) | 44 (56) | 44 (44) | 44 (56) | -44% |
| Queue throwaway redraws p50 (p90) | 43 (49) | 42 (48) | 18 (24) | 18 (18) | 18 (24) | -57% |
| Queue AVX-512 draw qualification | — | 69.9% of 3,307 probes | 64.4% of 90 | 68.5% of 54 | 66.0% of 144 | -3.9 pts |
| Queue artifacts p50 / GB p50 | — | 264 / 0.13 GB | 113 / 0.16 GB | 113 / 0.16 GB | 113 / 0.16 GB | -57% count / +0.03 GB |
| Wavefront runtime coverage (w1 / m1 / t1) | 0% / 0% / 0% | 0% / 0% / 0% | 100% PR w1; 100% MQ w1,m1,t1 | 100% PR w1; 100% MQ w1,m1,t1 | 100% PR w1; 100% MQ w1,m1,t1 | **0% → 100%** |

- **Runner time, jobs and redraws fell substantially.** Queue runner-minutes
  fell 43%, queue jobs 44% and queue throwaway redraws 57%; PR runner-minutes
  fell 32%, jobs 18% and redraws 50%. The single item per vector configuration
  (#5464), removal of the duplicate hosted native row and draw changes account
  for the reduction.
- **Wall time is essentially flat on the queue and worse on pull requests.**
  The Phase-5/6 projections in #5463 (queue wall 150-190 s; PR wall 100-135 s;
  queue runner-min 18-24; queue jobs/redraws 30-34/12-14) were not met for wall
  time. On the queue, wall is now governed by the vector row's verdict
  (~230-244 s), the CI glue fixtures (159-204 s), the fuzz verdict (~206-217 s),
  the Wavefront verdict (~185-199 s) and the analyzer (~68-91 s); cutting draws
  and duplicate builds reduced runner-minutes without shortening the longest
  lane. On pull requests, the new Wavefront `w1` gate (verdict end 186-196 s)
  and the vector verdict (189-225 s) sit on the critical path beside the
  analyzer (91-106 s), so the added coverage raised PR wall from 212 s to 235 s.
- **Artifact bytes rose while counts fell.** Queue artifact count fell from 264
  to 113, but bytes rose from 0.13 GB to 0.16 GB because of the new
  `wavefront-inputs` bundle (48.3 MB on every hosted run) and the memory-admission
  diagnostics moved into the plain PR item (12.7 MB) when the constrained arenas
  moved there. PR volume rose from 50 artifacts / 0.01 GB to 29 / 0.07 GB for
  the same reasons.
- The single Phase-6 PR run (`50489875263`) needed a second vector draw and ran
  the Wavefront draw as well (23 jobs, 8 throwaway candidates); its 266 s wall
  is not representative of the four other post-Phase-5 PR runs (227-257 s).
- **Draw qualification is unchanged** (about 66-70% of probes qualify), which is
  the hosted runner pool's mix, not a redesign lever.

## Cohorts and method

All runs are `9700x.yml` (`Tests and Zen 5 benchmarks`), passing first attempts
(`conclusion=success`, `run_attempt=1`). For pull requests, runs whose rows did
not run (documentation-only assembly) are excluded. A merge-queue candidate is
classified by ancestry of the phase merge commits in its commit where the commit
is available, otherwise by creation time; other runs are classified by creation
time against each phase's GitHub merged-at timestamp. Runs of the phase pull
requests' own branches (`ci-5464-phase1`, `agy/ci-5465-buster-ld-target`,
`claude/upbeat-gates-jxpyry`, `issue5467_fix`, `opencode/5468-ci-fuzz`,
`opencode/5469-ci-wavefront-benchpress`) are excluded ("x"). Phase 5's follow-up
PR #5517 is a normal post-Phase-5 merge and is included; Phase 6 adds only
native 9700X/wavefront measurement paths, so the hosted PR/queue contract is
identical for Phases 5 and 6 — the combined post-Phase-5/6 column pools them.

| Cohort | PR runs | Queue runs | Notes |
| --- | ---: | ---: | --- |
| Baseline (Dec 18 before 19:44:58Z) | 110 | 51 | 116 completed PRs, 5 cancelled, 111 successful; one phase-branch PR excluded |
| Phase 1–4 intermediate | 2–19 per phase | 4–17 per phase | outcome table in [summary.md](summary.md) |
| Post-Phase-5 (11:12:58Z–12:48:25Z) | 4 | 3 | includes the Phase-5 merge candidate started at 11:07:40Z |
| Post-Phase-6 (from 12:43:35Z candidate / 12:48:26Z merge) | 1 | 2 | includes #5518's own merge candidate `50488868774` and `50490344310` |
| **Post-Phase-5/6 combined** | **5** | **5** | all passing first attempts through 13:30 UTC |

Raw collection resumes from the Actions API with [`collect.sh`](collect.sh);
[`classify.sh`](classify.sh) produces [phases.tsv](phases.tsv);
[`normalize.sh`](normalize.sh) produces [runs.tsv](runs.tsv),
[jobs.tsv.xz](jobs.tsv.xz) and [artifacts.tsv.xz](artifacts.tsv.xz).
[`runlogs.sh`](runlogs.sh) reads 40 sampled runs' log archives (latest 20
baseline queue, latest 10 baseline PR, and every post-Phase-5/6 run; 6600 upload
lines, 2140 heading reports, 55 fuzz campaign lines) and keeps only the derived
tables in [logs/](logs/). [summary.md](summary.md) is generated by
[`summarize.sh`](summarize.sh).

## Critical path detail

Median job end times in seconds after run creation (and job duration) from the
passing first-attempt jobs:

| Cohort | Event | CI glue fixtures end (dur) | Clang Static Analyzer end (dur) | Vector row verdict end (dur) | Wavefront verdict end (dur) | Fuzz verdict end (dur) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | PR | 169 (161) | 68 (61) | 176 (8) | — | — |
| Baseline | Queue | 162 (155) | 68 (61) | 237 (11) | — | 206 (7) |
| Phase 5 | PR | — (not selected) | 91 (84) | 189 (9) | 196 (9) | — |
| Phase 5 | Queue | 159 (135) | 88 (80) | 244 (12) | 185 (14) | 217 (8) |
| Phase 6 | PR | — (not selected) | 106 (98) | 225 (12) | 186 (12) | — |
| Phase 6 | Queue | 204 (174) | 68 (62) | 230 (7) | 199 (9) | 206 (10) |

The last-job family counts in [summary.md](summary.md) show the same shift:
baseline PRs ended last in the vector row (72/110) or glue (38/110); baseline
queue candidates in the vector row (39/51), fuzz (5/51) or build.yml (7/51).
Baseline queue candidates ran the performance readers in-row five times
(51/51 runs), whereas post-Phase-5/6 they run once in the standalone job
(5/5 runs; PR runs only when the selector selects their inputs). The baseline
queue ran 20 correctness-suite jobs (four configurations × four shards plus the
native plain row); post-Phase-5/6 candidates run four (one per configuration).

## Coverage audit

### Phase diffs

[`audit-diffs.sh`](audit-diffs.sh) diffs each phase merge against its first
parent; the output is [coverage/diffs.txt](coverage/diffs.txt).

- `tools/ci/correctness.tests` stayed at **15 headings** in every phase merge.
  The only command change was Phase 2's daemon heading: it now uses the prebuilt
  `buster-ld` beside the compiler and falls back to compiling it only for an
  older installed product; the test and checks are unchanged.
- **Phase 1 (#5464):** one item per vector configuration, no duplicate hosted
  `native` plain row; constrained arenas moved from the native row's shard 1 to
  the vector plain item `n1` (now also run on PRs); first-party performance
  readers moved from every row's item 1 to one standalone job; PR glue fixtures
  are path-gated while every candidate runs them.
- **Phase 2 (#5465):** `buster-ld` is a default Release product; the Clang Static
  Analyzer step now covers `src/buster/compiler/buster_ld.c`,
  `tools/wavefront/wf_cc.c` and `tools/wavefront/wf_driver.c` in addition to all
  compiler units; `wf_cc.o`'s undefined glibc symbols are checked against
  `tools/wavefront/wf_cc_glibc.allow`. No analyzer or test step was removed.
- **Phase 3 (#5466):** adds the `wavefront` drawn row and `w1` (nine `wf_gates`
  gates) to every PR and candidate, the offline wavefront bundle and
  `stop-wavefront`; all existing rows and analyzer steps stay.
- **Phase 4 (#5467):** adds `m1` (`wf_gates --only msan`, origins over `--test`,
  every corpus and preamble fixtures) and `t1` (`wf_gates --only tsan`,
  `--wf-pipe`, object equality against `buster-wf-cc`) on candidates/full runs,
  with `sanitizers.c` fatal detector configure/probe/audit, and LSan in `san`.
- **Phase 5 (#5468):** the old ELF-import link campaigns and their override and
  crash-replay proof become the expanded default linker fuzzer campaigns in
  `fl1`, and the Wavefront C17 fuzzer `fw1` and its planted crash/replay proof
  are added in parallel; `fl1` also uses first-parent object reuse where
  eligible. No campaign or proof was dropped.
- **Phase 6 (#5469):** adds native `znver5` `./build/wf_gates` in
  `benchmark-prepare` before benchmarks, the `wavefront` campaign block and
  `c030` (`Benchmark Wavefront throughput`, `wf_bench --pair` over SQLite, Lua
  33-unit, musl 1,336-unit, c-testsuite 220-unit and RAD
  `raddbg_main.c`/`radbin_main.c`/`lnk.c`), the five-binary `build-benchmarks`
  and Zen 5 bundle paths, and `/bench wavefront`. No hosted test was removed.
- Workflow steps that gained `continue-on-error` are only setup/cache/cancel/
  diagnostic steps (listed in `coverage/diffs.txt`), never test, sanitizer,
  policy or analyzer assertions. The policy job's DCO/hook, storage-policy,
  campaign-supervisor, instruction-size, one-return and layout self-tests are
  unchanged and passed on every sampled run.

### Live execution (passing first attempts)

[`execution.sh`](execution.sh) checks every passing first-attempt PR/queue run's
jobs listing; the per-run table is [coverage/execution.tsv](coverage/execution.tsv).

| Check | Baseline PR (110) | Baseline queue (51) | Post-Phase-5/6 PR (5) | Post-Phase-5/6 queue (5) |
| --- | ---: | ---: | ---: | ---: |
| Policy job succeeded | 110 | 51 | 5 | 5 |
| Constrained arenas step succeeded | 0 | 51 (native row) | 5 (vector n1) | 5 (vector n1) |
| Performance readers (in-row old step / standalone job) | 5 in-row (selected) | 51 in-row, 5 per run | 0 (not selected) | 5 standalone (1 per run) |
| Clang Static Analyzer compiler + buster-ld + Wavefront drivers | 110 old compiler-only | 51 old compiler-only | 5 | 5 |
| Wavefront driver compile step succeeded | 110 | 51 | 5 | 5 |
| Wavefront `w1` nine gates + verdict | 0 | 0 | 5 | 5 |
| Wavefront `m1` MSan / `t1` TSan | 0 | 0 | 0 (not on PR) | 5 / 5 |
| `fl1` default + override + crash proof | 0 new / 51 old | 0 new / 51 old | 0 (not on PR) | 5 |
| `fw1` Wavefront fuzzer + proof + fuzz verdict | 0 | 0 | 0 | 5 |
| Sanitizer detector configure + audit | 0 | 51 | 0 | 5 |

- **Inventory headings.** The parallel runner reported every one of the 15
  inventory headings for every configuration of every sampled run:
  [coverage/headings.tsv](coverage/headings.tsv) has zero missing, zero extra
  and zero unexpected repeats across 115 configuration-runs (baseline: 20 queue
  runs × four configurations + 10 PR plain runs; post-Phase-5/6: 5 queue × four
  + 5 PR plain runs). Each has one expected repeated `Check unity fixture
  ownership without rebuilding`: the builder step passes it and the inventory
  runner skips it.
- **Fuzzing.** Sampled post-Phase-5/6 queue logs ([logs/fuzz.tsv](logs/fuzz.tsv))
  show `fl1` running the default 10,000-input campaign and the 100-input
  override campaign, and `fw1` running its 10,000-input Wavefront campaign, all
  at seed 133; the `Prove ... crash preservation and exact-input replay` steps
  also succeeded in `execution.tsv`. Sampled baseline queue logs show the old
  ELF-import 10,000-input campaign and override at seed 133; the pre-#5383 run
  at 00:21 still ran the assembler campaign (included as baseline coverage).
- **Wavefront gates.** The post-Phase-5/6 queue and PR runs all executed
  `Run the wavefront gates`; their `Wavefront gates / Vector row verdict
  (wavefront)` job succeeded. The P6 merge-queue run
  [50488868774](https://github.com/buster14a/buster/actions/runs/50488868774)
  ran all nine gates to `ALL PASS` ([sample](coverage/sample-wavefront-gates.txt)):
  build, self, tile, ctest 220/220, sqlite sys0+cli14, lua 33u×3×5,
  musl 1,336u, RAD 5/5+8/8 and san.
- **Analyzer.** All post-Phase-5/6 PR/queue runs executed the new analysis step
  covering the compiler units plus `buster_ld.c`, `wf_cc.c` and `wf_driver.c`,
  and the separate compile/`nm -u` gate ([sample](coverage/sample-analyzer.txt)).
  Baseline runs executed the old compiler-only analysis step plus the same
  Wavefront driver compile step (before the glibc allowlist gate existed).
- **Native nightly path.** The Phase-6 workflow diff adds the native
  `Run native wavefront gates before benchmarks` step (`./build/wf_gates`) and
  `Benchmark Wavefront throughput` (`c030`, `wf_bench`) in
  `benchmark-blocks`; the campaign inventory and build/bundle code were checked,
  and the local fixtures for `build-benchmarks`, `bench-run`, `measurement-bundle`
  and `bench-request` pass (12 s build-benchmarks evidence fixture; 72 + 4
  bench-run checks; 128 measurement-bundle checks; 369 bench-request checks).
  Because Phase 6 merged at 12:48 UTC, after that day's 02:00–08:00
  Europe/Madrid nightly window closed, no post-Phase-6 9700X nightly run exists
  at the 13:30 UTC cutoff. Three post-cutoff verification attempts exposed and
  fixed prerequisites: [50494019583](https://github.com/buster14a/buster/actions/runs/50494019583)
  stopped in the 100,000-input `fw1` campaign on a UBSan signed integer overflow
  at `c_wavefront_pp.c:384`
  ([#5527](https://github.com/buster14a/buster/issues/5527), fixed by
  [#5528](https://github.com/buster14a/buster/pull/5528), including the
  follow-up lookup-order review);
  [50497898992](https://github.com/buster14a/buster/actions/runs/50497898992)
  reached `benchmark-prepare` but the workflow had no staged Wavefront corpora
  ([#5532](https://github.com/buster14a/buster/pull/5532)); and
  [50501094187](https://github.com/buster14a/buster/actions/runs/50501094187)
  reached `wf_gates` but `wf_driver --test` collided with a stale
  `/tmp/wf_test_unit.c` ([#5534](https://github.com/buster14a/buster/pull/5534)).
  All three findings are outside the PR/queue cohorts. **Post-cutoff hardware
  verification:** full dispatch
  [50504747375](https://github.com/buster14a/buster/actions/runs/50504747375)
  on main `7794e6a89` succeeded end to end (created 15:26:00Z, updated
  15:45:51Z). `Prepare native campaign on Benchpress (Ryzen 7 9700X)`
  (job [155838951860](https://github.com/buster14a/buster/actions/runs/50504747375/job/155838951860))
  passed native vector correctness and ran
  `./build/wf_gates --inputs "$BUSTER_CAMPAIGN_DIRECTORY/wavefront-inputs"` to
  **ALL PASS** in 20.31 s: build 7.78 s, self 3.22 s, tile 0.19 s, ctest
  220/220 0.35 s, sqlite sys0+cli14 1.30 s, lua 33u×3 link orders×5 scripts
  1.79 s, musl 1,336u 0.11 s, RAD 5/5+8/8 4.39 s and san 1.17 s, on host
  `9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-5de23515e945f0a3`.
  `Native measurement block (wavefront)`
  (job [155839431756](https://github.com/buster14a/buster/actions/runs/50504747375/job/155839431756))
  ran `Benchmark Wavefront throughput` (`c030`) in 19 s; its unpaired medians
  were sqlite3 8.637 ms (1.101 GB/s), lua33 7.756 ms, musl1336 24.422 ms,
  ctest220 2.294 ms, raddbg 32.137 ms, radbin 8.923 ms and lnk 11.406 ms
  ([sample log](coverage/native-wavefront-50504747375.txt)). The
  `Native tests and benchmarks on Benchpress (Ryzen 7 9700X)` aggregate and
  `Integration qualification` passed; these native runs are verification of
  the Phase-6 path after the cutoff, not part of the before/after cohorts.

## ci-timings receipts

[`ci-timings/`](ci-timings/) holds bounded `timings-worker` receipts (the
collector `ci-timings.yml` runs; the old `timings.sh` name is now the C
implementation `tools/ci/timings-worker.c`):

| Receipt | Window | Runs | API requests |
| --- | --- | ---: | ---: |
| [`baseline-local`](ci-timings/baseline-local/) | 2026-12-18T00:00:00Z..19:44:58Z | 181 (latest 100 PR, all 52 queue, 17 dispatch, 11 build, 1 prepare) | 295 |
| [`after-local`](ci-timings/after-local/) | 2026-12-19T11:12:58Z..13:30:00Z | 11 (7 PR, 4 queue) | 24 |

Both receipts use the actual Actions API snapshot and keep `collection.json`,
`requests.tsv`, `notes.tsv`, `run-links.tsv` and `summary.md`. The baseline
collection completed with 295 requests; its accounting report was regenerated
by replaying those saved responses after fixing the `split_at` omission in
`tools/ci/timings-worker.c` (the original code turned `all` into an empty
"after" cohort and `timings --accounting` rejected it as invalid). The fix and
its new `tests/ci/timings.c` no-split fixture are in PR #5526.

The receipts retain all outcomes (including cancelled/failed runs and phase
branches), so they are not the passing-first-attempt cohorts above. Their
completion-proxy p50s are baseline queue 277.5 s vs after 274.5 s, baseline PR
211.5 s vs after 247.0 s; runner-minutes per sampled head SHA are baseline queue
55.4 vs after 29.6, and baseline PR 12.9 vs after 9.7 (the 100-run PR cap
includes earlier documents-only/phase runs). The full per-job timing report is
in each receipt's `summary.md`.

## Reproduce

The scripts are self-contained and use only `gh`, `jq`, `git`, `awk`, `xz` and
`clang`. From a checkout of `buster` with history back to 2026-12-17:

```sh
B=/path/to/buster
R=/tmp/ci-redesign-wavefront
raw=$R/raw
# Raw API capture: all 9700x.yml runs from Dec 18 00:00 to the cutoff; skip existing files.
bash collect.sh "$raw" 9700x.yml '' 2026-12-18T00:00:00Z..2026-12-19T14:00:00Z all
bash classify.sh "$raw" "$B" > phases.tsv
bash normalize.sh "$raw" . phases.tsv
# logs: choose the sampled runs listed in runlogs-list.tsv (or omit it and adapt the list)
bash runlogs.sh runlogs-list.tsv logs
bash coverage.sh logs/headings.tsv runs.tsv "$B" > coverage/headings.tsv
bash execution.sh "$raw" runs.tsv > coverage/execution.tsv
bash audit-diffs.sh "$B" > coverage/diffs.txt
bash summarize.sh . > summary.md
cp -a "$raw/../ci-timings" . 2>/dev/null || true
```

The two `ci-timings` receipts were captured with:

```sh
GITHUB_REPOSITORY=buster14a/buster \
CI_TIMINGS_SINCE=2026-12-18T00:00:00Z CI_TIMINGS_UNTIL=2026-12-18T19:44:58Z \
CI_TIMINGS_RUN_LIMIT=100 CI_TIMINGS_LOG_LIMIT=0 \
CI_TIMINGS_MAX_REQUESTS=10000 CI_TIMINGS_MAX_SECONDS=1800 \
CI_TIMINGS_WORKFLOWS='9700x.yml build.yml prepare-hosted-tools.yml' \
tools/ci/timings-worker baseline-local

GITHUB_REPOSITORY=buster14a/buster \
CI_TIMINGS_SINCE=2026-12-19T11:12:58Z CI_TIMINGS_UNTIL=2026-12-19T13:30:00Z \
CI_TIMINGS_RUN_LIMIT=100 CI_TIMINGS_LOG_LIMIT=0 \
CI_TIMINGS_MAX_REQUESTS=10000 CI_TIMINGS_MAX_SECONDS=1800 \
CI_TIMINGS_WORKFLOWS='9700x.yml build.yml prepare-hosted-tools.yml' \
tools/ci/timings-worker after-local
```

The baseline `summary.md` was replayed from the collected responses after the
no-split fix; replay makes no network calls.

## Files

- [summary.md](summary.md): every generated table, including all intermediate
  phases and the sanitizing/fuzzing/analyzer execution counts.
- [runs.tsv](runs.tsv): per-run accounting for every collected `9700x.yml` run;
  [phases.tsv](phases.tsv): phase and classification method per run.
- [jobs.tsv.xz](jobs.tsv.xz), [artifacts.tsv.xz](artifacts.tsv.xz): every job and
  every currently listed artifact of the runs.
- [logs/](logs/): upload lines, builders, fuzz campaign lines, headings and
  warnings from the sampled run logs; [coverage/](coverage/): diffs, heading and
  execution audits plus the P6 sample excerpts and the native post-cutoff
  hardware sample.
- [ci-timings/](ci-timings/): the two `timings-worker` receipts.
- Scripts: [collect.sh](collect.sh), [classify.sh](classify.sh),
  [normalize.sh](normalize.sh), [runlogs.sh](runlogs.sh),
  [execution.sh](execution.sh), [coverage.sh](coverage.sh),
  [audit-diffs.sh](audit-diffs.sh), [summarize.sh](summarize.sh).

---
Agent session: ses_d71a5a21bffe8PGea9PD1ii2E8 (OpenCode session ID; no share URL is exposed)
Model: opencode-go / deepseek-v4.1-flash

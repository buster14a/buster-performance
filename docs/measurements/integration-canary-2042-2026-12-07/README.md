# Native integration-canary calibration on the 9700X (#2042)

This record is the native evidence of [#2042](https://github.com/buster14a/buster/issues/2042): a frozen experiment of
three sentinels run whole, one `exclusive.sh` acquisition per trial, on Benchpress (Ryzen 7 9700X), replayed off-host by
`paired canary` ([reader guide](https://github.com/buster14a/buster/blob/main/docs/performance/integration-canary.md)).
The experiment's policy is `disabled`: nothing here gates a merge, requests a host from CI or changes the nightly.

## Result

**Decision: informational only** ([the reader guide's
decision](https://github.com/buster14a/buster/blob/main/docs/performance/integration-canary.md#decision)). All 251
frozen slots ran once, in schedule order, between 10:28:08 and 15:12:05 UTC on 7 December 2026, each a whole suite in
one hold, with no retest. The reader accepted every trial's evidence: no capture was contaminated, no trial exceeded its
90 s measurement or 150 s lease budget, and calibration is complete. It finds **no false alert in 100 A/A trials** and
detects **every 3% slowdown of the generated-runtime sentinel**, but **the statistical targets are not met**: four A/A
trials were inconclusive, and the compile sentinels missed five of their hundred slowdowns, so their detection bounds
(81.79%, 84.72%) fall below the 90% target. The candidate (`main` at #4362 against #4360) is acceptable: −0.03% [−0.55,
+0.48] for `sqlite-object`, −0.20% [−0.76, +0.37] for `lua-unit-object` and +0.04% [−0.18, +0.25] for `lua-arithmetic`.
The reader's overall verdict is therefore `inconclusive`.

### Calibration

From `replay/tables.md` (`paired canary`'s `report.json`, its `summary.tsv` and `scripts/power.jq`). Effects and lower
bounds are on the ratio scale the reader judges; half-widths in log-ratio percent. A slowdown trial's other sentinels
compare `main` with itself (`slowdown-other`). The last table shifts each sentinel's 200 unchanged comparisons (its 100
A/A trials and the 100 slowdowns of the other sentinels) by a hypothetical proportional effect, to show which effects
it would flag or pass.

| Trials | Planned | Valid | Acceptable | Regression | Inconclusive | Invalid or missing | Rate | Bound (one-sided, 1.25% tail) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A/A (false alerts) | 100 | 100 | 96 | 0 | 4 | 0 | 0% | ≤ 4.29% |
| 3% slowdown of `sqlite-object` (detections) | 50 | 50 | 0 | 47 | 3 | 0 | 94% | ≥ 81.79% |
| 3% slowdown of `lua-unit-object` (detections) | 50 | 50 | 0 | 48 | 2 | 0 | 96% | ≥ 84.72% |
| 3% slowdown of `lua-arithmetic` (detections) | 50 | 50 | 0 | 50 | 0 | 0 | 100% | ≥ 91.61% |

Reader: verdict `inconclusive`, candidate `acceptable`, calibration complete true, statistical targets met false, scope
complete true, costs complete true; decision `informational_only`.

| Sentinel | Role | Comparisons | Verdicts | Effect, median [min, max] | Half-width, median (max) | Lowest lower bound | Control reach, max |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `lua-arithmetic` | aa | 100 | pass=100 | -0.03% [-0.39, +0.34] | 0.44% (1.07) | -1.44% | 1.30% |
| `lua-arithmetic` | candidate | 1 | pass=1 | +0.04% [+0.04, +0.04] | 0.21% (0.21) | -0.18% | 0.33% |
| `lua-arithmetic` | slowdown-other | 100 | pass=100 | -0.01% [-0.40, +0.23] | 0.44% (0.78) | -0.96% | 0.93% |
| `lua-arithmetic` | slowdown-target | 50 | regression=50 | +2.92% [+2.69, +3.19] | 0.40% (0.67) | +2.04% | 0.82% |
| `lua-unit-object` | aa | 100 | inconclusive=3,pass=97 | +0.12% [-0.44, +0.33] | 0.77% (1.27) | -1.33% | 1.83% |
| `lua-unit-object` | candidate | 1 | pass=1 | -0.20% [-0.20, -0.20] | 0.57% (0.57) | -0.76% | 0.73% |
| `lua-unit-object` | slowdown-other | 100 | pass=100 | +0.11% [-0.26, +0.35] | 0.77% (1.20) | -1.30% | 1.33% |
| `lua-unit-object` | slowdown-target | 50 | inconclusive=2,regression=48 | +2.94% [+2.46, +3.19] | 0.79% (1.11) | +1.34% | 1.73% |
| `sqlite-object` | aa | 100 | inconclusive=1,pass=99 | -0.04% [-0.27, +0.39] | 0.44% (1.57) | -1.24% | 1.30% |
| `sqlite-object` | candidate | 1 | pass=1 | -0.03% [-0.03, -0.03] | 0.52% (0.52) | -0.55% | 0.43% |
| `sqlite-object` | slowdown-other | 100 | inconclusive=1,pass=99 | -0.04% [-0.51, +0.29] | 0.44% (1.02) | -1.25% | 1.60% |
| `sqlite-object` | slowdown-target | 50 | inconclusive=3,regression=47 | +3.06% [+2.67, +3.37] | 0.48% (1.18) | +1.63% | 2.73% |

| Sentinel | Unchanged comparisons | Effect detected in 50% / 90% / all | Largest effect passing in 90% / 50% |
| --- | --- | --- | --- |
| `lua-arithmetic` | 200 | 1.97% / 2.21% / 2.98% | 0.83% / 1.09% |
| `lua-unit-object` | 200 | 2.16% / 2.42% / 2.87% | 0.25% / 0.61% |
| `sqlite-object` | 200 | 1.99% / 2.25% / 2.78% | 0.78% / 1.07% |

### Huge pages ran out for an hour

Every inconclusive A/A trial and every missed slowdown fell in one stretch. From trial 159 (13:26 UTC) to trial 219
(14:26 UTC) the host could not give the sentinels' processes their transparent huge pages: each trial asks for about
17,700, and in these 61 trials more than a tenth of them, usually about 70%, fell back to small pages (`replay/thp.tsv`,
from `/proc/vmstat` around each hold). Other sessions' files held about 15 GB of `/dev/shm`, swap was full, and the
Normal zone had two free 2 MB blocks at 13:55 UTC (`host-memory.txt`). The fallback moved `sqlite-object`'s capture from
a median 9.01 s to 9.34 s and `lua-unit-object`'s from 11.50 s to 11.35 s, and it widened the compile sentinels'
intervals and controls. From trial 220 the huge pages were back. Split after the fact (`replay/regimes.tsv`, not a
frozen analysis):

| Regime | Trials | A/A inconclusive | Slowdowns detected (SQLite, `lparser.c`, Lua runtime) |
| --- | --- | --- | --- |
| huge pages (fallback under a tenth) | 190 | 0 of 76 | 35/35, 37/37, 41/41 |
| fallback (trials 159–219) | 61 | 4 of 24 (`lua-unit-object` 3, `sqlite-object` 1) | 12/15, 11/13, 9/9 |

The huge-page trials alone would still not meet the targets at their size (0/76 bounds the false-alert rate at
≤ 5.60%; 35/35 bounds detection at ≥ 88.23%), and choosing them afterwards is not part of the frozen experiment. The
split says what a mandatory canary on this host would meet: a verdict that depends on what other sessions left in
memory, which the trial neither controls nor rejects as contamination.

### Cost and queue impact

From `replay/impact.txt`, `replay/waiters.tsv` and `ci-queue/`:

| Per trial | Median | p90 | Max | Total over 251 |
| --- | --- | --- | --- | --- |
| Lock hold (lease) | 37.21 s | 37.78 s | 45.43 s | 2 h 36 min |
| Measurement, first capture to last | 35.20 s | 35.46 s | 35.72 s | 2 h 27 min |
| `sqlite-object` capture | 9.04 s | 9.36 s | 9.52 s | |
| `lua-unit-object` capture | 11.48 s | 11.58 s | 11.77 s | |
| `lua-arithmetic` capture | 11.27 s | 11.38 s | 11.42 s | |
| Wait for the lock | 0.01 s | 24.56 s | 124.24 s | 44 min |

Each capture began after a 1 s quiet-second check (2 s in five `sqlite-object` captures); no capture met 0.25 busy CPUs
elsewhere (the most was 0.17). The campaign held the lock for 55% of its 4 h 44 min with 20 s between trials. Other
sessions waited behind it: 116 of the 251 holds had someone waiting at release, 125 waiters in all from 99 distinct
commands (builds, benchmarks, other studies), each delayed about 32 s (median 36 s, 67 min in total); 60 holds started
with someone already waiting. No CI job waited: neither buster's nor buster-performance's workflows ran a job on the
9700X during the campaign (`ci-queue/`), and no runner process was among the lock's waiters at any trial's start or
release.

A whole suite needs about 37 s of exclusive host. At the 24 integration candidates an hour of the hosted burst in the
reader guide, a per-candidate canary would hold the host for about 25% of each hour before any retry, calibration or
nightly work, and the calibration itself (251 holds) took most of an afternoon.

### What changed off-host after the campaign

The measurement harness (`scripts/trial.sh`, `scripts/campaign.sh`, `frozen/suite.sh`, hashed into the frozen
identity) ran unchanged. The replay scripts were revised before this replay, without touching any capture:
`registry.sh` writes one attempt a line (the registry outgrew a command line at 180 attempts), `summarize.jq` reports
effects on the ratio scale, and `tables.sh`, `power.jq`, `impact.sh`, `waiters.sh`, `thp.sh` and `regimes.sh` are new.

## The suite

Every trial runs the three sentinels in this order, each in its own `time-runs` capture on CPU 2 (its SMT sibling
offline), with each sentinel's distinct executables output-checked first. A trial compares a head with `main` and an
unchanged `main-again` control over eight relative layouts:

| Sentinel | Category | Work | Layouts | Copies | Warmups, rounds | One run | Capture |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `sqlite-object` | compile throughput | `--lanes 1 -c sqlite3.c` (the corpus's SQLite amalgamation, `-march=znver5`, tape path) | 8 checker placements (0, 16, 32, 48, 2048, 2064, 2080, 2096 bytes) | 2 | 1, 11 | 14.1 ms | about 9 s |
| `lua-unit-object` | compile latency | `--tier1 --lanes 1 -c lparser.c` (Lua 5.4.8) | the same 8 placements | 2 | 1, 15 | 13.7 ms | about 11 s |
| `lua-arithmetic` | generated runtime | Lua 5.4.8 built by the compiler under test, running [arithmetic.lua](inputs/arithmetic.lua) | 8 link orders of Lua's 33 objects | 4 | 1, 3 | 29 ms | about 11 s |

The wall time of each run is the primary metric with a 1.5% budget (from the pilots, below); user time is diagnostic.
With three primaries and two references the reader's Student interval has `t = 3.636` (7 degrees of freedom), so an
A/A pass, or a 3% slowdown's regression, needs a half-width under about 1.5%: the eight layouts' paired log ratios
must have a standard deviation under about 1.17%.

The trial (`scripts/trial.sh`, frozen as part of the harness identity):

- measures with `BUSTER_EXIT_HELPER=0`, under `taskset -c 2`, from each input's directory with relative input names;
- keeps checks, copies and observations in `/dev/shm` until the capture ends, and runs `sync` before it;
- waits up to 15 s before each capture for one second in which the other CPUs averaged under 0.25 busy CPUs
  (the settle step), then measures the other CPUs' load over the capture: 0.25 busy CPUs or more contaminates
  the trial;
- records the lock's waiters when it takes and releases the lock (`waiters-before`, `waiters-after`), the load,
  the busiest processes and `/proc/vmstat`'s compaction counters.

`scripts/campaign.sh` runs the frozen schedule (100 A/A trials, 50 slowdowns of each sentinel and the candidate,
shuffled once with seed 2042): one `exclusive.sh` acquisition per trial with a 140 s timeout inside the 150 s lease
budget, 20 s between trials, none between 03:00 and 06:00 UTC (the nightly window), no retest of an attempted slot.

## What was compared

| Side | Source | Tree | What it is |
| --- | --- | --- | --- |
| base | `416ec6ff183833f5f9071e668ed7f974cbc7e3b7` | `f523f9ad3e4ac3ee4e10a0a7fc6aa5fb5a0ae951` | `main` at the merge of #4360 |
| candidate | `21d11ac55a639571877a5bf275bd033287c77dd4` | `1ec38438590ae55b8f8ab5daead24c5116f895b5` | `main` at the merge of #4362 (assembler layout passes), the integration after base |
| slowdown | `6151831e7fbf9d91ac094caaea841a2082269926` | `444b0b94245a1237f3d7080c02c0cd7e625ea5b4` | base plus [slowdown.diff](slowdown.diff): the compiler spins at exit for 3% of the time `main` ran; never merged |

The degraded Lua programs link [canary_exit.c](frozen/canary_exit.c) last with a scale of 1,030,000 millionths; the
base's and candidate's link the same object with 1,000,000 (no spin). Programs of one link order differ in those two
bytes alone (`preparation/records/relink-differences.tsv`). The candidate compiler generates Lua's objects byte for
byte as the base does, so the candidate's Lua programs are the base's: the generated-runtime candidate comparison is an
A/A of identical files.

## Preparation

Off-host (a cloud x86-64 host, never the 9700X), `scripts/prepare.sh` built every side's eight unbaked znver5
placements with CI's pinned toolchain (`preparation/records/toolchain.txt`: clang 23.1.4, ld.bfd 2.42 for the Lua
links), compiled Lua's objects with each side's portable build, linked the eight orders, and recorded the expected
products: SQLite's object (`ab6ecedb…`, the same for every side), `lparser.o` (`556c5bee…`) and the program's output
(`0578296a…`, the clang `-O0` oracle's). `scripts/relink.sh` relinked the Lua programs after pilot 3 (below).
`bundle-SIDE.sha256` lists every bundled file; the binaries themselves are not kept here.

The first host preparation (`host-preparation-1`) failed 147 product checks, which showed that an object records its
source path as given (its `STT_FILE` symbol) and that `--lane-cpus` takes the driver off its tape path, to another
object: every compile now names its input relatively from the input's directory, as the off-host preparation did, and is
pinned by affinity alone. On Benchpress, `scripts/unpack.sh` checked each source tree's Git tree,
`scripts/host-prepare.sh` baked each placement (`host-preparation/baked.tsv`), ran every executable the trials time once
against the expected digests (0 failures in `host-preparation/products.tsv`) and recompiled Lua's objects with each
side's baked compiler byte for byte; the SQLite objects were linked with the portfolio's query probe
([sqlite-query.c](../compiler-portfolio-2038/v1/sqlite-query.c)) and passed.
`scripts/host-relink.sh` checked the relinked programs the same way. `scripts/freeze.sh` then wrote the plans, the
identities and `frozen/experiment.json` before the first calibration trial.

## Pilots

Four short pilots, outside the frozen experiment and under their own lease prefixes, shaped the suite. They are kept
under `pilots/` with their replays. Their effects and bounds below are mean log ratios in percent, as their
`summary.tsv` gives them; the campaign's tables use the ratio scale the reader judges (`exp(x) − 1`), which reads a
3% log ratio as 3.05%.

- **Pilot 1** (`pilots/pilot1`, six trials, the first recipe: `lstring.c` as the compile-latency unit, the exit
  helper on, one copy of each executable, output checks written to the host's btrfs): every comparison was
  inconclusive. The noise probes beside it (`pilots/noise1`, `pilots/noise2`) found the cause in the compiler's exit
  helper (#2873): its huge-page collapse of the executable's pages stalls short compiles in direct compaction on this
  host (THP `always`, fragmented memory), giving the 5 ms unit a p90 3.6 times its median and 771 compaction stalls in
  3.5 s; with `BUSTER_EXIT_HELPER=0` the p90 was 1.03 times the median. The suite measures without the helper since.
- **Pilot 2** (`pilots/pilot2`, three trials, the helper off, two copies, `/dev/shm`): SQLite's A/A trials passed
  (half-widths 0.55% and 0.62%) and its slowdown read +3.10% [2.74, 3.46], a regression; Lua's runtime A/A trials
  passed; `lstring.c` stayed inconclusive (half-widths up to 2.4%). The noise probe `pilots/noise3` compared units:
  `lstring.c` (5 ms) ±1.17%, `ltable.c` (9 ms) ±0.60%, `lparser.c` (13 ms) ±0.38% on the A/A control, so
  `lparser.c` became the compile-latency unit.
- **Pilot 3** (`pilots/pilot3`, five trials, the final compilers): the compile slowdowns read +2.74% [2.19, 3.29]
  (`lparser.c`) and +2.93% on average over SQLite's layouts. Three problems remained. Linking the exit spin into the
  slowdown's Lua programs alone moved their code and data, so the runtime slowdown measured +0.6% to +4.8% across the
  eight link orders ([2, 4] percent half-width, lower bound 1.07%): `scripts/relink.sh` now links the same object into
  every side's programs with a data-only scale. Single copies of an executable lay where they ran up to 2.7% slower
  (the compiler) or 2.5% faster (Lua) than their siblings; the Lua programs (337 KB) now have four copies, the
  89 MB compilers keep two, which already put 4.3 GB in `/dev/shm` a capture on a host with 8 GB free. Two trials'
  first captures, right after another holder released the lock, met 0.43 and 0.46 busy CPUs of btrfs compression and
  dm-crypt writeback and were contaminated: the trial now waits up to 15 s for a quiet second before each capture.
- **Pilot 4** (`pilots/pilot4`, three trials, the final recipe at a 1% budget, after `scripts/host-relink.sh` checked
  the relinked programs on the 9700X): every slowdown was detected, Lua's runtime at +2.94% [2.46, 3.42] (its layouts
  now agree within ±0.6%) and SQLite at +2.81% [2.17, 3.46]. The A/A trial's compiler sentinels were inconclusive:
  `main-again` against `main` alone reached 1.01% and 1.11%, and a slowdown trial's unaffected `lparser.c` reached
  1.25%. Across pilots 3 and 4, three of nine compiler A/A comparisons crossed 1% while the 3% slowdowns' lower
  bounds were 2.17% or more, so the frozen experiment takes a **1.5% practical budget**: the suite is evaluated as a
  guard against regressions of 3%, not 1%. Each of pilot 4's holds had two or three sessions queued behind it.

## Limits

An acceptable trial says only that these three workloads, on one CPU of this host, did not slow by the budget. The
record does not establish more:

- **A guard against 3%, not 1%.** The budget is 1.5%, chosen from the pilots before the freeze. Only the declared 3%
  slowdowns were calibrated by experiment. From the unchanged comparisons, assuming an effect only shifts the log
  ratio, an effect is flagged in 90% of trials from about 2.2% (`sqlite-object`, `lua-arithmetic`) or 2.4%
  (`lua-unit-object`), passes in 90% of them only below 0.8% (0.25% for `lua-unit-object`, whose unchanged
  comparisons sit at +0.12%), and in between mostly reads inconclusive.
- **One CPU, three workloads.** Every capture runs one process on CPU 2 with `--lanes 1`: multicore and lane scaling,
  many-unit builds, linking, debug information, unwind tables, preprocessing large header sets, other tiers and other
  generated programs are not covered. Lua's runtime here is one interpreter loop over integer and floating-point
  arithmetic.
- **No exit helper.** Trials set `BUSTER_EXIT_HELPER=0`, so neither the helper's cost nor its benefit is measured.
- **Proportional exit spins.** A slowdown adds 3% of the process's own time at its exit and moves nothing else. A real
  change also moves code and data, and layout alone moved the pilot's Lua programs by −2.4% to +1.9% across link
  orders.
- **The generated-runtime candidate comparison is an A/A.** The candidate compiler generates Lua's objects byte for byte
  as the base does, so its Lua programs are the base's.
- **Assumed independence.** The rate bounds assume independent, identically distributed trials; the huge-page stretch
  shows they were not. The slots were shuffled once and run in order through one afternoon, between other sessions'
  holds; the settle step and the contamination check cover each capture's own CPU load, not the memory, page-cache or
  thermal state the host's other tenants leave.
- **This identity alone.** The calibration binds this base, candidate, toolchain, kernel, microcode, host and harness;
  another identity needs a new experiment.

## Reproducing the replay

From a checkout of `buster14a/buster` at the commit named in `replay/buster-revision.txt`:

```sh
bash tools/performance/build.sh
bash RECORD/scripts/replay.sh RECORD . /tmp/canary-replay
```

`replay.sh` copies `frozen/` and `attempts/`, decompresses the observations, builds `campaign.json` with
`scripts/registry.sh` and writes `report.json` (kept here as `report.json.xz`, with its SHA-256), `summary.tsv`,
`tables.md`, `impact.txt`, `waiters.tsv`, `thp.tsv` and `regimes.tsv`; they match `replay/` byte for byte. `paired` came
from `tools/performance/build.sh` with clang 23.1.8.

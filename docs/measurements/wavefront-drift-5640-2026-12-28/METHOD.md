# Replaying the fixed-anchor study

Run the following from this directory in a **full clone of buster-performance**. The C17 programs
only read archives and synthetic fixtures. They do not invoke a benchmark, the Wavefront compiler,
a timing harness, a queue or a network service.

```sh
make -s check
```

GNU Make, Bash, GNU tar with xz/gzip, Git, coreutils, Clang and libc/libm on Linux suffice.
`make -s replay` writes the tables under ignored `build/`. `check` also exercises the fixtures and
compares the output byte for byte with [tables/](tables/). Use `make -sB check` to force extraction
and rebuilding. Allow about 120 MB of temporary space for the restored samples. Run repository
size checks in a clean checkout, since the local script includes ignored files in directory totals.
A shallow or filtered checkout needs the historical Git objects locally before
going offline. A regular unfiltered clone of this repository including main's history contains them.
For a shallow unfiltered clone, `git fetch --unshallow origin main` is sufficient. No buster
checkout is required to replay the frozen commit order.

Additional checks used here were

```sh
make -sB check CC=gcc
make -sB check CC=clang CFLAGS='-std=c17 -O1 -g -Werror -pedantic -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer'
```

[tests.c](tests.c) exercises both raw formats, separate predecessor states, ignored first launches
and warmups, 13/25/31 rounds, retries, slow copies, a changing tail, lost or duplicated samples,
arm/slot/copy/receipt corruption, invalid shortening, changed input, duplicate nominal pads, invalid
stage counts and sums, the strict boundary, disagreement, repeat builds, transient and sustained drift,
and a one-corpus loss hidden by a sum. The null simulation has an independent recurrence check.
Duplicate pad labels are detectable. Stationary machine code behind distinct labels remains unknown.

## Scope and provenance

- Freeze [buster-performance 41acd1e670](https://github.com/buster14a/buster-performance/commit/41acd1e6701336642fb6cdc014b2a648ed1e2474)
  and [buster 1c4e6c05d](https://github.com/buster14a/buster/commit/1c4e6c05de1031a2c9f0b822fff075fa416a6d90).
  [main.tsv](main.tsv) supplies full SHAs and merged PRs in first-parent order. Look up the
  nine-character prefixes here. Order within one revision has no chronological meaning.
- [PLAN.md](PLAN.md) records selection, including the later two-corpus cross-check.
  [inputs.sha256](inputs.sha256) covers the lists, selected source files and restored raw samples.
  The [Makefile](Makefile) uses archived blob IDs or the original commit's raw tree from each owning
  `ARCHIVED.tsv`. Extraction stays under `build/`. A missing object, input hash mismatch or unrecognized
  sample stops the replay. The hash list identifies these archived files, without authenticating what
  happened on the original host.
- To audit the 55-point explanation in a buster history, compare the following counts. The
  first-parent PR for a multi-merge interval identifies its **end**. No cost is assigned by interpolation.

```sh
git rev-list --first-parent --count 611c174..f6e6788
git rev-list --first-parent --count 611c174..f6e6788 -- 'src/buster/compiler/c_wavefront*' tools/wavefront/wf_driver.c
```

### Sweep inventory

At the performance pin, search `docs/measurements/*-2026-12-2*` for the first lines below, including
files named `*.manifest`. Keep the exact `wavefront-inputs` digest in the plan. Key each file by the
first 16 hex digits of its SHA-256, then order by base index. Lists are frozen with explicit paths.

```sh
rg -l '^sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk - [a-f0-9]{40} ' *-2026-12-2*
rg -l '^sqlite3,shell - [a-f0-9]{40} ' *-2026-12-2*
```

| List | Manifest accounting | Original cells | 13–23 rounds | Retried cells with raw files |
|---|---|---:|---:|---:|
| [Eight](sweeps.tsv) | 35 found, four other input digests, 31 selected, 30 raw | 1,920 | 810 | 21 |
| [Two](pairs.tsv) | 38 found, two other digests, one side-branch base, 35 raw including the plant | 560 | 79 | 11 |

- [Panel](tables/panel.tsv) and [pair panel](tables/pair_panel.tsv) give revisions, harness hashes,
  shortened counts, retry coverage and status. `complete` means receipt coverage only.
  [Original cells](tables/cells.tsv) and [pair cells](tables/pair_cells.tsv) give main copy medians,
  after-other means, slowest/fastest spread and the head/base and retry ratios.
- The eight-corpus exclusions are two Jolt and two #5717 manifests.
  [#6504](../wavefront-6504-hot-cold-l1i-diet-2026-12-27/README.md#L37) explicitly lost the C raw
  files of `733a1fc9e981ec0e`. An independent `afae25a2c` sweep survives.
  [#6202](../wavefront-types-6202-2026-12-24/README.md#L14-L17) stopped retries for the superseded
  `c92ee8efab4e951d`. All 64 originals survive there. The 21 triggered retries without receipts
  say `stopped`. None are filled from other cells. The two-corpus exclusions are #6521, #6555
  and the non-first-parent `8860868f1` from #6094.
- The two-corpus plant `cf970ba8dab242c6` is held out of the trajectory. Its seven shell retries
  explain why using the published conditional replacements gives about +1.12% versus the initial
  +1.096%. Its head was a local build. The separate `010fbb96b` trial for these two units uses
  the same base programs as the eight-corpus trial, a different harness hash and a different pack.
  A head may be an experimental or superseded build. No head enters the base time estimate.

### December 22

[legacy.tsv](tables/legacy.tsv) contains 29 cells. `hdr1` and `hdr2` are the two
[header-cache sets](../wavefront-5825-remove-hdr-cache-2026-12-22/) at the default link layout
(the `base` executable). `enum` is the [enum trial](../wavefront-file-scope-ledger-2026-12-22/enum-ab-9700x/)
at 0, 48 and 1040. The header README spells main `c03ccb01`. The actual first-parent revision is
`c03ccb09c84aceaa3ea5f724cae41b9f562ce1c4`. The header
[binary list](../wavefront-5825-remove-hdr-cache-2026-12-22/binaries.sha256) and the enum
[queue receipt](../wavefront-file-scope-ledger-2026-12-22/enum-ab-9700x/queue.log#L5) agree on the
full default binary digest `f5c688ed…a452c6`. The replay checks this join explicitly.

Use only p0 to show the range across old captures. The enum SQLite p1040 copies alone differ by
4.96%. Old two-arm files lack a sweep manifest and the later input digest. Paths, flags such as
`-w` and `-O0`, output and header policies require separate checks. The [#5861 first build](../wavefront-fn-align-5861-2026-12-22/first-build/)
has only one copy per arm. Its default SQLite 8.639 ms, Lua 7.712 ms and musl 25.500 ms are
useful context but supply no four-copy control. No interpolation bridges the 130 merges from the
proposed anchor to the first full sweep.

## Estimator

[samples.h](samples.h) validates first launches, round-zero warmup and the complete ordered
round/slot/label/copy/predecessor sequence. Four-arm cells use main, head, head-again, main-again
with two fresh copies each, each launched twice. Require the exact final sweep and cell receipt
including rounds and copies. Retries have four copies per slot. The two-arm legacy files instead
have four copies and fixed corpus-specific lengths. Keep medians in ns separately for after-self
and after-other. Short initial cells must also satisfy the archived stop inequality. For n sorted
values the eventual 25-round median lies between one-based ranks n−12 and 13. Bound head/base
with opposite extremes, require upper <1.0075 and each bound within 0.005 of the current ratio.

[cold.c](cold.c) takes the arithmetic mean of four base after-self copy medians per pad. The two
slot estimates use two copies each. Average logs over the eight nominal pads 0, 528, …, 3696
and equally over sweeps at a base. Report `100 × expm1(log_current − log_start)` per corpus.
`step_pct` instead uses the previous observed base. Recalculate both endpoints for every sensitivity
check. `trim_pct` drops one slowest median per cell. `first13_pct` uses rounds 1–13. The omit
range deletes the same nominal pad on both sides. A batch time is the cost of the whole batch.

Compare each main slot with its own start. Both log differences must exceed `log(1.01)`
(with 10⁻¹² roundoff allowance) on the same corpus. A miss clears the streak. Matching all eight
base compiler hashes at the prior observation prevents another confirmation. `persistent` marks
new distinct observations with a streak of at least two. The 24 simulated looks treat each new
draw as distinct. Actual duplicates provide fewer chances.

**Limits.** Inputs share a manifest digest within a panel. Builds include 17 different harness
hashes in the eight-corpus list, the driver rename, changing flags, GNU ld and LLD layouts,
and adaptive stops. Nominal pads do not establish matched symbol addresses, page offsets or
independent placements. For example, [the #6472-era record](../wavefront-skip-carries-2026-12-26/README.md#L54)
documents absorbed padding. These archives cannot establish both arm orders, matched sibling load,
object validation and controlled session conditions throughout. The two main slots share a session.
No simultaneous interval or per-merge verdict follows from those repeats. Hosted correctness,
generated-program runtime, size and stack remain separate.

## Calibration model

[controls.tsv](tables/controls.tsv) gives every same-revision or identical-base comparison.
A same-revision rebuild with different hashes never supplies a null. [pair_controls.tsv](tables/pair_controls.tsv)
is entirely held out. `identical_ABBA` and `delay_ABBA` compare head to base within one sweep,
including head/main and head-again/main-again. Other rows compare the two recorded bases.

- `split` uses all 30 eight-corpus sweeps. Per main slot and corpus use the mean across pads
  of ½ log(copy1/copy0). Under equal independent log noise this approximates the variance of a
  two-copy mean. It cancels shared session shifts.
- `repeat` uses three groups with all eight base program hashes identical within a group.
  Take last minus first in list order for each (five overlapping contrasts exist), divided by √2
  to model a single capture under equal independent variance. The first pair's harness hash differs.
  `omit_1` through `omit_3` leave out each used group in table order. Only three independent
  groups are available at best.
- For each scenario restart xorshift32 (13, 17, 5) at seed 5640. Draw a vector with replacement
  and one random sign for the entire 8 × 2 array. Share one noisy reference draw across a history,
  then take a fresh signed vector at each look. Subtract the reference. Add the common bias to
  every corpus or compound the indicated change on one target through look eight and hold flat.
  A jump is immediate and permanent. The per-target rows evaluate the eight possible single-target
  histories using common random numbers. `any` is the union across corpora **and** looks under
  no injected code change. The median counts histories with no detection as censored beyond the
  horizon. Zero denotes fewer than half detected.
- The unshifted repeat null crosses only on `raddbg`, with one of six signed reference vectors
  and one of six signed current vectors. Conditional on that reference the independent recurrence
  in [tests.c](tests.c) tracks runs of Bernoulli(1/6) hits, then weights by 1/6. It checks all three
  simulated run lengths at both horizons. The maximum binomial Monte Carlo standard error at
  20,000 trials is 0.36 percentage points. The larger uncertainty is the choice of noise model.
  Symmetry and independent sessions are assumptions. The held-out 2.02% swing shows that the
  three-group pool misses plausible noise. Neither injections nor simulation create new evidence.

## Counter and trace map

[warm.tsv](warm.tsv) is a curated index of stock single-unit observations, with SHA prefix, unit,
one-based `PERF-STAGES` block and source path. [stages.c](stages.c) reads 55 profiles at 13
revisions, including repeated endpoints. Check the source filename, positive census, running share
≥99.5%, stage order and sums within printing precision. Pass 1 uses M user cycles, M instructions
and K branch misses per iteration. The printed counts are rounded. The signed residual is the
uninstrumented reference minus the nine printed stages. `cycles_pp` and `insns_pp` divide
absolute stage changes by the earlier **whole** reference. `from_row` and `to_row` map to the
index. Contrasts show adjacent captures and fixed comparisons from `c4a534a` or `dd18efe`.
Changes in T, function count, micro-ops, reps or builds require scrutiny. For example `9dbbb69`
has 681,551 SQLite tokens and 2,602 functions versus 671,742 and 2,544 nearby. Exclude its
contrasts from stable-input interpretations.

[counters.h](counters.h) reads the following stock production events. `NA` means unavailable or
without a paired warm denominator. The signed user-minus-warm gap is the difference of distinct
probes on one revision. Effective GHz uses (user + kernel cycles) / task-clock, independently
of elapsed time. The reported task-clock is rounded. `perf` may miss part of process teardown.

| Code | Source | Aggregation per event |
|---|---|---|
| early | [December 17](../wavefront-4961-ceiling-review-2026-12-17/cold/) | `perfstat_strace_*`, perf summary of 15, overwrite outputs |
| hdr | [#5825](../wavefront-5825-remove-hdr-cache-2026-12-22/raw/) | median of three base `*-counts.csv` summaries |
| enum | [#5868](../wavefront-file-scope-ledger-2026-12-22/enum-ab-9700x/stat.txt) | median of 11 base observations, p0 |
| skip | [December 26](../wavefront-skip-carries-2026-12-26/counters/base-core.log) | summary of 9, unpadded `dd18efec6` |
| elf | [#5238](../wavefront-5238-elf-tables-2026-12-27/stock/) | stock `*.stat`, summary of 11 |

The [driver hashes](../wavefront-skip-carries-2026-12-26/proof/drivers.sha256) link the unpadded
December 26 program to a rebuild at `ba27ff747`. The [build notes](../wavefront-skip-carries-2026-12-26/README.md#L113)
distinguish this from the sweep. The identical `base-stages.log` in the name-bounds record adds
no new observation. The December 21 [replay census](../wavefront-4961-replay-bound-2026-12-21/README.md)
uses separate stock and instrumented executables. Only stock stages enter here.

The [trace ledger](../wavefront-file-scope-ledger-2026-12-22/out/stages.tsv) uses Pin under Intel
SDE, fixed Clang 23.1.8 flags and container headers. Its totals belong to that trace build. Subtract
the nine assigned counts from its own total. `trace.tsv` expresses step contributions relative to
the preceding whole, with `fixed_pct` always relative to the first. The list ends at `e1071f417`,
87 first-parent merges after `9bd9f8e99`. The source's 91 extends through `c03ccb09c` four merges
later. Keep gaps. The [earlier function diff](../wavefront-trace-miner-2026-12-21/reports/drift_sqlite3.fndiff.tsv)
covers `a724ab86 → da64b940` in another build. It cannot supply the missing SQLite steps.

DeepSeek `deepseek-v4.1-flash` independently checked the early endpoint rows, reader edge cases,
synthetic logs and the two-corpus SQLite contrast. The local C replay and tests determine the tables.

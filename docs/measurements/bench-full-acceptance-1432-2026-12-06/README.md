# `/bench full` acceptance retry for buster#1432 (2026-12-06)

This was the one authorized fresh `/bench full` after the December 5 attempt on buster#4178 failed on a full disk.
It ran on the comment-only acceptance PR buster#4136. The run **failed**: six of its eight blocks completed and two
retained invalid-incomplete receipts. buster#1432 stays open.

## Request and identities

- Head `52292264bf2cb8f73f6823db25506ce91331189e` (tree `57338a97f56497e568e766d47e72ddcfddd34a16`). This is the
  comment-only change in `src/buster/compiler/inflate.c`, moved with its sign-off onto main `1c77ae52a`. Main's recipes
  call options that a build of the earlier `3866c56df`-based head lacks (`benchmark-link --no-linker-fork`,
  `measure-tier1-programs --tape`).
- Base and controller `1c77ae52acf018b114f45ec6239523d052389343` (tree `3043cbf5cdbb22c1f850183e01b93f3b2a8f0486`),
  recipe digest `e0ec663d…`, corpus `391e729a…`, request key `a7e6c3c8…`.
- Exact shared-runner review: [review 6209940402](https://github.com/buster14a/buster/pull/4136#pullrequestreview-6209940402).
  Command: [comment 7455436967](https://github.com/buster14a/buster/pull/4136#issuecomment-7455436967).
  Worker: [run 47635530106](https://github.com/buster14a/buster/actions/runs/47635530106). Report:
  [comment 7455448614](https://github.com/buster14a/buster/pull/4136#issuecomment-7455448614).
- Head and base executables are the same, `2cda92057a58…`, with the same configuration in every block. All eight
  blocks ran on one installed runtime, `86c126808c18dc16107d15c15aea6fcde5016d01c2b75ba039a3e8b89b5c355b`.
- Benchpress first needed space. Its btrfs had no unallocated chunks, so metadata could not grow while `df` still showed
  free data space. Data balances at usage 0, 5, 10 and 20, run under `exclusive.sh` and approved by the owner, raised
  unallocated space from 1 MiB to 13.00 GiB.

## Verification

`verify.sh RUN_ID DIR REPO` downloads every artifact and checks its zip against GitHub's digest. It then checks
`sha256sum -c SHA256SUMS` and that the sums cover every member. It checks the record's identities against the request
and the planned groups against `plan.tsv`. Each group's `timing.txt` hash and size must match, and the pinned
controller's reader replays the group (`bench-run report --mode full --rounds 1`) to the record's metric. Receipts
(identities, collector, `exit_helper=0`), binaries, configuration and runtime are checked last.
[verify-summary.txt](verify-summary.txt) has the output:

| Block | Members | Status | Planned groups retained | Complete metrics |
| --- | ---: | --- | --- | ---: |
| block-0 | 59 | complete | 7 of 7 | 7 |
| block-1 | 203 | invalid_incomplete, exit 1 | 7 of 7 | 6 (`tier1_programs` failed) |
| block-2 | 1404 | invalid_incomplete, exit 1 | 6 of 7 (`tier1-certificate` not reached) | 5 (`full-extra` failed) |
| block-3 | 51 | complete | 7 of 7 | 7 |
| block-4 | 51 | complete | 7 of 7 | 7 |
| block-5 | 58 | complete | 8 of 8 | 8 |
| block-6 | 56 | complete | 8 of 8 | 8 |
| block-7 | 51 | complete | 7 of 7 | 7 |

All 1,933 members match their sums, and every replay matches its record. Each block's `record.json`, `SHA256SUMS` and
`receipts.tsv` are under [receipts](receipts/), and the artifact IDs, sizes and digests are in
[artifacts.tsv](artifacts.tsv). The published report agrees: six complete blocks and two incomplete or invalid.

The normal merge queue never allocated Benchpress. The 13 `merge_group` runs created from 09:37 to 10:54 UTC put every
job on hosted `ubuntu-26.04` runners. Each completed run's three jobs labelled `self-hosted, buster-zen5, ryzen-9700x`
were skipped, or cancelled in the 09:37 run, with no runner assigned and the same start and end time. The acceptance
head's required hosted checks passed in [run 47634913185](https://github.com/buster14a/buster/actions/runs/47634913185).

## First failure: block-1's `tier1_programs` (c074, `measure-tier1-rows`)

In the warm-up, the lexer rows built by Tier 0 and `--tier1` were not counted
([excerpt](excerpts/block-1-tier1-rows.txt)):

```
tier1-rows-run  warm-up 1 7 lexer tier0   65178188         0          0 0 0
measure-tier1-rows: Tier 0's lexer: FAILED (status 0, counted 0)
tier1-rows-run  warm-up 1 8 lexer tier1   11944029         0  240567225 0 0
measure-tier1-rows: --tier1's lexer: FAILED (status 0, counted 0)
tier1-rows-run  warm-up 1 9 lexer clang2   7649734  41174457  143459598 0 1
```

`profile_read_counter` accepts a counter only if it ran for its whole enabled time. A 0 above is a counter that the
kernel multiplexed. The programs ran correctly: their outputs agreed with clang -O2's, and their own `c_tokenize`
counters gave the usual 45.7 and 2.2 cycles/B. Only `measure-tier1-rows`' counters on them lost time.

The cause is nesting on the 9700X's six core counters. `tools/ci/bench-run.sh` runs each group's recipe under the base's
`time-runs`, and its `profile_time_one` opens inherited `cycles` and `instructions` counters on the whole tree.
`measure-tier1-rows` opens two more inherited counters on each program. The lexer benchmark
(`c_lexer_benchmark.c`'s `open_counter`) opens two on itself. Each lexer process therefore carries six hardware events.
The kernel then rotates them, and they cannot all count for the whole run.

- The group's own `time-runs` line reads `0 user cycles, 0 instructions`. Of block-1's seven groups, only this one is
  uncounted ([timing.txt](excerpts/block-1-tier1_programs-timing.txt)).
- The `rows` and `scan` programs open no counters of their own, so they carry four events, and all of them were
  counted. Of the lexer rows, the 65 ms Tier 0 run lost both counters and the 12 ms `--tier1` run lost cycles. The
  7.6 ms clang -O2 run was counted.
- The same step passed on Benchpress in the 06:24 UTC backlog run (`9700x.yml`, no `time-runs` wrapper), with every
  lexer row counted ([excerpt](excerpts/nightly-47616896843-tier1-rows-lexer.txt)).
- The code generators are not at fault. Under `strace -v`, the clang -O2, Tier 0 and `--tier1` lexer builds pass the
  same `perf_event_attr` (only `exclude_kernel` and `exclude_hv` set) and create no threads
  ([strace](excerpts/lexer-perf-attributes.strace.txt)).
- The PMU probe on Benchpress (below) shows the same limit in isolation.

### PMU probe on Benchpress

[probe/pmu_nest.c](probe/pmu_nest.c) reproduces the nesting with no buster code. A parent opens OUTER inherited
`cycles` and `instructions` counters on a child, as `profile_time_one` does. The child execs, opens INNER counters on
itself, as the lexer benchmark does, and spins in user code. [probe/run.sh](probe/run.sh) ran it on CPU 2 under
`exclusive.sh` after the run had ended ([output](probe/output.txt)). The host reported `nmi_watchdog=1`, so one
core counter was already taken, and a multiplexing interval of 3 ms.

| Outer (inherited) | Inner (own) | Events with the watchdog | 65 ms | 12 ms |
| ---: | ---: | ---: | --- | --- |
| 2 | 0 | 3 | counted | counted |
| 2 | 2 | 5 | counted | counted |
| 4 | 0 | 5 | counted | counted |
| 4 | 1 | 6 | counted | counted |
| 4 | 2 | 7 | **multiplexed** (running 53.1 to 54.2 of 65.1 ms) | **multiplexed** (9.1 to 9.9 of 12.1 ms) |

Four inherited counters plus the benchmark's two is the lexer row's case in a requested block, and it no longer fits.
Every case with one counter fewer is counted. The 7.6 ms clang -O2 lexer row probably escaped because its own two
counters are open for only part of the run, too briefly for a rotation.

Possible fixes, for the owner to choose:

- The requested benchmarks report only the recipe's wall time. Their `time-runs` collector could then run without
  hardware counters, for example with a wall-time-only option.
- Alternatively, `bench-run` could run counter-measuring steps such as c074 outside the group's counted process.

Either fix changes the protected collector on main, and a new full request needs the owner's approval.

## Second failure: block-2's `full-extra` (c077, sqlite3.c's instruction baseline)

`measure-compile` read a median of **173,455,138** user instructions for the default `-c` of the frozen sqlite3.c,
against the **158,648,585** that `tools/ci/compile-instructions.txt` states. That is +9.333% against a band of 0.5%
([excerpt](excerpts/block-2-c077-compile-instructions.txt)). The three runs agree to about 40 instructions, so this is
not multiplexing.

The head and base executables are the same, so main `1c77ae52a` itself moved the count. The baseline was last written
by `be9387997` (#3820), which entered main with #4132 (`4ac7e36c0`). Main's nightly snapshot of `4ac7e36c0` failed in
native preparation, and pull requests and queue candidates do not reach the 9700X. The check has therefore not run on
main since.

The tape path's merges since the baseline are buster#4187 (`--tape-pipe`), #4192, #4238, #4200 (callee-saved locals),
#4267, #4272, #4259 and #4266. Which of them moved the count, and whether to state the new count or fix the regression,
needs a short bisect on Benchpress.

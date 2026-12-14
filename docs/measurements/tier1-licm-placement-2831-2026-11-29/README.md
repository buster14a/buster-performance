# Tier 1 LICM: moved values placed without the whole-function rewrite (buster#2831, 2026-11-29)

The record of [buster#2831](https://github.com/buster14a/buster/issues/2831)'s last LICM item: "the LICM rewrite still
costs a whole function when anything moves". Before the change, where loop-invariant motion moved anything it built the
reordered function in scratch, rebuilt its CFG, ran the optimizer's rewrite on it and verified the result whole. #2831's
[localization](../tier1-vector-width-localization-2831-2026-11-20/) put 35.8 M instructions on `sqlite3VdbeExec`'s
45,000 instructions for two moved splats. `ir_licm_place` (`src/buster/compiler/ir_optimize_licm.c`) writes the result
once: only the positions between the first event and the last change, the columns outside that range are copied whole,
operands in the range are renumbered, the result borrows the input's tables, and the moved values' operands are checked
against the dominator tree.

By Claude in David's directed session <https://claude.ai/code/session_01TiDLntWPegSa3HSs7cGkPj>
(Anthropic / claude-opus-5-5).

## Commits and builds

| Build | Tree |
| --- | --- |
| base | main `3c81242b768e3f2a17ae180aee1c2600aff2b26b` |
| head | base plus `9700x/head.patch`, which is commit `67aaf96f`'s diff exactly |

The PR's second commit (the debug sidecar in the shifted-range fixture) changes only `ir_optimize_licm_test.c`.
Release builds on the 9700X (`BUSTER_HOST_ARCH=znver5`, its staged clang), each under its own hold of the lock
(`9700x/build-*.log`). Every run is pinned to CPU 2 and holds the lock alone; a timing pair (base and head, in
alternating order) holds it once.

## Correctness

- **Objects.** On the 9700X, sqlite3.c's `--tier1 -O2 --lanes 1` objects are byte-identical between base and head at
  znver5, znver5 `+licm`, x86-64 and znver5 `-g` (`9700x/status.log`, `9700x/report-*.txt`: the same 113 moved
  values by default, 84,224 under `+licm`). Locally (a cloud container's Xeon; `local/compare.log`,
  `local/compare-musl.log`), 3,170 compiles are byte-identical: sqlite3.c under the default, `+licm`, `-vectorize` and
  `+licm,+unroll` at znver5 and x86-64, each with and without `-g` (16); the compiler's own `main.c` by default and
  `+licm`, with and without `-g` (4); c-testsuite's subset by default and `+licm` (440); and every musl source
  (`src/*/*.c`, `src/*/x86_64/*.c`) by default and `+licm` (2,710). `compare.log`'s musl lines are a first attempt
  with a flag the compile driver refuses: both compilers failed alike, and `compare-musl.log` is the corrected run.
- **The old results, reproduced.** A throwaway change to `test-ir-licm` applied the old motion's final step (the
  optimizer's rewrite with no passes, which drops unreachable blocks and lays the extra array out in instruction
  order) to every moved result and left the new fixture out: the results reproduced the frozen digest
  `0xfb593fcec3c4c344` exactly. The PR freezes the new digest `0x05d94a1d9d454a10`.
- **Tests.** `test-ir-licm` (4,182 checks), `test-ir-optimize`, `test-ir-vectorize`, and `test-ir-source --passes`
  on c-testsuite's subset, sqlite3.c and musl pass; on sqlite3.c the `licm` row changes 746 functions and moves
  50,256 values, each result given back to LICM, whose verifying preparation takes it.
- **Planted faults** (`scripts/mutants.py`, `local/mutants.log`). Each of eight faults in `ir_licm_place`, one at a
  time: the extra array's values not renumbered, the `c` column not renumbered, a group's order reversed, the range
  one short, no shift after a moved value, block offsets unshifted, the range test one short, and a moved value's
  debug origin kept. The first seven fail `test-ir-licm`, `test-ir-source --passes` on c-testsuite's subset and on
  sqlite3.c, and sqlite3.c's compile. The eighth passed both tests and showed only in `-g` objects
  (`local/mutant-debug-origin-before-fixture.txt`), so the PR's second commit gives the shifted-range fixture a debug
  sidecar; with it, the eighth fails `test-ir-licm`.

## The pass alone: `benchmark-ir-source --passes`

The frozen sqlite3.c's 2,602 functions (559,974 lowered IR instructions), the public call with its verifying
preparation, 21 rounds after warm-up, two runs of each build (`9700x/passes-*.txt`):

| Row | base ms | head ms | base instructions / IR instruction | head |
| --- | ---: | ---: | ---: | ---: |
| `licm` (every value's motion) | 24.746, 24.822 | 11.343, 11.382 | 596.8 | 252.8 |
| `hoist` (Tier 1's pressure policy) | 2.884, 2.889 | 2.183, 2.179 | 64.6 | 45.2 |

## Tier 1's compile of sqlite3.c

`--tier1 -O2 --lanes 1 -c sqlite3.c`, 11 pairs, each pair under one hold, its order alternating, `perf stat -e
instructions:u,cycles:u` on the compiler alone (`9700x/stat-*.csv`, `scripts/summarize.py`):

| Configuration | Event | base median | head median | head − base | paired ratio median | base range | head range | runs |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- | ---: |
| x86-64 | instructions:u | 7089.1 M | 7065.5 M | -23.6 M (-0.33%) | 0.9967 | 7089.1–7089.1 M | 7065.5–7065.5 M | 11 |
| x86-64 | cycles:u | 3099.2 M | 3098.1 M | -1.0 M (-0.03%) | 0.9979 | 3085.3–3112.2 M | 3078.8–3128.2 M | 11 |
| znver5 | instructions:u | 7131.5 M | 7107.9 M | -23.6 M (-0.33%) | 0.9967 | 7131.5–7131.5 M | 7107.9–7107.9 M | 11 |
| znver5 | cycles:u | 3089.4 M | 3082.9 M | -6.4 M (-0.21%) | 0.9991 | 3080.5–3164.9 M | 3081.3–3143.0 M | 11 |
| znver5 --tier1-passes  licm | instructions:u | 12756.8 M | 12368.1 M | -388.6 M (-3.05%) | 0.9695 | 12756.8–12756.8 M | 12368.1–12368.2 M | 11 |
| znver5 --tier1-passes  licm | cycles:u | 4720.0 M | 4595.6 M | -124.3 M (-2.63%) | 0.9725 | 4692.0–4751.3 M | 4557.2–4623.3 M | 11 |

The instruction counts repeat to the instruction. The default's cycles move within a placement's noise (one placement
each); `+licm`'s ranges don't overlap.

## The pass's own instructions per call

`scripts/count2831.py` (applied to both trees, not part of the PR) reads a per-thread user-instruction counter around
Tier 1's `ir_optimize_licm` call and prints each call that moved something; `LICM2831_CALLS` turns off #3421's rule
(no vector motion out of a loop that holds a call) to reproduce #2831's case on today's main. The calls and their
functions are the same in both builds, in the same order, and the objects are identical (`9700x/count-*.txt`):

| Configuration | Calls that moved | Their IR instructions | Values moved | base | head | per IR instruction |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| default | 54 | 58,728 | 174 | 35.41 M | 8.83 M | 603 to 150 |
| call rule off | 56 | 105,301 | 179 | 68.45 M | 20.80 M | 650 to 198 |
| `+licm` | 772 | 698,823 | 99,436 | 462.34 M | 202.43 M | 662 to 290 |

The largest:

| Configuration | Function | Blocks | Moved | base | head |
| --- | ---: | ---: | ---: | ---: | ---: |
| call rule off | 45,357 instructions (by its size, `sqlite3VdbeExec`) | 4,116 | 3 | 32.08 M | 11.59 M |
| default | 7,437 | 863 | 6 | 4.45 M | 0.92 M |
| default | 6,831 | 570 | 2 | 3.68 M | 0.65 M |
| `+licm` | 45,356 (by its size, `sqlite3VdbeExec`) | 4,116 | 12,527 | 32.28 M | 19.17 M |
| `+licm` | 31,600 | 2,572 | 25 | 18.32 M | 4.30 M |
| `+licm` | 30,864 | 2,900 | 5,512 | 21.83 M | 11.18 M |

The `+licm` run's calls include the inline summaries' (99,436 values against the report's 84,224 for the unit's
bodies).

## Where the whole compile's saving falls

Under `+licm` the compile saves 388.6 M instructions, more than the 259.9 M the calls that moved values save. A
second form of the counting patch (`scripts/count2831v2.py`, `9700x/count2-*.txt`) also counts each body's whole
`check_tier1_compile`, with the instructions of every LICM call made during it, moving or not. Summed over the 2,602
bodies, the same in both builds:

| Configuration | Tier 1 compile saved | LICM's calls saved | outside LICM, bodies where values move | outside LICM, other bodies |
| --- | ---: | ---: | ---: | ---: |
| default | 24.20 M | 26.87 M | −2.67 M | +0.01 M |
| call rule off | 45.15 M | 47.94 M | −2.79 M | +0.01 M |
| `+licm` | 388.31 M | 427.08 M | −32.65 M | −6.12 M |

(Negative: head spends more there.) Under `+licm` the pass saves 167 M more on its calls than on the ones that moved
something: before the change, every value's motion rewrote and verified a function even where nothing moved
(`rewritten = !restricted || moves != 0`), and now it returns the input. Outside the pass, head's compile spends a
little more in the bodies the pass rewrites. That fits Tier 1's optimizer now verifying what LICM's own full
verification used to cover (the pass's `dominance_checked` set Tier 1's `verified`), though this record doesn't
separate it further. The totals agree with `perf stat`'s whole-process counts (24.20 M against 23.6 M by default,
the counters' own reads included; 388.31 M against 388.6 M).

One sampled profile per build (`9700x/profile.sh`, `perf-licm-*-counts.txt`, `instructions:u` every 200,003) didn't
place this: its per-symbol differences on stages the change doesn't touch run to ±70 M. It does show
`ir_optimize_licm` as its own symbol in head, where in base its work appears under `check_tier1_passes`.

## Files

- `scripts/`: the 9700X runner (`run.sh`; `count2831.sh`, `count2831.py` and their second form; `profile.sh` in
  `9700x/`), the summary, the local comparisons and the planted faults.
- `9700x/`: the builds' logs, `status.log` (every step's exit status), `env.txt` (machine, governor, perf, clang and
  the four compilers' sha256: the counting builds' are the first form's; the second form rebuilt them), each step's
  output.
- `local/`: the cloud container's comparisons and planted faults.

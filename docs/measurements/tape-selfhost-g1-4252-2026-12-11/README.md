# buster#4252: the self-host bootstrap by the tape path, G1 and the qualification (2026-12-11)

[buster#4252](https://github.com/buster14a/buster/issues/4252) is done when "the bootstrap's stage-2 compiler is built by
the tape path and passes what the bootstrap checks today". Its gate: G1 for the bootstrap's build (faster than the full
pipeline), with the stage-2 compiler's own speed as the code half, against Tier 0. This record has both halves at the
batch's head before #4846 lands, and the qualification as CI's bootstrap row runs it.

The trees:

- **p15**: buster `6bc9ef8a5` (#4846's head on 2026-12-10) and 44 commits of this session's batch, head
  `6609e7ebf`. Its bundle is at benchpress's `~/buster-fast-bench/rescue-4252/p15.bundle`.
- **p16**: p15 and `00f210d3d`, "Tape: monitorx and mwaitx, and a target's features past an entry's 16 bits"
  (`~/buster-fast-bench/rescue-4252/p16.bundle`).

The final figures, at the batch's merge with main after #4846, are added here when that is measured.

## The qualification: stage 2 by the tape path passes (p15, cloud container)

`tools/ci/selfhost.c` run exactly as `.github/workflows/drawn.yml`'s bootstrap row runs it, with its settings
(`BUSTER_HOST_ARCH=native BUSTER_DEBUG_INFO=0 BUSTER_SANITIZER=none ...`): `./build.sh print-sources`,
`./build.sh print-compile-flags --config Release`, `./build.sh --config Release`, then
`qualify COMPILER sources.argv flags.argv result 900`. It wrote `result/PASS`:

```
units=49 smoke=14 probes=5 comparisons=10 executions=10
```

All 49 stage-2 objects carry "buster tape" in `.comment`: the tape path wrote every one. `qualification/` has
`PASS`, `summary.md`, `timings.tsv` and the log. The container's CPU is Intel with AVX-512 and no MWAITX, which matters
below; its smoke timings shared four CPUs with other builds and are not a measurement.

## The qualification on the 9700X: it passes (e70030755)

The batch's head with the G2 fixes below, `e70030755`, qualified the same way on the 9700X (`scripts/qual-bp.sh`, the
Release build and the qualification each in a hold of `exclusive.sh`), where `-march=native` compiles `lane.c`'s
MWAITX wait: `PASS`, `units=49 smoke=14 probes=5 comparisons=10 executions=10`, all 49 stage-2 objects the tape
path's (`qualification-9700x/`).

## The 9700X's `-march=native`: 34 units left at p15

G1's first round on the 9700X (p15, `raw/p15-*-0.tsv`) found only 15 of 49 objects tape-written; `raw/p15-bails.txt`
(`BUSTER_TEST_TAPE_BAILS`) gives "a name that isn't declared" for the other 34. On the 9700X `-march=native` defines
`__MWAITX__`, so `lane.c`'s wait calls `_mm_monitorx` and `_mm_mwaitx`, whose builtins the path didn't bind; the
container's CPU never compiled that branch. p16 binds them (`tape_cc_builtin_mwaitx`), and `raw/p16-bails.txt` is
empty: every unit is the tape path's on the 9700X too.

## G1, the compile: 0.107 (p16, 9700X)

`scripts/g1.sh MODE ROUND` compiles the 49 units one at a time as `selfhost.c`'s `compile()` does (`--lanes 1`, the
Release flags less `-O3`, `-Wall`, `-Werror`, `-c`; `SOURCE_DATE_EPOCH=1792454400`, `LC_ALL=C`, `TZ=UTC`), pinned to
CPU 2, each run its own hold of `exclusive.sh`, by the default (tape) path or `--no-tape`, and records each unit's
wall time, exit status and writer. Release build of p16 with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0
BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0`; hashes and inputs in `raw/inputs.txt`.

| round | tape path | full pipeline (`--no-tape`) |
| --- | ---: | ---: |
| 1 | 1.915 s | 18.171 s |
| 2 | 1.921 s | 17.834 s |
| 3 | 1.916 s | 17.863 s |

The tape path takes **0.107** of the full pipeline's time (medians), every unit written by its path with status 0.
The largest units:

| unit | full pipeline | tape path | ratio |
| --- | ---: | ---: | ---: |
| `main_unit_checker.c` | 2564.7 ms | 202.3 ms | 0.079 |
| `main_unit_backend.c` | 1506.4 ms | 143.6 ms | 0.095 |
| `main_unit_frontend.c` | 1161.4 ms | 116.8 ms | 0.101 |
| `tier1_select_benchmark.c` | 802.9 ms | 87.7 ms | 0.109 |
| `main_unit_executable.c` | 675.5 ms | 76.3 ms | 0.113 |
| `main.c` | 667.5 ms | 82.1 ms | 0.123 |

## G1's code half: 1.29 (p16, 9700X, one round)

Round 3's objects of each mode linked as `selfhost.c` links stage 2 (`clang -no-pie ... -lm -ldl -lpthread`), and
`scripts/smoke.sh` runs `selfhost.c`'s 14 smoke commands by each, pinned to CPU 2, a hold a command
(`raw/smoke-1.tsv`):

| command | full pipeline's stage 2 | tape path's | ratio |
| --- | ---: | ---: | ---: |
| test-baked-tables | 7.309 s | 9.302 s | 1.27 |
| test-lexer | 26.071 s | 34.141 s | 1.31 |
| test-x86-encoder | 7.166 s | 9.741 s | 1.36 |
| test-branch-sizing | 5.800 s | 7.709 s | 1.33 |
| test-dataflow | 0.417 s | 0.490 s | 1.17 |
| test-link | 0.304 s | 0.200 s | 0.66 |
| test-types | 1.720 s | 1.908 s | 1.11 |
| test-refinement | 7.412 s | 9.596 s | 1.29 |
| test-lanes | 1.367 s | 1.567 s | 1.15 |
| test-ir | 0.354 s | 0.417 s | 1.18 |
| test-calling-convention | 0.692 s | 0.792 s | 1.15 |
| test-diagnostics | 0.164 s | 0.249 s | 1.52 |
| test-bindings | 0.086 s | 0.087 s | 1.01 |
| test-x86-semantics | 1.819 s | 2.157 s | 1.19 |
| **all** | **60.680 s** | **78.358 s** | **1.29** |

The tape path's stage 2 is slower, as #4252's gate expected ("the code half, against Tier 0"). The compiler's code is
its intrinsics, and the tape path compiles each `always_inline` intrinsic of `immintrin.h` as a call of a local copy
whose vectors pass through the frame (`_mm512_add_epi32` is a function of 13 instructions); Tier 0 inlines them.
Homes (#3820, in the path since #4200) don't reach that: an `always_inline` callee inlined at its call does.

### Tier 0 without its inlining

To tell inlining from the rest, a third stage 2 by `--no-tape --tier0-no-inline` (`raw/p16-noinline-1.tsv`, its
objects by `scripts/g1.sh noinline 1`; `raw/smoke-noinline.tsv`, by `MODES=noinline scripts/smoke.sh`), the same
host, CPU and holds:

| command | full pipeline (Tier 0) | Tier 0 without inlining | tape path |
| --- | ---: | ---: | ---: |
| test-baked-tables | 7.309 s | 16.623 s | 9.302 s |
| test-lexer | 26.071 s | 53.690 s | 34.141 s |
| test-x86-encoder | 7.166 s | 11.064 s | 9.741 s |
| test-branch-sizing | 5.800 s | 11.277 s | 7.709 s |
| test-dataflow | 0.417 s | 0.594 s | 0.490 s |
| test-link | 0.304 s | 0.321 s | 0.200 s |
| test-types | 1.720 s | 2.519 s | 1.908 s |
| test-refinement | 7.412 s | 15.371 s | 9.596 s |
| test-lanes | 1.367 s | 1.375 s | 1.567 s |
| test-ir | 0.354 s | 0.696 s | 0.417 s |
| test-calling-convention | 0.692 s | 1.158 s | 0.792 s |
| test-diagnostics | 0.164 s | 0.350 s | 0.249 s |
| test-bindings | 0.086 s | 0.119 s | 0.087 s |
| test-x86-semantics | 1.819 s | 2.529 s | 2.157 s |
| **all** | **60.680 s** | **117.685 s** | **78.358 s** |

Without its inlining Tier 0's stage 2 takes 1.94 of its own time, and the tape path's, which inlines nothing, 1.29:
the tape path's code is faster than Tier 0's call for call, and inlining is what Tier 0 has over it.

## The tape path's code of monitorx and mwaitx, run

`tests/tape/selfhost/mwaitx.c` by the tape path (p16's Zen 5 build), linked with clang and run on the 9700X: 1386 and
42, its frozen values, through the wait (cpuid reports MWAITX there; the container takes the branch without it).
The tape-built stage 2's `test-lanes` passes pinned to two CPUs and unpinned.

## G2: +251K, bisected, and +76K

`sqlite3.c`'s plain `-c` (the pinned corpus), instructions:u, `measure-compile --runs 3`'s median, each compiler in
three orders (`g2/g2.sh`), every build a fresh Release build of `git archive COMMIT` with
`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0`, every object
byte-identical (`d4f2ee1e…`). The batch (`6bc9ef8a5..cb1b7ff9b`, 45 commits) read **+251K** (`g2/g2.out`). Its
bisection (`g2/g2-bisect*.out`), commits numbered from the base:

| commits | move | what |
| --- | ---: | --- |
| 1 to 5 | +0.4K | |
| 6, 7 | +43.4K | bitreverse; `__real__` and `__imag__` |
| 8, 9 | +16.9K | |
| 10 to 18 | +11.8K | |
| 19 to 21 | -7.4K | |
| 22 | +158.7K | `__builtin_dump_struct` |
| 23 to 25 | +5.6K | |
| 26 | +48.2K | a static compound literal's list in the initializer's walk |
| 27 to 36 | -64.1K | |
| 37, 38 | +32.4K | left products unmade; a const local's call initializer |
| 39, 40 | +19.0K | |
| 41 to 45 | -13.9K | |

What the four rises were, and the fixes in `e70030755` (variants of `30caf200c` in `g2/g2-var*.out`, patches beside):

- `__builtin_dump_struct`'s typedef name took `TapeSpec` from 64 to 72 bytes; every specifier list makes and copies
  one. Back to 64 (a rare word of `TapeAttributes` into the rare record, the header's bytes reordered, the size
  asserted); with the next fix, `30caf200c`, -74K (`g2/g2-fix1.out`). The name's own stores cost 18.8K more
  (`v1` to `v4`).
- The static compound literal's walk kept its literal live across `tape_cc_initializer`: the first frame carries it.
- `__real__` and `__imag__` were a case of a far token in `tape_cc_reduce`'s unary switch: an op kind of their own,
  -41.5K (`part`).
- The fusion kill rule tested a conditional's arm at every reduction past the binary ones: the conditional's own case,
  -59.9K (`kill`; both -101.4K).

The head `e70030755` reads **177,485,063 against 177,409,260: +75.8K (+0.043%)**.

## On main after #4846: the batch as it lands (e861b221b)

#4846 merged as main `4c970941e`. The batch's 46 commits rebased onto it (one conflict, `TapeSpec`'s new
`auto_type` byte beside `named`: header 16 bytes, `TapeSpec` 64), plus one commit, `e861b221b`, that the rebase made
necessary.

**Why it was needed.** On the rebased head the tape path wrote only 20 of the bootstrap's 50 units
(`landing/g1/rebased-bails.txt`, `landing/rebased-leaves-positions.txt`). Main's #4584 change (`82b3fb9b8`) left
wherever a value made from a const read narrowed, and it was wider than clang in four shapes of the compiler's own
source:

- `global_object | hidden`, whose run-time operand folds nothing;
- a read through `const TapeSlot* const slot = front_intern_slot(...)`, a pointer a call gave;
- `global_object | BUSTER_LINK_SYMBOL_HIDDEN`, a folded value that fits;
- `(uint16_t)(general | 1u << 11)` as a conditional's arm.

Also, an `__asm__` statement after a case label was read as a declaration (`-Wc23-extensions`). `e861b221b` holds each
to what clang folds (its message has the rules). All 50 units are the path's again, and nine new rows of the march
table hold the shapes against clang.

**G2** (`landing/g2/`): `sqlite3.c`'s plain `-c`, the objects byte-identical (`438f4232…`):

| build | instructions:u |
| --- | ---: |
| main `4c970941e` | 181,535,733 |
| the rebased batch `5a9af5ecf` | 181,528,487 (-7K) |
| `3400024d9`: the fix, with the operands' values as locals across `tape_cc_binary` | 181,717,915 (+182K) |
| `e861b221b` (= `d8554f600`): the values kept in the TapeCC by a cold call, the fold test branch-free | **181,144,238 (-391K against main)** |

**G1** (`landing/g1/`, `scripts/g1.sh`, the 50 units of the rebased tree):

| round | tape path | full pipeline |
| --- | ---: | ---: |
| 1 | 2.238 s | 74.535 s |
| 2 | 2.015 s | 74.880 s |
| 3 | 2.007 s | 74.750 s |

The tape path takes 0.027 of the full pipeline's time, every unit written by its path. Main's full pipeline now takes
about 18.4 s each for `main_unit_frontend.c`, `tier1_select_benchmark.c` and `tier1_model_measure.c` (0.8 to 1.2 s
at `6bc9ef8a5`); `4c970941e`'s own compiler takes 18.3 s on `tier1_model_measure.c` too, so that is main's, not the
batch's. Without those three the ratio is about 0.10, as before.

**The qualification on the 9700X** (`landing/qualification-9700x/`): `PASS`,
`units=50 smoke=14 probes=5 comparisons=10 executions=10`, all 50 stage-2 objects the tape path's.

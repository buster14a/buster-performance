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

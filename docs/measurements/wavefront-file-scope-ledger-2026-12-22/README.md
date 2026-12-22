# Which merges grew FILE_SCOPE on RAD units, 20 to 22 December 2026

Part of [buster#5297](https://github.com/buster14a/buster/issues/5297) and
[buster#4961](https://github.com/buster14a/buster/issues/4961). Exact retired instructions by engine stage and function for
every merge from `9bd9f8e` to `e1071f4` that touches the engine or its driver (66 of 91). **No cycles were measured here.**
The later merges up to `c03ccb0` change flags or documentation only.

## Result

**No single merge is behind it.** `FILE_SCOPE` grew by 13.6 M instructions on `raddbg_main.c`, in about sixteen steps of
correctness work. #5785's 3.5 M was the one large accident, and #5818 already took it back.

| M instructions, `9bd9f8e` to `e1071f4` | `raddbg_main.c` | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: |
| `FILE_SCOPE`, traced driver | 59.54 to 73.13 | 14.48 to 21.04 | 15.46 to 21.45 |
| whole compile, production driver | 484.72 to 495.57 | 120.19 to 131.91 (+9.8%) | 150.27 to 161.31 (+7.3%) |

`FILE_SCOPE` by cause:

| Merge | what | `raddbg` | `radbin` | `lnk` |
| --- | --- | ---: | ---: | ---: |
| #5658, #5739, #5770, #5779, #5815 | static initializers and address constants | +3.38 | +0.77 | +0.44 |
| #5653 | enum constant types | +2.11 | +0.90 | +0.85 |
| #5745 | `__SSE2__` and other predefines: 1,154 more functions compiled on `raddbg` | +1.94 | +2.01 | +1.87 |
| #5777 | attributes that take effect or fail | +1.56 | +1.13 | +1.15 |
| #5660 | function-pointer types with their parameters | +1.11 | +0.06 | 0 |
| #5780 | static assertions, undeclared names | +0.70 | +0.42 | +0.42 |
| #5659, #5743, #5769 | declarators, C99 inline, alignment | +1.20 | +0.60 | +0.58 |
| #5785 and #5818 | function typedefs, and the gate on their search | +0.14 | +0.08 | +0.08 |
| #5799 | trace-only census calls: the production driver's count is unchanged | +0.37 | +0.31 | +0.32 |
| the other merges | under 0.3 M each on `raddbg` | +1.06 | +0.27 | +0.29 |

- **#5745 is new input, not overhead.** RAD's SSE2 paths now compile through clang's intrinsic headers. It is also why the
  9700X records' token count for `raddbg_main.c` rises from 2,883,547 to 2,935,264.
- **#5799 costs the shipped compiler nothing,** but `--perf-stages` runs a trace build, so stage tables since then carry it.

## What can be taken back

1. **The enum body's second pass** (`wf_parse_enum_body_cold`, 0.55 to 2.56 M on `raddbg`). #5653 walks every enum's tokens
   again to give each constant its final type. When all values fit `int`, each constant already has that type and the pass
   changes nothing. `enum-second-pass.patch` skips it then. Production driver, whole compile: `raddbg` 495.57 to 494.18 M,
   `radbin` 131.91 to 131.44 M, `lnk` 161.31 to 160.87 M. Objects are identical (`lnk.o` differs in one byte, the second in
   `__TIME__`). At the 9700X's 0.26 cycles an instruction for this stage's growth, that is about 0.36 M cycles on `raddbg`,
   0.2% (estimated). No gate or other corpus was run on it.
2. **Attribute lists** (`wf_skip_attr_cold`): 3.23, 3.06 and 3.08 M instructions in the production driver, 2.3% of
   `radbin`'s. #5777 added 0.8 to 0.9 M of it; about 1.9 M was there before. It tests every token of every list and matches
   each name again on every declaration. Not prototyped.

The rest is spread over checks that the merges need; no other function grew by over 1.2 M without replacing another.

## Agreement with the 9700X

At `9bd9f8e` the 9700X's stage counters read `FILE_SCOPE` 59.93 M and `STRUCT` 26.99 M instructions
([record](../wavefront-5221-lex-intern-9700x-2026-12-20)); this tool reads 59.54 M and 27.07 M. The 9700X's cycles for
the stage went from 12.51 M there to 15.70 M after #5818
([record](../wavefront-4961-ceiling-2026-12-21)). The header sets, the flags and the clang differ between the two.

## Method and limits

- `tool/icount.cpp` is a Pin tool that adds each executed basic block's length to its (function, stage) cell; the stage is
  the argument of `wf_perf_switch_cold`. Pin comes from Intel SDE 9.58.0 (`sde-external-9.58.0-2025-06-16-lin.tar.xz`,
  SHA-256 `f849acec…` in `provenance.txt`).
- One flag set for every commit, so that flag changes (#5800, #5821, #5823) don't show: `-O3 -march=znver5
  -fno-strict-aliasing -static` and the guide's link flags. Clang 23.1.8, cloud container.
- RAD Debugger at `5b0d5f6` (`tools/ci/fetch-raddebugger.sh`), compiled against the container's system headers.
- `memcpy`, `memmove`, `bcmp` and `memcmp` trade places from build to build; those lines are not changes.
- Counts say what ran, not what it cost. Cycle figures above are estimates from the records' ratio.
- The paired 1% gate runs `sqlite3.c` and `shell.c` only, so none of this could show there.

## Files

- `out/ledger-UNIT.txt`: the merges that moved any stage by 0.02 M or more. `out/stages.tsv`: every commit, unit and stage.
- `out/functions-UNIT.txt`: the stage's functions, first commit against last.
- `tool/`: the Pin tool and the scripts (`build1.sh`, `run1.sh`, `all.sh`, `ledger.py`, `fn.py`; `runl.py` for the
  production drivers). `enum-second-pass.patch`: the prototype, against buster `c03ccb0`.

## The enum change on the 9700X (buster#5868)

`c03ccb0` against `1f7c7855d`, each built with the guide's flags and the pinned clang 23.1.4 at three hot-section placements.
Cold processes, `wf_bench --pair --copies 4 --reps 13`, CPU 2, a lock hold a run. After-itself ratio of head to base (spread
between base's own copies) and the 95% bootstrap interval of the median round ratio, in percent:

| | 0 | 48 | 1040 | mean |
| --- | ---: | ---: | ---: | ---: |
| `raddbg_main.c` | 0.998 (0.30%) [-0.28, +0.14] | 0.998 (0.23%) [-0.34, +0.02] | 0.997 (0.41%) [-0.49, -0.06] | 0.998 |
| `radbin_main.c` | 0.997 (0.77%) [-0.59, -0.27] | 1.000 (0.56%) [-0.11, +0.33] | 0.997 (0.58%) [-0.79, -0.09] | 0.998 |
| `lnk.c` | 0.996 (0.82%) [-0.45, -0.20] | 1.001 (0.56%) [+0.02, +0.29] | 0.997 (0.83%) [-0.58, -0.07] | 0.998 |
| `sqlite3.c` | 1.000 (0.36%) [-0.34, +0.15] | 0.999 (0.11%) [-0.18, +0.08] | not usable (4.96%) | |
| `shell.c` | 0.998 (0.21%) [-0.38, +0.01] | 0.999 (0.17%) [-0.29, -0.01] | 1.006 (0.59%) [+0.53, +0.73] | 1.001 |

- The three RAD units read 0.2% faster on average, about what the instruction counts predict, and no single cell is clear of
  the spread between copies of one file. `sqlite3.c` and `shell.c` stay under +1% everywhere they can be read.
- `sqlite3.c` at placement 1040: base's own copies lie 5% apart, so the cell says nothing.
- `perf stat`, medians of 11 at placement 0: `raddbg` 155.9 to 155.7 M user cycles and 476.6 to 475.2 M instructions;
  `radbin` 45.50 to 45.30 M and 130.17 to 129.68 M.
- This is not the `gate_check.py` protocol of the 1% gate (placements 0, 512 and 1024, 49 rounds, three orders).

`enum-ab-9700x/` has the scripts, the tables (`summary.txt`, made by `sum.py`) and the raw samples.

## Attribute lists: four disposable arms, none reaching 1%

`wf_skip_attr_cold` on buster `a49916e18`, the guide's flags, production driver, instructions only (no 9700X run).

**What it reads.** On `radbin_main.c`, 8,468 lists of 80,191 tokens. 4,916 of them are one macro of clang's intrinsic
headers, `__always_inline__, __nodebug__, __target__("..."), __min_vector_width__(N)`: 14 tokens each, 86% of all.
`attribute-arms/radbin-names.txt` has the names. The cost has no hot spot: in the `hash` arm it is about 50 instructions a
name, 75 a list and 75 a call (`tool/inscount.cpp`).

| Arm | `raddbg` | `radbin` | `lnk` |
| --- | ---: | ---: | ---: |
| `main` | 3.00 M | 2.84 M | 2.86 M |
| `mask`: visit only the item names, found 64 tokens at a time | 2.42 | 2.27 | 2.29 |
| `hash`: `mask`, and one 32-byte compare in place of the name switch | 2.80 | 2.65 | 2.67 |
| `idc`: `mask`, and a 64-entry cache from identifier to kind | 1.95 | 1.81 | 1.83 |
| `memo`: `mask`, and a check whether the list repeats the last one that only set `inline` | 1.70 | 1.53 | 1.55 |

- The function is 3,889 bytes on `main`, 2,873 in `mask` and 1,342 in `hash`.
- Objects of `raddbg_main.c` and `radbin_main.c` are identical in every arm. `lnk.c` embeds its build time.
- Whole compile, `radbin`: 128.93 M on `main`, then 128.36, 128.57, 127.74 and 127.31 M in the arms' order. At this stage's
  0.26 cycles an instruction the best arm is worth about 0.8% of `radbin`'s cold compile and `mask` 0.3% (estimates; this
  function's own IPC is higher, so they lean high). `sqlite3.c` and `shell.c` gain 0.01 M instructions from `mask`.
- `idc` and `memo` keep state by identifier in a static that nothing resets: a warm engine that reuses identifier numbers
  could read a stale answer. A real version needs a reset with the unit.
- The gates were not run on any arm.

## The attribute mask on the 9700X (buster#5886): fewer instructions, no faster

`ebea2cba7` against `c5c31d55c`, the same method as the enum change above. Ratio of head to base and the 95% bootstrap
interval of the median round ratio, in percent:

| | 0 | 48 | 1040 | mean |
| --- | ---: | ---: | ---: | ---: |
| `raddbg_main.c` | 1.002 [-0.23, +0.63] | 1.001 [+0.06, +0.31] | 1.001 [-0.10, +0.15] | 1.001 |
| `radbin_main.c` | 1.007 [+0.35, +0.96] | 1.000 [-0.14, +0.16] | 1.002 [+0.04, +0.30] | 1.003 |
| `lnk.c` | 1.001 [+0.18, +0.65] | 1.003 [-0.07, +0.36] | 1.002 [-0.01, +0.29] | 1.002 |
| `sqlite3.c` | 1.002 [+0.21, +0.36] | 0.999 [-0.16, +0.01] | 1.005 [+0.42, +0.74] | 1.002 |
| `shell.c` | 1.003 [+0.19, +0.34] | 0.996 [-0.48, -0.33] | 1.000 [-0.12, +0.07] | 1.000 |

- **None of the nine RAD cells is faster,** although each unit runs 0.57 M fewer instructions. The estimate above (0.3% off
  `radbin`) was wrong in sign: it priced this function at the stage's average, 0.26 cycles an instruction.
- `perf stat`, medians of 11 at placement 0: `radbin` 45.97 to 46.33 M user cycles (+0.8%) on 129.68 to 129.11 M
  instructions; `raddbg` 155.89 to 155.64 M on 475.16 to 474.57 M. Mispredicts rise by 0.2 to 0.3%.
- Base's own copies differ by 0.13% to 1.01%, so no cell proves a slowdown alone; the nine together speak against a gain.
- The cause was not measured. The loop it replaces ran at an IPC over 5, so its instructions were nearly free; the mask form
  puts two 512-bit masked loads, two compares and a mask-to-register move before the first name of every list, and most
  lists hold 2 to 14 tokens. The 1 KB smaller function also moves the code behind it.
- `attribute-ab-9700x/` has the scripts, the summary and the raw samples.

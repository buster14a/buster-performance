# Tier 1's verifier in batches (#1379), 2026-11-30

[Issue 1379](https://github.com/buster14a/buster/issues/1379) asks for verification to be a few percent of a
`--tier1` compile while keeping the load-bearing checks. This record covers the session that vectorized the
liveness plan's validation, the row check's constant and block-end tests, and the CFG builder, and the changes it
measured and dropped. The base is main `3c81242b7`. The head is `patches/final.patch` (SHA-256
`bc9c0c2f6c781a1f6ef6399d65deff4f484745009114b567a52e8be0b32931e7`), the content of the four commits on
`claude/brave-carson-g4ze3z`.

Every timing and profile below is from the Ryzen 7 9700X (`benchpress`), CPU 2, under `exclusive.sh`, with
Release `BUSTER_HOST_ARCH=znver5` builds that `./build.sh` made there with the 9700X job's Clang 23.1.4 (`logs/`).
The inputs are the frozen corpus's `sqlite3.c` (`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0`) and Lua
5.4.8's `lvm.c`, compiled `-c -w --tier1 --lanes=1`. Both compilers wrote the same objects in every run
(`object-hashes.txt`): sqlite3.c `bab46f40…3769d`, lvm.c `94794e4a…b07d72`.

## Where the verifier's time went

A census on main, by call site, with counters around each verifier function (`census/`: `instrument.py` applies
`prof1379.h`'s wrappers to a Develop build in the cloud container; TSC ticks, so shares only) found that every
remaining full check is the first check of IR some pass has just produced: the lowering's, an inline expansion's
(1,598 of 2,548 promoted functions on sqlite3.c), promotion's output, threading's and if-conversion's outputs (the
optimizer re-checks its input for 583 functions: threading 341, if-conversion 217, the operand sink 21, others 4),
and the optimizer's result before selection. No check repeats one of unchanged IR. The ticks by site, sqlite3.c:

| Site | Ticks (M) |
| --- | ---: |
| Promotion's output (`ssa_ir_verify_output`) | 35.3 |
| The optimizer's result (`ir_verified_build`), rows to dominance | 34.5 |
| Promotion's unverified input (`ir_verify_cfg`) | 26.6 |
| The liveness plan's validation | 26.3 |
| The optimizer's unvalidated input (`ir_optimize_prepare`) | 20.0 |
| The lowering's check | 11.1 |
| CFGs threading and if-conversion build for themselves | 10.7 |

So the checks themselves had to get cheaper. The constant rows, a batch's three on average (97% of batches have
one), and its block ends each went through a scalar loop whose exit mispredicted at most batches; the CFG builder
looped over each block's rows and successors; the liveness validation was a scalar loop with a dozen branches a node.

## The cycles of each verifier function

`perf record -e cycles:u -c 100003` of five sqlite3.c compiles a build (`scripts/annotate.sh`, `profiles/`). Head1
is the liveness batch and the constants' gathers; head3 adds the block ends and the CFG builder; head5 adds the
dropped changes below; final is the pull request.

| function | main | head1 | head3 | head5 | final |
| --- | ---: | ---: | ---: | ---: | ---: |
| `ir_check_rows` | 369.8 M (2.38%) | 345.0 M (2.26%) | 333.1 M (2.22%) | 325.6 M (2.16%) | 340.4 M (2.25%) |
| `ir_check_dominance` | 216.1 M (1.39%) | 213.6 M (1.40%) | 215.3 M (1.43%) | 238.1 M (1.58%) | 221.5 M (1.46%) |
| `ir_cfg_validated` | 186.5 M (1.20%) | 188.4 M (1.23%) | 123.1 M (0.82%) | 122.9 M (0.81%) | 125.7 M (0.83%) |
| `tier1_liveness_validate_plan` | 122.7 M (0.79%) | 37.0 M (0.24%) | 35.6 M (0.24%) | 36.0 M (0.24%) | 35.8 M (0.24%) |
| `ir_check_shape` | 35.2 M (0.23%) | 35.1 M (0.23%) | 34.5 M (0.23%) | 32.6 M (0.22%) | 32.5 M (0.21%) |
| `ir_check_graph` | inlined | inlined | inlined | inlined | inlined |
| `ir_check_instruction` | 57.6 M (0.37%) | 43.6 M (0.29%) | 39.7 M (0.26%) | 49.8 M (0.33%) | 41.5 M (0.27%) |
| `ir_check_joins` | 38.0 M (0.24%) | 38.4 M (0.25%) | 37.5 M (0.25%) | 38.4 M (0.25%) | 37.0 M (0.24%) |
| `ir_verify_path` | 17.1 M (0.11%) | 16.2 M (0.11%) | 17.7 M (0.12%) | 15.9 M (0.11%) | 15.7 M (0.10%) |
| **the issue's six** | **930.3 M (6.00%)** | **819.1 M (5.36%)** | **741.6 M (4.94%)** | **755.2 M (5.00%)** | **755.9 M (4.99%)** |
| **all nine** | **1043.0 M (6.72%)** | **917.3 M (6.01%)** | **836.5 M (5.57%)** | **859.3 M (5.69%)** | **850.1 M (5.61%)** |
| all user cycles | 15514 M | 15273 M | 15019 M | 15095 M | 15146 M |

The six functions' cycles fell 19% (930 M to 756 M over five compiles); their share of the compile fell from 6.0%
to 5.0%, which is still above the issue's goal.

## Whole compiles over code placements

`scripts/placements.sh`: `time-runs` (a Williams design, ten rounds after a warm-up) over both builds at four
placements of `main_unit_backend.c`'s code (`./build.sh shifts … main_unit_backend.c 0 1088 2176 3264`). Medians of
40 runs a build; the range is over the placements' comparisons (`timing/`).

| Comparison | Input | User cycles | Range over placements | Instructions |
| --- | --- | ---: | ---: | ---: |
| final against main | sqlite3.c | −1.48% (3025.5 M → 2980.6 M) | −1.73% to −1.27% | |
| final against main | lvm.c | −0.91% (112.4 M → 111.4 M) | −1.51% to −0.48% | |
| head4 against main | sqlite3.c | −1.57% (2992.6 M → 2945.6 M) | −1.76% to −1.47% | −1.89% |
| head4 against main | lvm.c | −1.00% (108.7 M → 107.6 M) | −1.54% to −0.10% | |
| head5 against head4 | sqlite3.c | +0.36% (2949.4 M → 2960.0 M) | +0.11% to +0.58% | +0.43% |

Wall times moved with the system time between holds and are in `timing/`; lvm.c's 35 to 51 ms compiles spread their
wall times by 4% to 22% over placements. The same executables read 1% apart between holds (main's sqlite3.c 2992.6 M
and 3025.5 M), so compare within a row.

## Dropped

- **Constants from a window of 16 loads, and the descriptors by permutes** (head5 against head4, above): 84% of
  sqlite3.c's batches have their constants within 16 indices of the lowest, which four loads and a permute serve; the
  rows' descriptor table is eight registers, which four permutes and two blends read. Together +0.36% cycles and
  +0.43% instructions over four placements, while `ir_check_rows`' own samples fell 2%.
- **Phis' and calls' operands proven by the dominance rules** (head4 and head5): `ir_check_dominance` went from
  215 M to 238 M cycles; for a two-input phi or a short call the gathers cost more than the exact check's loads.
  `test-ir`'s fixture for it (every operand of a ten-input phi and a 1- to 33-argument call) stays.
- **A first vector CFG builder** (head2, `patches/head2.patch`): each 16 rows' blocks by a search from the previous
  16's block chained the steps, and `ir_cfg_validated` rose from 187 M to 331 M cycles. A running sum of marks
  replaced it in head3.

## Correctness

- In the cloud container (a Sapphire Rapids Xeon with every AVX-512 feature `host_isa.h` names): `test-ir` (149,384
  checks; the frozen verdict digest `0xd883c2aaa526a5af` and use-list digest `0xe90ad4830146c42f` unchanged),
  `test-ir-simd`, `test-ir-lowering` (1,502,097), `test-ssa-ir` (2,946), `test-ir-optimize` (388,264),
  `test-ir-gvn`, `-licm`, `-unroll`, `-store-motion`, `-vectorize`, `test-tier1-liveness` (32,647),
  `test-tier1-cfg`, `-select`, `-pipeline` (3,958), `test-dataflow`, `test-dominators`: all pass. The `vector`
  target's ASan+UBSan and MSan builds of buster `939590a84` (head4 with its staging arrays zeroed; the final drops
  the dominance proof from it and nothing else) pass `test-ir`, `test-tier1-liveness`, `test-ssa-ir`,
  `test-tier1-pipeline` and `test-ir-lowering`, and CI's Clang Static Analyzer command, with the `vector` target's
  flags, finds nothing in `main.c`, `main_unit_backend.c`, `main_unit_checker.c`, `tier1_select_benchmark.c` and
  `tier1_model_measure.c`.
- Planted faults: ten in the liveness batch, seven in the constant test and block ends, seven in the CFG builder and
  six in the dropped dominance proof were each caught by the new fixtures or failed the test run, except faults that
  only made a batch stricter (its lanes then take the exact checks, with the same verdicts) and one bounds-only fault.
- The liveness batch proves 693,591 of sqlite3.c's 709,899 nodes (97.7%) and 16,783 of lvm.c's 17,112; a cross-check
  that ran each proven node through the exact checks found no disagreement and the same blocks.

## Reproducing

On benchpress, in a directory holding `main/` (a clone at `3c81242b7`) and `head5/` (the same with
`patches/final.patch` applied), each built with `env BUSTER_HOST_ARCH=znver5 ./build.sh shifts ../shifts-NAME
main_unit_backend.c 0 1088 2176 3264` under the lock: `scripts/objects.sh BASE HEAD LABEL`, `scripts/annotate.sh
COMPILER LABEL` and `scripts/placements.sh LABEL sqlite|lua 10 shifts-main shifts-final`. Each script takes the lock
for its own run.

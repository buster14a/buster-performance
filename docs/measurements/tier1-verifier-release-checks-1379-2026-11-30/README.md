# Tier 1's verifier: release compiles keep the load-bearing checks (#1379), 2026-11-30

[Issue 1379](https://github.com/buster14a/buster/issues/1379) asks for verification to be a few percent of a
`--tier1` compile with the load-bearing checks kept. Its first direction: keep the checks that later steps rely on
(the optimizer's result before planning), and verify the other stages' outputs under `--verify` and in tests. After
[the kernel changes](../tier1-verifier-intervals-1379-2026-11-30/) the six verifier functions were 4.38% of a
`--tier1` compile of sqlite3.c on main `eaa582836`, and what was left was the first check of each pass's new IR.
David chose that direction for what remains. `patches/release-checks.patch` is the change:

- A release compile still checks the lowering, promotion's input where it is an inline expansion or store motion's
  result, the optimizer's result before selection (shape, rows, CFG, joins, dominators and strict dominance) and the
  liveness plan.
- Promotion's output (shape, rows, CFG, joins, dominance) and the optimizer's input after threading, if-conversion,
  the operand sink and the other passes since promotion are checked only with `--verify`. c-testsuite's harness, the
  pipeline's tests and CI's `--tier1 --verify` compiles run that way. A release compile takes them as the passes left
  them; promotion still builds its output's CFG, unchecked, for the passes after it to borrow.

Timings and profiles are from the Ryzen 7 9700X (`benchpress`), CPU 2, under `exclusive.sh`, Release
`BUSTER_HOST_ARCH=znver5` builds (`scripts/shifts.sh`), inputs the frozen corpus's `sqlite3.c`
(`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0`) and Lua 5.4.8's `lvm.c`, `-c -w --tier1 --lanes=1`.

## The verifier's share

`perf record -e cycles:u -c 100003` of five sqlite3.c compiles a build (`scripts/profile.sh`, `profiles/`):

| function | main `eaa582836` | release checks |
| --- | ---: | ---: |
| `ir_check_rows` | 296.4 M (1.98%) | 219.7 M (1.49%) |
| `ir_check_dominance` | 185.6 M (1.24%) | 114.5 M (0.78%) |
| `ir_cfg_validated` | 102.0 M (0.68%) | 96.5 M (0.65%) |
| `tier1_liveness_validate_plan` | 39.2 M (0.26%) | 36.5 M (0.25%) |
| `ir_check_shape` | 33.6 M (0.22%) | 23.2 M (0.16%) |
| **the issue's six** | **4.38%** | **3.33%** |
| `ir_check_joins` | 39.8 M (0.27%) | 20.2 M (0.14%) |
| `ir_verify_path` | 17.0 M (0.11%) | 15.8 M (0.11%) |
| all user cycles | 14,979 M | 14,747 M |

What remains: the rows of the lowering, of inline expansions and of the optimizer's result; dominance with a tree of
promotion's input (which its SSA construction needs) and of the optimizer's result; the CFGs the passes build, the
promoted one now unchecked; the liveness plan.

## Whole compiles

`scripts/ab2.sh`: `time-runs`, a Williams design, ten rounds after a warm-up, over both builds at four placements of
`main_unit_backend.c`'s code (0, 1,088, 2,176 and 3,264 bytes), one hold (`timing/p1-vs-main2`). Medians of 40 runs:

| input | user cycles | over placements | instructions | wall |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c | **-1.77%** (2,923.6 M to 2,872.0 M) | -1.91% to -1.56% | 6,626.1 M to 6,517.0 M | -1.27% |
| lvm.c | -0.64% (111.5 M to 110.7 M) | -2.12% to +0.31% | 282.8 M to 279.6 M | noisy (60 ms runs) |

## Correctness

- Objects: sqlite3.c `66ed9fee…01a5` and lvm.c `0f611158…2341` from both compilers on the 9700X
  (`object-hashes.txt`); in the cloud container, all 34 of Lua 5.4.8's sources, SQLite's `shell.c` and `sqlite3.c`
  compile to main's objects with the change and with the change under `--verify`.
- In the container: `test-ir`, `test-ssa-ir`, `test-ir-optimize`, `test-ir-lowering`, `test-ir-gvn`, `test-ir-licm`,
  `test-tier1-pipeline` and `test-tier1-liveness` pass, `test-ir`'s frozen digests unchanged, and
  `test-checker-driver` passes (260,697 checks).
- `--verify` keeps every check, so CI's `--tier1 --verify` compiles (c-testsuite's harness passes `--verify`; the
  private-values, register-aggregates, ssa-ladder and vectorizer fixtures in `tools/ci/correctness.tests`) and the
  pipeline tests still verify each pass's output.

## Reproducing

On benchpress, a clone at `eaa582836` as `main2/` and one with `patches/release-checks.patch` applied as `p1/`, each
built with `scripts/shifts.sh TREE`: `scripts/ab2.sh main2 p1 LABEL` times both, `scripts/profile.sh COMPILER LABEL`
profiles one. Each takes the lock for its own run.

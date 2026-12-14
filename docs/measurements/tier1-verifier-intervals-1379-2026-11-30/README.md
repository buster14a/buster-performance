# Tier 1's verifier: packed dominator intervals, descriptor permutes and a borrowed CFG (#1379), 2026-11-30

[Issue 1379](https://github.com/buster14a/buster/issues/1379) asks for verification to be a few percent of a
`--tier1` compile while the load-bearing checks stay. On the base, main `df6b139e7`, the issue's six functions were
5.13% of a `--tier1` compile of sqlite3.c. This record covers three changes that took them to 4.34%, and two that
were measured and left out. The pull request carries three commits (`patches/r1-with-borrowed-cfg.patch` is their
code, without the documentation): the packed intervals (`head1`), the descriptor permutes (`rdd` is both), and the
borrowed CFG (`r1` is all three).

Every timing and profile is from the Ryzen 7 9700X (`benchpress`), CPU 2, under `exclusive.sh`, with Release
`BUSTER_HOST_ARCH=znver5` builds made there (`scripts/build.sh`, `scripts/shifts.sh`). Inputs: the frozen corpus's
`sqlite3.c` (`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0`) and Lua 5.4.8's `lvm.c`, compiled
`-c -w --tier1 --lanes=1`. Every compiler wrote the same objects in every run: sqlite3.c `09a381c7…1f69`, lvm.c
`0f611158…2341` (`object-hashes.txt`).

## Where the verifier's time went on main

`perf record -e cycles:u -c 100003` of five sqlite3.c compiles (`scripts/profile.sh`, `profiles/main-flat.report`):
`ir_check_rows` 2.18%, `ir_check_dominance` 1.66%, `ir_cfg_validated` 0.82%, `tier1_liveness_validate_plan` 0.24%,
`ir_check_shape` 0.23% (`ir_check_graph` is inlined): 5.13%. With `ir_check_instruction` 0.28%, `ir_check_joins`
0.26% and `ir_verify_path` 0.12%, 5.79%.

A census by call site (`census/`: `instrument2.py` wraps the verifier's functions in a Release build of main in the
cloud container and keys their calls and TSC ticks by the outermost verifier call's return address; `census2.py`
symbolizes them; `counters.patch` adds batch counters) found the same first checks of new IR the previous record
listed, and these per-batch facts on sqlite3.c (`census/sqlite-main-counters.txt`):

- the dominance check ran 255,702 batches with a tree; 213,618 of them (84%) had a use of an earlier block's value
  in their first operand column, which took a gather of the value's block and then two of that block's interval;
- 97% of the 283,681 row batches had a constant, 89% in both halves (two gathers of payload words a half); the
  constants tables held 1.15 M entries for 860 K constant rows;
- `perf annotate` put a quarter of `ir_check_dominance`'s samples on the first column's chained gathers, and about
  11% of `ir_check_rows`' right after the descriptor gather.

The ticks themselves moved by up to 2x between runs in the container (page faults of fresh arena pages count), so
only the counts are used.

## What changed, and its cycles

Profiles of five sqlite3.c compiles a build (millions of cycles; `profiles/`):

| function | main | head1 | rdd | r1 (the PR) |
| --- | ---: | ---: | ---: | ---: |
| `ir_check_rows` | 327.9 (2.18%) | 331.3 (2.21%) | 297.5 (1.98%) | 297.3 (1.97%) |
| `ir_check_dominance` | 250.3 (1.66%) | 187.5 (1.25%) | 188.0 (1.25%) | 187.9 (1.24%) |
| `ir_cfg_validated` | 123.5 (0.82%) | 128.8 (0.86%) | 131.4 (0.87%) | 100.5 (0.67%) |
| `tier1_liveness_validate_plan` | 36.5 (0.24%) | 38.0 (0.25%) | 42.9 (0.29%) | 39.7 (0.26%) |
| `ir_check_shape` | 35.1 (0.23%) | 30.1 (0.20%) | 34.1 (0.23%) | 30.7 (0.20%) |
| **the issue's six** | **5.13%** | **4.77%** | **4.62%** | **4.34%** |
| `ir_check_instruction`, `_joins`, `ir_verify_path` | 0.66% | 0.63% | 0.68% | 0.68% |

- **Packed dominator intervals** (`head1`): with a scratch arena, each dominance batch stores its instructions'
  intervals, entry and subtree end in 16 bits each, before it reads its earlier values' with one gather. A tree
  whose intervals don't fit 16 bits, or a call without scratch, keeps the block gathers.
- **Descriptor permutes** (`head3`'s change, in `rdd`): the 128-entry row descriptor table by four two-register
  permutes and three blends in place of a gather.
- **Borrowed CFG** (`head4`'s change, in `r1`): promotion's output check keeps the CFG it builds in the promotion's
  arena, and threading's and if-conversion's first rounds and LICM's and the optimizer's preparations borrow it while
  the function is the promoted one unchanged. `--verify` compares each borrow with a fresh graph.

## Whole compiles

`scripts/placements.sh`: `time-runs`, a Williams design, ten rounds after a warm-up, over both builds at four
placements of `main_unit_backend.c`'s code (0, 1,088, 2,176 and 3,264 bytes). Medians of 40 runs a build; the range
is over the placements' comparisons (`timing/`). Each row is one hold of the lock.

| comparison | input | user cycles | over placements | instructions |
| --- | --- | ---: | ---: | ---: |
| head1 against main | sqlite3.c | -0.69% | -0.95% to -0.39% | 6,639.1 M to 6,634.4 M |
| head1 against main | lvm.c | -1.08% | -2.35% to +1.04% | 282.7 M to 282.5 M |
| head3 against head2 (the descriptors) | sqlite3.c | -0.22% | -0.46% to -0.14% | |
| head3 against head2 | lvm.c | -0.33% | -0.68% to +0.37% | |
| rdd against main | sqlite3.c | **-1.07%** | -1.24% to -0.76% | 6,639.1 M to 6,638.4 M |
| rdd against main | lvm.c | -0.36% | -1.11% to +0.09% | |
| **r1 against main** | sqlite3.c | **-1.03%** | -1.13% to -0.89% | 6,639.2 M to 6,624.8 M |
| r1 against main | lvm.c | -0.53% | -4.62% to +2.39% | 282.7 M to 282.6 M |

r1 against main's wall time on sqlite3.c: -1.88% (-3.73% to -0.60%). Lua's hold for that row was noisy (main's
placements spread 4.6%).

### The borrowed CFG alone

| comparison | input | user cycles | over placements | instructions |
| --- | --- | ---: | ---: | ---: |
| head4 against head3 | sqlite3.c | +0.25% | +0.18% to +0.38% | 6,634.2 M to 6,620.6 M |
| head4 against head3 | lvm.c | +0.84% | +0.31% to +1.27% | 282.5 M to 282.5 M |
| r1 against rdd | sqlite3.c | +0.12% | -0.02% to +0.46% | 6,638.5 M to 6,624.8 M |
| r1 against rdd | lvm.c | +0.46% | +0.11% to +0.88% | 282.6 M to 282.6 M |
| r1n (kept, not lent) against rdd | sqlite3.c | -0.24% | -0.30% to -0.17% | 6,638.5 M to 6,638.3 M |
| r1n against rdd | lvm.c | -0.61% | -1.24% to -0.10% | 282.6 M to 282.6 M |
| r1 against r1n | sqlite3.c | +0.02% | -0.14% to +0.17% | 6,638.3 M to 6,624.8 M |
| r1 against r1n | lvm.c | +0.25% | -0.54% to +0.65% | 282.6 M to 282.6 M |

The first two holds read the change as a cost, though lvm.c ran the same instructions. `r1n`
(`patches/r1n-graph-kept-not-lent.patch`) keeps the graph in the promotion's arena and lends it to no pass: the
same instructions as `rdd`, and it read 0.24% and 0.61% faster; lending it then read +0.02% and +0.25%. These
builds differ by where an arena's arrays sit, which moves whole compiles by about half a percent on lvm.c either
way, and the same `rdd` executable read 0.4% apart in two holds (2,932.4 M and 2,943.9 M). What the lending does
measurably is 13.5 M fewer instructions and a fifth fewer `ir_cfg_validated` cycles on sqlite3.c.
`stalls/h1234-stalls.csv` (`scripts/stalls.sh`, six rotated rounds of main and head1 to head4 in one hold) has
dispatch-slot, store-to-load and L1 counters of the same compiles.

## Dropped

- **Constants' significant bits** (`head2`, `patches/head2-constant-bits.patch`): a table of each constant's
  highest set bit, eight constants a step by their halves' leading zeros, so that a batch takes one gather of
  those words in place of the payloads' four. `ir_check_rows` fell from 331.3 M to 284.7 M cycles, but the compile
  read +0.15% (-0.01% to +0.42%) on sqlite3.c and -0.08% on lvm.c against head1, with 2.5 M fewer instructions.
  Measured again on top of the pull request (`r2`, `patches/r2-constant-bits-on-r1.patch`, `timing/r2-vs-r1`):
  `ir_check_rows` 297.3 M to 275.2 M cycles, the six 4.34% to 4.18%, 4.3 M fewer instructions, and the compile
  -0.12% (-0.45% to +0.13%) on sqlite3.c and +0.13% (-0.51% to +0.95%) on lvm.c. Over the two holds it is no gain
  in whole compiles, so it is not in the pull request.

## Correctness

- In the cloud container (every AVX-512 feature `host_isa.h` names), native and CI's `vector` target builds of the
  branch: `test-ir` (183,348 checks; the frozen verdict digest `0xd883c2aaa526a5af` and use-list digest
  `0xe90ad4830146c42f` unchanged), `test-ir-simd`, `test-ssa-ir`, `test-ir-optimize`, `-gvn`, `-licm`, `-unroll`,
  `-store-motion`, `-vectorize`, `-sroa`, `-inline`, `test-ir-lowering`, `test-tier1-pipeline`, `-liveness`, `-cfg`,
  `-select`, `test-dataflow`, `test-dominators`: all pass.
- `test-ir` now also checks, on every fixture, that the verification that keeps its graph gives the verifier's
  verdict and keeps nothing where it fails, that the kept graph is the function's, and that the audit refuses it
  with any one of its five arrays written; `test-ir-optimize` compares the dominance check with and without the
  packed intervals.
- Objects: sqlite3.c and lvm.c identical to main's in every 9700X run; in the container, all 35 of Lua 5.4.8's
  sources and SQLite's `shell.c` compile to main's objects with the branch, and with the branch under `--verify`.
- Planted fault (`patches/planted-thread-writes-borrowed-graph.patch`): threading flips a bit of the graph it
  borrows. `--verify` stops sqlite3.c (`sqlite3_status64`) and lvm.c (`luaV_tonumber_`) with an internal compiler
  error at the first such function. A first planting, threading writing its phi positions into the borrowed graph
  as it did into its own, never fired on these inputs: every function where threading indexes phis is one it
  changes, which retires the graph.

## Reproducing

On benchpress, in a directory holding `main/` (a clone at `df6b139e7`) and one tree a patch (`git apply`), each
built with `scripts/shifts.sh TREE` under the lock: `scripts/ab2.sh BASE HEAD LABEL` times both on sqlite3.c and
lvm.c, `scripts/profile.sh COMPILER LABEL` profiles one, `scripts/objects.sh COMPILER LABEL` writes its objects. Each
takes the lock for its own run. The census: apply `census/counters.patch` to a tree at `df6b139e7`, copy
`census/prof1379.h` beside `ir.c`, run `instrument2.py TREE`, build Release, compile with `BUSTER_PROF1379=FILE`, and
symbolize with `census2.py COMPILER FILE`.

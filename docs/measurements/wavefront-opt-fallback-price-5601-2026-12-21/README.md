# What the Cytron fallback of #5601 would cost (9700X, 2026-12-21)

[buster#5601](https://github.com/buster14a/buster/issues/5601) plans structured single-pass SSA for functions
without a `goto` and keeps Cytron finalization for the rest, inside a finalization budget of 6.5 M `cyc:u` on
`sqlite3.c` (7.78 M under the 40.0 M hard gate). This record prices that fallback before anything is built.

**Result: the fallback alone is over the budget.** Finalizing only SQLite's 115 functions with a label costs
**11.3 M `cyc:u`** when it is the only finalization in the run, and **8.6 M** as their share of a run that
finalizes everything. Both are above 6.5 M and above 7.78 M with the structured path at zero cost.
`sqlite3VdbeExec`, the one irreducible function, costs 3.7 M alone.

## Setup

- buster `611c174` plus [`finalize-only.patch`](finalize-only.patch): a run-time filter in `wf_opt_b1_test`
  (`--finalize-only labels|nolabels|fn=NAME|labels-except=NAME`) that finalizes one group of functions and skips
  the others, as `--skip-finalize` skips all. Measurement only; not proposed for the repository.
- One binary per placement (`.text` and the hot sections shifted by 0, 512 and 1024 B, as in
  [the B1 bake-off](../wavefront-opt-b1-5523-2026-12-20/README.md)), CI clang 23.1.4, `-O3 -march=znver5`,
  CPU 2, `sqlite3.c` 3.53.2 (547,819 body tokens, 2,544 functions), `--no-verify`.
- Seven arms of the same binary, interleaved, order rotated each round, 15 rounds, two event passes, one lock
  hold per placement ([`run5601.sh`](run5601.sh)); every run exited 0. Each cost is the arm minus the skip-all
  arm of the same round; the figure is the median of the three placements' medians
  ([`analyze.py`](analyze.py), [`analysis.txt`](analysis.txt)).
- `exclusive.sh` listed no busy process in any hold (`raw/exclusive_p*.err` hold only the wait lines).
  `raw/env_p0.log` also has the three-round pilot's entry.

## Finalization by function group

| Group finalized | Functions | IR insts | `cyc:u` (0 / 512 / 1024 B) | Median | `insns:u` | `bmiss:u` | `cyc:k` | L1I misses |
|---|---:|---:|---|---:|---:|---:|---:|---:|
| All | 2,544 | 282,115 | 30.18 / 29.71 / 30.59 | **30.18 M** | 46.18 M | 551 K | +5.70 M | 264 K |
| With a label | 115 | 79,870 | 11.55 / 11.23 / 11.34 | **11.34 M** | 15.63 M | 175 K | +4.12 M | 33 K |
| Without a label | 2,429 | 202,245 | 21.55 / 21.03 / 21.81 | **21.55 M** | 30.64 M | 390 K | +4.17 M | 244 K |
| `sqlite3VdbeExec` | 1 | 14,742 | 3.68 / 3.68 / 3.30 | **3.68 M** | 4.37 M | 30 K | +3.06 M | 7 K |
| With a label, not `sqlite3VdbeExec` | 114 | 65,128 | 7.78 / 7.74 / 7.76 | **7.76 M** | 11.52 M | 146 K | +3.39 M | 35 K |
| Control: skip-all minus skip-all | 0 | 0 | -0.32 / -0.49 / -0.57 | -0.49 M | 0.00 M | -1 K | -0.20 M | -1 K |

The skip-all arm itself is 70.75 M `cyc:u`. The filter's groups match the M0 census exactly (115 functions,
11,851 blocks, 79,870 IR instructions).

## Reading it

- **Noise floor.** The second skip-all arm reads 0.3 to 0.6 M below the first in every placement, so a
  difference under about 0.5 M `cyc:u` means nothing here.
- **The groups do not add up in cycles.** "With" plus "without" is 32.89 M against 30.18 M for all, with the
  same instructions (46.27 M against 46.18 M) and branch misses (565 K against 551 K). The labelled functions
  therefore cost 11.34 M when finalization runs 115 times among 2,544 lowerings, and 30.18 - 21.55 = 8.63 M as
  their share of a run where finalization is already warm. A fallback batched at the end of the unit, as #5601
  proposes, should land nearer the second figure; one interleaved with lowering, nearer the first.
- **Kernel cycles are mostly a fixed cost.** One function finalized adds 3.06 M `cyc:k`; all 2,544 add 5.70 M.
  #5601's +4.0 M `cyc:k` allowance is spent by the first finalized function unless the arena changes.
- **Cost follows IR instructions, not phi inputs.** `sqlite3VdbeExec` holds 56% of SQLite's incoming phi values
  and 5% of its IR instructions, and takes 12% of finalization. Per IR instruction: 107 `cyc:u` over all
  functions, 119 for the 114 other labelled ones, 250 for `sqlite3VdbeExec`.
- **Branch misses** explain 4.5 to 6.1 M of the labelled group's 11.3 M at 25.6 to 35 cycles each.

## Against #5601's budget

| | `cyc:u` |
|---|---:|
| Finalization target (all functions) | 6.5 M |
| Left under the 40.0 M hard gate after 4.22 M capture and 28.0 M lowering | 7.78 M |
| Fallback for the 115 labelled functions, measured | 8.6 to 11.3 M |
| Fallback for `sqlite3VdbeExec` only, measured | 3.7 M |

What the labelled functions are ([`goto_functions.csv`](goto_functions.csv): the M0 census's goto counts joined
with a B1 dump at `61e5062`; its group totals equal this run's):

| Gotos | M0 control flow | Functions | IR insts |
|---|---|---:|---:|
| Forward only | acyclic | 33 | 7,676 |
| Forward only | reducible cyclic | 71 | 49,124 |
| Some backward | acyclic or reducible cyclic | 10 | 8,328 |
| Some backward | irreducible (`sqlite3VdbeExec`) | 1 | 14,742 |

104 of the 115 use `goto` only forwards (71% of the group's IR instructions). If the structured path took
forward gotos as it takes `break`, the fallback would shrink to 11 functions: 3.7 M measured for
`sqlite3VdbeExec`, plus about 1.0 M for the other ten at 119 `cyc:u` per IR instruction. That second figure is
an estimate, not a measurement.

## Limits

- `sqlite3.c` only. The M0 census gives goto functions 13 to 37% of the operations in the other corpora.
- `611c174`, not the bake-off's revision: finalization read 31.97 M there and 30.18 M here.
- Whole-process `perf stat` differences, 15 rounds a placement. No batched-fallback arm was built; the 8.6 M
  figure is a subtraction, not a run.

## Reproduce

On benchpress, from a directory holding a `611c174` tree with the patch applied as `tree/`:

```sh
EXCLUSIVE_OWNER=NAME ~/buster-fast-bench/exclusive.sh ./build5601.sh
EXCLUSIVE_OWNER=NAME ~/buster-fast-bench/exclusive.sh ./run5601.sh 0 15
EXCLUSIVE_OWNER=NAME ~/buster-fast-bench/exclusive.sh ./run5601.sh 512 15
EXCLUSIVE_OWNER=NAME ~/buster-fast-bench/exclusive.sh ./run5601.sh 1024 15
python3 analyze.py .
```

`meta/` has the compiler, kernel, patch hash and binaries' SHA-256.

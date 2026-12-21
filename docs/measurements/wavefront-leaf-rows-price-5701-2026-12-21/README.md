# What the optimizing path's leaf rows cost (buster#5701, gate 1; 9700X, 2026-12-21)

Gate 1 of [buster#5701](https://github.com/buster14a/buster/issues/5701). The
[compact-facts census](../wavefront-compact-facts-census-2026-12-21/README.md) found that 27.8% of `sqlite3.c`'s
optimizing-IR rows are leaves (constants, symbol addresses, frame slots, undefined values) written for one reader,
and proposed an operand word that carries the constant so that the row is never written. Before building it, the
gate asks what those rows cost in the three stages that handle them, B1 (78.39 M `cyc:u`), K-LiveDCE (14.48 M) and
K-Match (11.04 M), 104 M together, and stops the design if the answer is under 5% (5.2 M). Measurement only, with
disposable harness switches; no engine change.

**Result: the leaf rows cost 1.0 M to 1.2 M cycles measured by adding and removing them, 2.1 M to 2.3 M with
K-Match's shared code charged to them by row count, and at most 3.3 M with every bound taken at its high end:
1.0% to 3.2% of the 104 M, under the gate's 5%. By the gate's own rule the operand-word design of #5701 stops
here.**

| stage (`sqlite3.c`, 282,115 rows, 78,392 leaves) | cycles today | a leaf row costs | all leaf rows | how it was measured |
| --- | ---: | ---: | ---: | --- |
| B1, lowering and SSA finalize | 73.0 M (+4.2 M Opt-1) | 5.2 to 8.0 cyc | 0.41 M to 0.62 M | 72,771 rows not written (tagged operand) |
| the same, upper bound | | 17.9 to 20.5 cyc | 1.40 M to 1.61 M | 72,758 rows written twice |
| K-LiveDCE | 14.42 M | 5.15 cyc | 0.40 M | 72,758 rows written twice |
| K-Match, a row that exists | 11.10 M | 2.29 cyc | 0.18 M | 72,758 rows written twice |
| K-Match, folding a leaf into its reader | | 3.0 cyc a fold | at most 0.15 M | samples in the fold helpers, 48,471 leaf folds of 96,084 |
| K-Match, visiting a leaf that needs a register | | at most 38 cyc | at most 0.96 M | 25,468 of 161,434 visited rows, shared code by row count |
| **sum, measured rows only** | 102.8 M | | **0.99 M to 1.21 M (1.0% to 1.2% of 104 M)** | |
| **sum with K-Match's two estimates** | | | **2.10 M to 2.32 M (2.0% to 2.2%)** | |
| **sum with B1's upper bound as well** | | | **at most 3.30 M (3.2%)** | |

An average row costs B1 260 cycles, K-LiveDCE 51 and K-Match 39. A leaf row costs 5 to 8, 5 and 2: 28% of the rows,
1% to 3% of the cycles.

## Why they are cheap, in instructions and mispredicts

| per row | B1 `insns` | B1 `bmiss` | K-LiveDCE `insns` | K-LiveDCE `bmiss` | K-Match `insns` | K-Match `bmiss` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| every row, average | 561 | 3.76 | 98.7 | 0.83 | 76.6 | 0.69 |
| a leaf row (removed in B1, doubled in B2) | 41.9 to 44.6 | -0.04 | 6.0 | 0.08 | 0.65 | 0.04 |

- B1's 3.76 mispredicts a row are 96 to 132 of its 260 cycles a row at 25.6 to 35 cycles each. A leaf row has
  none: it is two 16-byte stores in lowering (13.3 to 16.0 instructions) and a vector copy, a renumber and an operand
  remap in the finalize (28.7 instructions, the same in both harnesses and in both directions). 42 to 45
  instructions at 5 to 8 cycles is the wide, store-bound work Zen 5 runs under the stalls of the rows around it.
- K-LiveDCE never visits a leaf: its marking loop walks rows that have an operand (`u0_bits`), and a reader's
  operand costs the same increments whether it names a row or the sentinel. What a leaf pays is the row-wide
  vector passes (the bit columns, the popcounts): 6.0 instructions.
- K-Match walks set bits of `match_bits`; a folded leaf's bit is cleared by its reader and the row is never
  visited. 0.65 instructions a row.

## What the three stages do with the leaves

Counts on the stock dump (`summary/kmatch_counts.txt`, a counting build, `scripts/kmatch_count.patch`):

| | rows | visited by K-Match | folded into a reader |
| --- | ---: | ---: | ---: |
| `ICONST` | 70,709 | 22,464 | 48,055 |
| `SYMADDR`, `UNDEF`, `FCONST` | 6,643 | 2,017 | 363 |
| `ALLOCA` (frame slots) | 1,040 | 987 | 53 |
| every other row | 203,723 | 135,966 | 47,613 |

A third of the constants are not folded: a call argument, a phi input, a returned value or a wide store needs
them in a register, and K-Match visits the row and pushes a `MOV_RI`. An operand word would move that push into
the reader; it would not remove it. Of the at most 0.96 M charged to those visits, the push itself and the
`ICONST` case (0.31 M) stay in any design, so the most the design could remove from K-Match is 0.18 + 0.15 + 0.65
= 0.98 M, and from all three stages 1.8 M to 2.0 M.

The gate's wording asks for a split into leaf, tree temporary and other. Only the leaf price decides the gate and
only leaves can be added or removed without changing the program; the cycles of tree temporaries against other
rows were not split. The counts are above: K-Match folds 47,613 non-leaf rows and visits 135,966.

## Sharing constants instead loses

Mode 1 reuses a constant already emitted in the same run of the same block: valid IR, 5,304 rows fewer (7.5% of
the constants).

| stage | cycles | `insns` | `bmiss` |
| --- | ---: | ---: | ---: |
| B1 | +1.63 M (1.48 to 1.78) | +1.71 M | +23.9 K |
| K-LiveDCE | -0.03 M | -0.03 M | 0 |
| K-Match | +0.07 M (0.05 to 0.10) | -0.16 M | +3.0 K |
| K-RA | +0.23 M (0.20 to 0.29) | +0.28 M | +7.0 K |

The lookup costs B1 more than 300 cycles for each row it saves, and a shared constant has two readers: K-Match's
`--use_cnt == 0` test stops being always true and K-RA gets a longer range. Removing 2,309 visits and 2,869 folds
made K-Match slower.

## Method

- **Host.** `benchpress`, Ryzen 7 9700X, `performance` governor, Linux `6.18.50-2-lts`, perf `7.2.9`, every build
  and run under `exclusive.sh`, `taskset -c 2`. Clang 23.1.4 (`7a941dfb`),
  `-O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -g -Wall -Wextra -Wno-unused-function -Werror`, the B1 and B2
  records' line. buster `611c17495aafbdc0ec5219985fb8a48e609147db`.
- **The switch.** One binary, `WF_B1_LEAF_MODE` read once at start (`scripts/harness1.patch`,
  `scripts/harness2.patch`), in B1's three emitters of `ICONST` and `SYMADDR`:
  - 0: stock.
  - 1: a constant already emitted in the current run of the current block is reused. Valid IR, verifier clean.
  - 2: no row is written; the reader's operand is a tagged word `0x80000000 | type << 24 | sequence`, the type read
    from the word. 72,771 rows fewer (70,518 `ICONST`, 2,253 `SYMADDR`), every one of sqlite3's 2,544 functions
    lowered and finalized, clean under AddressSanitizer. The IR is not valid, so this mode times B1 only. It is
    the counterfactual of #5701's operand word for B1: the finalize remaps a tagged operand through the branchless
    path that maps an absent one.
  - 3: every such row is written twice, the first copy with no reader. Valid IR, verifier clean, 72,758 rows more;
    B2 reports the same 268,460 live rows and the same 260,023 machine operations from it as from the stock dump.
- **B1.** `wf_opt_b1_test --file sqlite3.c` with `--fe-only`, `--skip-finalize --no-verify` and `--no-verify`, the
  B1 record's three modes, `perf stat` of the whole process, `cycles:u,instructions:u,branches:u,branch-misses:u`.
  Arms: the unpatched binary, and modes 0 to 3 of the patched one. A delta is an arm's run minus mode 0's run of the
  same mode in the same round; intervals are a percentile bootstrap of the median over rounds.
  - Harness 1 (`out/b1_runs.tsv`, `out/b1_runs2.tsv`, 52 rounds): the four modes inline in the emitter. Mode 0 is
    1.30 M cycles and 1.41 M instructions above the unpatched binary.
  - Harness 2 (`out/b1v2_runs.tsv`, `out/b1v2_runs2.tsv`, 62 rounds): modes 1 and 3 out of line, each round in a
    fresh random order. Mode 0 is 0.52 M cycles and 0.67 M instructions above the unpatched binary. Its dumps are
    byte-identical to harness 1's in all four modes.

  | 72,771 rows removed (mode 2) | cycles, all of B1 | lowering only | `insns` | `bmiss` |
  | --- | ---: | ---: | ---: | ---: |
  | harness 1 | -0.58 M (-0.72 to -0.41) | -0.35 M (-0.49 to -0.11) | -3.25 M | +3.0 K |
  | harness 2 | -0.38 M (-0.71 to -0.01) | -0.39 M (-0.58 to -0.06) | -3.05 M | +3.2 K |

  | 72,758 rows added (mode 3) | cycles, all of B1 | lowering only | `insns` | `bmiss` |
  | --- | ---: | ---: | ---: | ---: |
  | harness 1 | +1.49 M (1.35 to 1.57) | +0.62 M (0.40 to 0.72) | +4.49 M | +5.8 K |
  | harness 2 | +1.30 M (0.96 to 1.73) | +0.63 M (0.25 to 1.05) | +5.56 M | +5.0 K |

  Mode 3 is an upper bound: its second copy goes through a call (33 to 48 instructions in lowering against 13 to
  16 removed by mode 2).
- **B2.** `wf_opt_b2_test --dump D` with `--load-only`, `--kernel live`, `--kernel match`, `--kernel all`,
  `--iters 10 --quiet`, on the dumps of modes 0, 1 and 3; a kernel is a mode minus the mode before, over 10; 21
  rounds (`out/b2_runs.tsv`). The stock dump reproduces the B2 record: K-LiveDCE 14.42 M (14.48 M there), K-Match
  11.10 M (11.04 M), K-RA 22.38 M (22.64 M).

  | 72,758 dead leaf rows added | cycles | a row | `insns` | `bmiss` |
  | --- | ---: | ---: | ---: | ---: |
  | K-LiveDCE | +0.375 M (0.353 to 0.394) | 5.15 | +0.438 M | +5.6 K |
  | K-Match | +0.167 M (0.132 to 0.183) | 2.29 | +0.048 M | +2.8 K |
  | K-RA (not in the 104 M) | +0.157 M (0.115 to 0.201) | 2.16 | +0.086 M | +1.1 K |
  | the harness's dump load and AoS-to-SoA copy | +2.99 M | 41.1 | +2.80 M | +0.8 K |

  Mode 1's 5,304 rows fewer give K-LiveDCE 5.35 cycles a row, the same price from a dose 14 times smaller.
- **K-Match's reader side** cannot be measured by adding rows. IBS op samples in cycle mode
  (`perf record -e ibs_op// -c 100003`, 300 iterations of `--kernel match` on the stock dump, 19,567 samples in
  K-Match's symbols, `summary/sites_match.tsv`): the fold helpers hold 2.63% of them, the main loop and its switch
  14.41%, `wf_b2_soa_push_m` 12.22%, the `ICONST` case 0.88%, and 22.75% have no source line. Leaves are 48,471 of
  the 96,084 folds and 25,468 of the 161,434 visited rows; the table charges them those shares of the fold
  helpers, and of the loop, the push and the code without a line.

## Limits

- **`sqlite3.c` only**, the unit the gate names.
- **`ICONST` and `SYMADDR` are 92.8% of the leaf rows.** The 4,311 `UNDEF` rows (written by the SSA finalize),
  1,040 frame slots and 79 `FCONST` rows are priced at the same cycles a row. Frame slots are defined in the
  entry block and read from every block, so each read is a cross-block use in K-LiveDCE; that part is not priced.
  They are 2.8% of the references.
- **K-Match's two reader-side rows are estimates**, not ablations: samples by source line, shared code divided by
  row count, and a fifth of K-Match's samples with no line. They are stated as upper bounds, and the verdict holds
  with K-Match's whole proportional share (15.8% of 11.10 M, 1.75 M) in place of the visits' 0.96 M: 2.9 M to 4.1 M,
  2.8% to 3.9%.
- **The switch is not free.** Deltas are taken inside one binary; the unpatched arm shows what the switch costs
  (1.30 M and 0.52 M cycles) and that the two harnesses agree on the leaf price.
- **Harness 1's order** was a rotation, so each configuration always followed the same one, and the run after a
  change of binary read 0.4 M high in `--fe-only`. Stage splits that subtract `--fe-only` carry that; the table
  uses same-mode deltas, and harness 2 shuffles every round.
- **The dumps are this commit's** (`logs/sha256.txt`; the stock dump is `41f9535e…`, the B2 record's
  `sqlite3.wfir` was `92757061…` from an older commit, with the same 282,115 rows).

## Files

- `summary/b1_harness1.tsv`, `summary/b1_harness2.tsv`, `summary/b2.tsv`: medians, stages and paired deltas with
  intervals (`scripts/analyze.py`). `summary/sites_match.tsv`, `summary/sites_live.tsv` (`scripts/sites.py`).
  `summary/kmatch_counts.txt`.
- `out/`: every run (`*_runs*.tsv`), the load and process list at the start and end of each hold (`*.env.log`),
  the IBS reports by symbol and by source line.
- `logs/`: build and dump logs with each mode's counters, row counts by opcode (`ophist.txt`), SHA-256 of the
  binaries and dumps, the queue logs.
- `scripts/`: the two harness patches against buster `611c174`, the counting patch, `ophist.c`, the build,
  measurement and queue scripts as run on the 9700X (`common.sh` has the paths), the analysis.
- `SHA256SUMS`.

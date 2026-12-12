# The optimizing path's design (buster#4964): second ceilings and a loop census

Measurements behind the rewrite of [buster#4964](https://github.com/buster14a/buster/issues/4964) on 2026-12-12, after
[its review](../wavefront-opt-review-2026-12-12/README.md). The ceilings here are the ones the review had not built.

Taken 2026-12-12 on the Ryzen 7 9700X (`benchpress`), pinned to CPU 2, each run under `exclusive.sh` (no other busy
process was listed), Linux 6.18.50-2-lts, governor `performance`, boost on. The staged Clang 23.1.4 (`7a941dfb`) at
`-O3 -march=znver5` built the plain loops and the hand-written ones alike. User cycles by `perf_event_open`, one event,
running 100.00% of the time it was enabled. Three runs of each section; a cell is the median, with the range in
parentheses where the runs differ by more than 2% (`ceilings/summary.txt`, from `ceilings/runs/`). `main.c` compares
each hand-written form's bytes with the plain loop's before it times them.

## 1. Strict floating sums with their order kept

Peak with fused multiply-add: 64 flops a cycle for `float`, 32 for `double`.

| loop | size | plain loop | hand-written | plain / hand |
| --- | --- | ---: | ---: | ---: |
| matrix product, `float`, fused, no allocation | n = 96 | 1.12 flops/cycle | 62.2 | 55.7 |
| | n = 100 | 1.09 | 46.7 (38.1 to 47.0) | 42.9 (35.0 to 43.2) |
| | n = 480 | 0.58 | 55.7, k in blocks of 64 | 95.6 |
| | n = 500 | 0.58 | 50.8, blocks of 64 | 87.8 |
| | n = 960 | 0.52 | 63.0, one block (62.7 at 128) | 120.1 |
| | n = 1,000 | 0.54 | 60.3, one block (60.1 at 128) | 112.5 |
| the same with `-ffp-contract=off` | n = 480 | 0.96 | 34.5 | 36.2 |
| | n = 960 | 0.92 | 60.3 | 65.8 |
| matrix product, `double`, fused | n = 480 | 0.57 | 21.1 | 37.2 |
| | n = 960 | 0.49 | 25.4 | 51.8 |
| FIR filter, 4,096 outputs | 16 taps | 2.00 | 30.5 | 15.3 |
| | 64 taps | 1.45 | 30.9 | 21.3 |
| | 256 taps | 0.68 | 31.0 | 45.7 |
| matrix times vector, eight scalar chains | n = 480 | 0.58 | 1.84 | 3.2 |
| | n = 960 | 0.54 | 1.80 | 3.4 |

- **Every row has the plain loop's bits.** The matrix kernel is 6 rows by 32 columns of chains (6 by 16 for `double`)
  read straight from the operands: no packing and no buffer. Blocking `k` keeps each sum's order because a block
  after the first starts from `c`'s partial sums.
- **Edges are masked.** With plain loops for the last rows and columns, n = 100 ran at a fifth of this (in the
  container); with masked loads and stores for the last columns and a shorter tile for the last rows it is 73% of
  the peak.
- **A FIR filter vectorizes across outputs**, whose inputs are contiguous. **Matrix times vector does not**: its rows
  are not contiguous across the outer loop, so the chains stay scalar and the gain is the number of chains two
  multiply-add units keep busy.

## 2. Table CRC-32 by carry-less multiplication

Raw state in and out, as the table loop; checked equal at every length from 0 to 1,200 and at 100,000.

| bytes | table loop, cycles/byte | folded | table / folded |
| ---: | ---: | ---: | ---: |
| 16 | 8.00 | 2.68 | 3.0 |
| 64 | 8.00 | 1.03 | 7.8 |
| 256 | 8.00 | 0.358 | 22.4 |
| 1,024 | 8.00 | 0.114 | 70.3 |
| 4,096 | 8.00 | 0.0668 | 119.7 |
| 65,536 | 8.00 | 0.0631 | 126.9 |

The fold constants are x^n mod P, derived in `hand.c` and checked against the published 128-bit pair. Four 64-byte
registers fold 256 bytes a step; under 256 bytes one 128-bit register folds 16; under 16 the table runs.

## 3. Compaction of other widths, and larger tables

| loop | input | plain loop | hand-written | plain / hand |
| --- | --- | ---: | ---: | ---: |
| compaction, `uint8`, 65,536 elements | 50% kept | 13.71 cycles/element | 0.049 | 280.0 |
| | 10% | 3.79 | 0.048 | 79.5 |
| | 1% | 1.05 | 0.045 | 23.5 |
| compaction, `uint64` | 50% | 13.74 | 0.389 | 35.3 |
| | 10% | 3.77 | 0.372 | 10.1 |
| | 1% | 1.13 | 0.367 (0.366 to 0.562) | 3.1 (2.0 to 3.1) |
| table of 64 bytes, 4,096 bytes | | 1.049 cycles/byte | 0.0196 | 53.5 |
| table of 256 bytes | | 0.899 | 0.0322 | 28.0 |

## 4. A census by clang's own remarks

`census/census.py` counts the loop vectorizer's remarks by reason, one a loop
(`-Rpass=loop-vectorize -Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize`).

| | `sqlite3.c` (Clang 23.1.4, on the 9700X) | buster's `main.c` (Clang 23.1.8, in the container) |
| --- | ---: | ---: |
| loops with a remark | 2,252 | 3,005 |
| vectorized | 50 | 86 |
| strict floating sum ("cannot prove it is safe to reorder") | 0 | 1 (`tier1_programs_measure.c:730`) |
| not countable (early exits, `while`) | 321 | 207 |
| a value carried out of the loop | 635 | 379 |
| memory dependence | 33 | 85 |
| a call in the loop | 738 | 1,200 |
| the cost model says no | 50 | 35 |
| other | 425 | 1,012 |

The floating reason marks T1's candidates exactly. The other classes are upper bounds: each transform's own recognizer,
in report-only mode, is the census that counts.

## Files

- `issue-4964-body.md`: the body as published; `check_body.py` recomputes its arithmetic.
- `ceilings/`: `plain.c`, `hand.c`, `main.c`, `build.sh`, `run.sh`, `runs/`, `summarize_runs.py`, `summary.txt`,
  `run.log`. The binary's SHA-256 begins `0fe7acce283ed21b`; the working tree is
  `~/buster-fast-bench/4964-design-claude/` on benchpress.
- `census/`: `census.py`, the two remark files (`xz`) and their counts.

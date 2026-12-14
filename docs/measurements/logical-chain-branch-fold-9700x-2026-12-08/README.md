# A chain of `||` comparisons with constants, before and after the branch folds' memo, on the 9700X (2026-12-08)

The 9700X measurement that buster#4414's "done when" asks for. The fix is buster#4516: a memo of the unobserved
branch-fold walks, kept for one pass of the common warnings. `logical-chain-branch-fold-2026-12-07` has the
container measurements that found the cliff.

- **Trees:** before is buster `3611296b1` (#4516's base); after is `9a0f4667a` (#4516's merge into main).
- **Build:** each tree was built with `./build.sh --config Release` and the 9700X's staged clang 23.1.4
  (`scripts/build.sh`). The compilers' SHA-256 are in `results/receipt.txt`.
- **Host:** benchpress, a Ryzen 7 9700X running Linux 6.18.50.
- **Runs:** each run is pinned to CPU 2 (`taskset -c 2`), and each tree's table was taken in one hold of the 9700X
  lock (`scripts/measure.sh`).

## Method

- **Inputs:** one function whose value is a left-associative chain of N operands. `eqN.c` is
  `a == 0 || ... || a == N-1`, the cliff. `sumN.c` is `a == b + 0 || ... || a == b + N-1`, the issue's reference,
  which no rule may decide. Each file's SHA-256 is in `results/receipt.txt`, and `scripts/measure.sh` generates
  them.
- **check-program:** the milliseconds `--time-stages -fsyntax-only` reports for the stage, best of 5.
- **Wall times:** of the whole process in microseconds, best of 5, for `-fsyntax-only`, `--no-tape -c` and `-c` (the
  tape path).
- **eq32000 before:** one run each, at 3.3 s a run.
- **Load:** the busiest processes and `/proc/loadavg` are at the head and foot of each table. The first hold (after)
  began as another session's build released the lock, so its load average starts at 4.7. Its process list shows
  nothing else running.

## Results

check-program (ms):

| N | `a == K` before | `a == K` after | `a == b + K` after |
| ---: | ---: | ---: | ---: |
| 1,000 | 96.6 | 0.216 | 0.137 |
| 4,000 | 404.4 | 0.598 | |
| 8,000 | 815.6 | 1.206 | 1.093 |
| 16,000 | 1,636.3 | 2.440 | 2.035 |
| 32,000 | 3,276.1 | 4.689 | |

Whole process, `-fsyntax-only` / `--no-tape -c` (ms):

| N | `a == K` before | `a == K` after | `a == b + K` after |
| ---: | ---: | ---: | ---: |
| 8,000 | 818.5 / 820.5 | 4.1 / 6.2 | 5.3 / 7.6 |
| 16,000 | 1,640.8 / 1,641.8 | 7.6 / 10.9 | 9.8 / 14.5 |
| 32,000 | 3,302.1 / 3,302.1 | 14.4 / 20.6 | |

- **Before:** check-program paid 0.10 ms an operand, linear past 64 operands, as the issue found.
- **After:** it pays 0.15 µs an operand. At 16,000 operands the `a == K` chain spends 1.2 times what the `a == b + K`
  chain does in check-program (2.44 against 2.04 ms), against 800 times before. Its whole compile is faster than the
  reference's: the reference has twice the nodes.
- **Unchanged:** the `a == b + K` chain and the tape path (`-c`) are the same before and after, within noise.

## Limits

- **No hardware counters:** wall times only.
- **No other corpus:** only these chains were measured. The fix's answers are checked by buster's
  `--branch-truth-census` (the memo's answers must equal the walk's), not here.

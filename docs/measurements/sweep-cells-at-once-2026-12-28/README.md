# Can a sweep time four cells at once?

`wf_bench --sweep` times one cell (a corpus at a pad) at a time on CPU 2 of the Ryzen 7 9700X. Each hold of the lock waits
for a whole lap of the line, so fewer holds would shorten a sweep more than anything else. This tries four cells at once, on
CPUs 2 to 5 with their siblings idle, both builds of a cell on the same core as today.

**No. It would let real slowdowns through, so the gate stays as it is.** Two equal builds read as close to each other four at once as
alone for the three biggest programs, which looked promising. But of 20 cells of slowed compilers that read over 1% alone, 3 read
below 1.005 four at once, one of them 1.0124 alone and 1.0026 beside others. The [planted slowdowns](#planted-slowdowns) are below.

## Two equal builds

| Corpus | Alone: spread | Alone: worst | Four at once: spread | Four at once: worst | Alone, 8 pads | Four at once, 8 pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| lnk | 0.120% | 1.0017 | 0.045% | 1.0007 | 32.3 s | 12.8 s |
| raddbg | 0.139% | 1.0012 | 0.103% | 1.0012 | 72.7 s | 27.1 s |
| musl1336 | 0.171% | 1.0023 | 0.173% | 1.0038 | 61.0 s | 23.7 s |
| radbin | 0.224% | 1.0012 | 0.337% | 1.0049 | 23.2 s | 11.5 s |
| sqlite3 | 0.261% | 1.0067 | 0.394% | 1.0082 | 19.6 s | 8.6 s |
| shell | 0.146% | 1.0015 | 0.140% | 1.0002 | 8.3 s | 3.6 s |
| lua33 | 0.148% | 1.0021 | 0.323% | 1.0017 | 16.3 s | 7.0 s |
| ctest220 | 0.122% | 1.0024 | 0.469% | 0.9994 | 7.2 s | 2.9 s |

- **Spread** is the standard deviation of the eight pads' ratios of two equal builds. "Alone" is the
  [`buster-cc` control of December 27](../benchpress-clocks-6528-2026-12-27/controls/64037b9b36656297/report.md), "four at once" is `equal-four`
  here, with the base of a real sweep as both builds (three pads of ctest220 only, whose mean read 0.9927).
- **The times** are of the real sweep `7b516efd03a4daf7` alone (its samples), and of both runs here divided by four.
- **The real sweep, again.** 60 of its 64 cells, four at once, against its own samples: the corpora's means agree within 0.2%, and
  single cells differ by 0.37% (standard deviation), 1.07% at most. One cell read 1.0126 (ctest220 at 528) where it had read 1.0029.
- **A program runs 1.32 times as long** beside three others, and a cell needed 22 rounds instead of 17 to be clear.
- Two of 61 cells were rejected because a sibling was over 2% busy. Holds ended at 95 s, before the last cells.

With lnk, raddbg and musl1336 four at once and the rest alone, all 64 cells would take about 138 s instead of 241.

## Planted slowdowns

Three compilers with a slowdown of a different kind each (`plant.py`), against the same base, at pads 0, 1056, 2112 and 3168: first alone
on CPU 2, and in later holds four at once on CPUs 2 to 5. The mean over a program's cells that ran both ways:

| Slowdown | Program | Alone | Four at once | Share that is left |
| --- | --- | ---: | ---: | ---: |
| Arithmetic | raddbg | +0.75% | +0.57% | 0.76 |
| | musl1336 | +0.90% | +0.97% | 1.08 |
| | lnk | +0.65% | +0.50% | 0.77 |
| Reads from main memory | raddbg | +1.14% | +0.67% | 0.58 |
| | musl1336 | +1.74% | +1.80% | 1.04 |
| | lnk | +1.06% | +0.72% | 0.69 |
| Page faults | raddbg | +1.84% | +1.40% | 0.76 |
| | musl1336 | +4.82% | +4.31% | 0.89 |
| | lnk | +1.82% | +1.69% | 0.93 |

- **A slowdown reads smaller beside others,** down to 0.58 of what it is alone, and by an amount that depends on its kind and the program.
- **Single cells scatter more:** about their program's mean by 0.39% four at once and 0.26% alone. Equal builds had not shown this.
- **The gate reads single cells,** the slowest placement of each program. If a cell counted as clear below a limit beside others:

| Limit | Cells over 1% alone that it clears | Equal `buster-cc` cells timed alone as well | Equal `buster-opt` cells |
| ---: | ---: | ---: | ---: |
| 1.005 | 3 of 20 | 0 of 24 | 1 of 24 |
| 1.004 | 3 of 20 | 0 of 24 | 1 of 24 |
| 1.003 | 2 of 20 | 1 of 24 | 2 of 24 |
| 1.002 | 0 of 20 | 3 of 24 | 6 of 24 |
| 1.001 | 0 of 20 | 4 of 24 | 12 of 24 |

1.002 clears none of the 20, but the lowest of them read 1.0026, and it was picked after seeing them. It would also time every cell of a
change that costs 0.3% twice. So the saving would go to the changes that need it least.

**`buster-opt`, equal builds, four at once** (24 cells in two holds of 100 and 98 s, where alone they take about 550 s): raddbg spreads by
0.12%, musl1336 by 0.24% and lnk by 0.33%, with 0.9954 to 1.0070.

A change of the sweep that did this, with its self-tests, is `bench_sweep.patch`, against buster's `ae2a72ab9`. It isn't proposed.

## Files

`cells.tsv` has every cell's ratio, control and rounds (`real-alone`, `real-four`, `equal-four`). `par.sh` ran the cells, in a copy of the
sweep's directory, twice under `exclusive.sh`: `./par.sh ab4 ab 4` and `./par.sh aa4 aa 4`. `ratio.py` reads the samples as the sweep does,
after-itself medians by copy. The two logs have each cell's CPU and time. `plant.sh` ran the planted and
the `buster-opt` cells, `./plant.sh k1 head1 "" "0 1056 2112 3168" both` and so on. Its first holds ended after the cells alone, so `k1f`,
`k2f` and `k3f` have those four at once. The samples are in `ARCHIVED.tsv`.

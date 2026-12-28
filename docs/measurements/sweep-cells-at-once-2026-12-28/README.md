# Can a sweep time four cells at once?

`wf_bench --sweep` times one cell (a corpus at a pad) at a time on CPU 2 of the Ryzen 7 9700X. Each hold of the lock waits
for a whole lap of the line, so fewer holds would shorten a sweep more than anything else. This tries four cells at once, on
CPUs 2 to 5 with their siblings idle, both builds of a cell on the same core as today.

**For the three biggest programs it reads as well as one at a time. For the small ones it doesn't.** Nothing here changes the gate.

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

## What is not known

- **Whether a slowdown of 1% still reads as 1%.** Beside other programs more of the time is waiting for memory, so the same extra
  instructions are a smaller part of it. A planted slowdown has to show it before the gate can use this.
- One run of each kind, eight pads a corpus. `buster-opt` wasn't tried.

## Files

`cells.tsv` has every cell's ratio, control and rounds (`real-alone`, `real-four`, `equal-four`). `par.sh` ran the cells, in a copy of the
sweep's directory, twice under `exclusive.sh`: `./par.sh ab4 ab 4` and `./par.sh aa4 aa 4`. `ratio.py` reads the samples as the sweep does,
after-itself medians by copy. The two logs have each cell's CPU and time. The samples are in `ARCHIVED.tsv`.

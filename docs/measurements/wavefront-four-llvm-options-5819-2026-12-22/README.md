# Four LLVM options for the wavefront drivers (buster#5819), 2026-12-22

`-mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement
-mllvm -inline-threshold=100`, added to the build lines of `buster-wf-cc` and `buster-wf` in
[buster#5823](https://github.com/buster14a/buster/pull/5823). Base: buster main `d2c1c4e` (with `-fno-pie`, #5821). Head:
`b7422af`. Ryzen 7 9700X, pinned clang 23.1.4, each tree built with its own guide's lines, cold processes, `wf_bench --pair
--copies 4`, one lock hold a run. Ratios are head to base; below 1 is faster.

## `buster-wf-cc`: 0.6% faster

Mean of placements 0, 48 and 1040, 13 rounds, two runs of the same binaries (`run1.txt`, `run2.txt`):

| | `sqlite3.c` | `shell.c` | Lua | `raddbg_main.c` | `radbin_main.c` | `lnk.c` | musl | all 21 cells |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| run 1 | 0.996 | 0.998 | 0.987 | 0.997 | 0.994 | 0.995 | 0.993 | 0.994 |
| run 2 | 0.995 | 0.995 | 0.988 | 0.996 | 0.995 | 0.992 | 0.995 | 0.994 |

The gate was no corpus above 1.002. Run 1's head was `71f883b`, which differs from `b7422af` in one guide sentence only; the
two built the same `buster-wf-cc` (SHA-256 `f5c688ed1c73…`).

## `buster-wf-opt`: no gain, and 0.4 to 0.7% slower on musl

`--wf-opt -O2`, on the units it accepts (sqlite3.c, 31 of Lua's, 1,268 of musl's), mean of the same placements
(`opt-run1.txt`, `opt-run2.txt`):

| | `sqlite3.c` | Lua | musl |
| --- | ---: | ---: | ---: |
| run 1, 13 rounds | 1.002 | 0.999 | 1.007 |
| run 2, 25 rounds | 1.000 | 1.002 | 1.004 |

All six musl cells are above 1 (1.003 to 1.010), though most lie within the copies' spread. The counters agree
(`opt-counters.txt`, shipping placement): on musl 0.65% more user instructions and 0.42% more user cycles, with 3.8% fewer
mispredicts.

**Outcome:** David decided to leave `buster-wf-opt` on its old flags. The PR's final head, `56b7f93`, builds the timed
`buster-wf-cc` and main's own `buster-wf-opt`, and main at `bff2643` still builds the timed base, so the tables stand for both
(`final-binaries.txt`: `main2` is `bff2643`, `head2` is `56b7f93`; `buster-wf` is built with `-g`, and its hash also covers the tree's path).

## Objects

`builds-and-objects.txt`: `buster-wf-cc` and `buster-wf` give identical objects on all seven corpora, 1,374 each.
`buster-wf-opt`, a process per unit: 1,304 units compile to identical objects, 70 are refused by both with the same status and
message. `lnk.c`'s hash changes from run to run because the unit uses the build time; both arms ran in the same second.

`wf_gates-vector.txt`: all ten gates pass in a cloud container with the pinned clang.

`scripts/` has the harness: `queue.sh` (run 1 and 2), `queue2.sh` and `queue3.sh` (`buster-wf-opt`), `summary.py` (the tables).
`corp.sh` and `rawsum.py` are the [ceiling record's](../wavefront-4961-ceiling-2026-12-21/scripts).

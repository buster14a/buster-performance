# A refused fixup past symbol 255 (buster#5885): links and relinks, 2026-12-25

[buster#6385](https://github.com/buster14a/buster/pull/6385) changes the rules by which `buster-ld` refuses a fixup, in the writer that every link runs
and in the daemon's patches. Everything here is of its head `e5a64e940` against main `6453e1db8`, on the Ryzen 7 9700X (`benchpress`), each hold under
`exclusive.sh` and under two minutes.

## Result

- **The gate says no.** `wf_bench --linker` has 19 of 20 rows of whole links within 1%, one over it, and one of 15 relinks *slower*. Every output is
  the same file, and every relink takes main's path.
- **The row over it is the tool's, not the change's.** The smallest program on one lane reads 1.018 [1.013, 1.023]. In a round main runs twice and
  the head once, and a build that runs twice is faster. With both builds twice, the head has +0.25% ±0.15 cycles and -0.40% ±0.67
  time against main.
- **The slower relink is chance.** A letter of a string in one of 512 C objects read 1.176 [1.053, 1.314] over four daemons of each build at a time.
  Over 284 sets of two daemons of each build it is +0.3% [-1.3, +2.0], with 0.2% fewer instructions in the daemon.

## The gate

`results/gate/report.md` is the tool's report, with its table of relinks. This is its samples by the fairer estimate of buster's `3b016c3b1`, which
came during the run (`results/gate/fixed-estimate.txt`). The run ended by the old tool's rules, so by the new ones the first row of the second column
is still open.

| Input | Default lanes | One lane |
| --- | ---: | ---: |
| the smallest program, PIE (`hello_pie`) | 1.006 [1.004, 1.009] | 1.014 [1.009, 1.019] |
| the same, static | 0.997 [0.993, 1.001] | 1.002 [0.999, 1.004] |
| SQLite `-O2` | 1.002 [0.999, 1.006] | 1.000 [0.996, 1.005] |
| SQLite `-O2 -g` | 1.005 [1.001, 1.010] | 1.002 [0.999, 1.005] |
| RAD Debugger `-O0 -g` | 1.003 [0.999, 1.007] | 1.001 [1.000, 1.003] |
| 512 C objects `-O2` | 0.997 [0.989, 1.006] | 1.000 [0.999, 1.001] |
| 512 C objects `-O2 -g` | 1.004 [0.996, 1.012] | 1.000 [0.999, 1.002] |
| buster's 45 objects, static `-g` | 1.004 [0.997, 1.011] | 1.001 [0.998, 1.004] |
| 128 C++ objects `-O2` | 0.999 [0.992, 1.007] | 1.001 [1.000, 1.001] |
| 128 C++ objects `-O2 -g` | 0.996 [0.992, 1.000] | 0.999 [0.996, 1.003] |

An earlier comparison, of `167396519` against main `681421d57`, was stopped after 4 holds, since main had changed the same writer
(`results/stopped`). It has 1.006 and 1.010 for `hello_pie`, 1.003 and 1.002 for `hello_static`.

## The smallest program: who runs twice

The builds make the same system calls here, and the head runs 0.17% fewer instructions in user mode. Yet it had 360 mispredicted branches more than
main, of 11,500 (`results/counters/r1.table.txt`). Which build has them follows from who runs twice in a round. Three designs, each a round of builds
at four places in a new order, two holds each (`results/counters/twin.txt`), head against main:

| A round has | Cycles, one lane | Mispredicts, one lane | User cycles, default lanes | Mispredicts, default lanes |
| --- | ---: | ---: | ---: | ---: |
| main, head, main (the tool's) | +1.41% ±0.16 | +661 | +1.09% ±0.34 | +196 |
| main, head, head | -1.22% ±0.14 | -630 | -0.33% ±0.37 | -67 |
| main, head, main, head | **+0.25% ±0.15** | +9 | **+0.05% ±0.34** | +55 |

A likely reason: a link of 0.5 ms ends before the branch predictor has learned it, and what the predictor keeps from one process helps a later one
with the same code. Two copies of main's executable are the same bytes, so each of main's runs has a twin, and the head's only run has none. The
designs show the effect, not the mechanism.

The time of the last design is -0.40% ±0.67 on one lane and +0.13% ±0.73 on the default lanes.

- Two equal builds can't show this, since then the head's run is a third copy of the same bytes:
  [linker-comparison-equal-builds-6269-2026-12-24](../linker-comparison-equal-builds-6269-2026-12-24/README.md) reads 1.000.
- [linker-daemon-client-6312-2026-12-24](../linker-daemon-client-6312-2026-12-24/README.md) has the same row over the gate, at 1.016, for a change that
  adds almost nothing to that link, and 0.00% with 20 random layouts of each build.

## The slower relink

A string has no fixups, so the code that the change adds to a patch doesn't run for this edit. A daemon keeps its own speed for as long as it lives:
two of main's differ by 20% (standard deviation). The gate has four of each build, and takes its 80 rounds as independent. With daemons of main drawn
from the samples below, four of them read 17.6% slower than eight others, or more, in 4.5% of draws, and the table has eight patched rows.

`scripts/relinks.c` runs more of the same relinks, by the tool's own functions: sets of four fresh daemons, main, head, main and head, with ten relinks
through each. One daemon is one sample. Head against main:

| Edit | Input | Sets | Time | The daemon's instructions |
| --- | --- | ---: | ---: | ---: |
| a letter of a string of its own, first hold | synth_o | 99 | +3.9% [+0.9, +7.0] | -0.4% [-0.7, -0.1] |
| the same again, twice as long | synth_o | 185 | -1.5% [-3.5, +0.5] | -0.2% [-0.4, +0.1] |
| **both** | synth_o | 284 | **+0.3% [-1.3, +2.0]** | -0.2% [-0.4, -0.1] |
| a letter of a string of its own | buster_self | 71 | +1.4% [-2.7, +5.5] | -0.2% [-0.4, +0.1] |
| a function's byte | synth_o | 49 | +2.1% [-1.5, +5.8] | -1.1% [-2.4, +0.3] |
| a function's byte | buster_self | 35 | +1.7% [-3.8, +7.5] | -2.5% [-4.7, -0.3] |
| an unwind record | synth_o | 48 | -2.8% [-6.9, +1.6] | +0.7% [-0.0, +1.4] |
| an unwind record | buster_self | 35 | -0.9% [-5.4, +3.9] | +0.9% [-1.0, +2.8] |

The first hold excluded 0, so the second was run to decide, with the length and the seed set before.

## What was run

- **Builds:** `wf_bench --linker build` in a container, with CI's toolchain; `results/gate/manifest` has the revisions, the executables' hashes and
  the flags. The tool is buster's `0cc9e5ac6` ([buster#6322](https://github.com/buster14a/buster/pull/6322), not merged).
- **The gate:** 52 holds, 32 minutes in all, the longest 82 s.
- **Counters:** `scripts/hpc.c` with `hold.sh` (`r1`; it ended early, when another process took counters), `twin.c` with `twin.sh` (one lane) and
  `twind.c` with `twind.sh` (default lanes). `an.py` and `twin.py` make the tables.
- **Relinks:** `scripts/relinks.sh rl1 45 11 0:2 1:2`, `rl2 22 12 0:0 0:1 1:0 1:1` and `rl3 85 13 0:2`; `relinks.py` makes the table. `relinks.c`
  includes `wf_bench.c`: `clang -O2 -D_GNU_SOURCE -Itools/wavefront relinks.c -lm` in a tree of `3b016c3b1`.

`ARCHIVED.tsv` says how to get the raw samples back.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnubEt6xvCsRMUcuFBL)

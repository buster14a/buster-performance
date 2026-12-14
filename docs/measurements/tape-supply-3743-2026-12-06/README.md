# The tape path's instruction supply: layout, size and what a misprediction costs (buster#3743, 2026-12-06)

The measurements behind [buster's `docs/tape-supply.md`](https://github.com/buster14a/buster/blob/main/docs/tape-supply.md):
a study of what the next architectural step for the tape path's one-thread throughput could be, the experiment that
tested the strongest candidate (the path's hot code laid out from an exact trace of a compile, in five doses), and
the instruments that say why it failed. Issue: [buster#3743](https://github.com/buster14a/buster/issues/3743).

Everything here is the Ryzen 7 9700X's (`benchpress`), under its lock, one hold a row of counters, Release builds for
`znver5` of buster's main `d7083aa6` with `BUSTER_DEBUG_INFO=0`. The inputs are the frozen `sqlite3.c` (9,507,037
bytes, 716,157 tokens after preprocessing; the 9700X job's options) and three of the RAD Debugger's unity units at
`5b0d5f6` (`raddbg_main.c`, `raddbg_server_main.c`, `metagen_main.c`), each compiled by `--tape -c` (`--tape-pipe`
where a row says so). Every variant wrote the same object for a unit as main's build did (the logs carry the hashes:
sqlite3 `3d046fb192041df6`, raddbg_server_main `6ecedf66ffd29026`, raddbg_main `eb963364aa101b4e`, metagen_main
`241b739f813c2745`, each with `buster tape` in its `.comment`).

## The result in short

- **Laying the hot code out by the trace gains nothing.** Three layouts that leave the instructions as they are and
  remove 30 to 38% of the taken branches, 6 to 13% of the op-cache misses and 15 to 33% of the instruction fills from
  the second-level cache change the compile's user cycles by +1.1 to +2.4% on sqlite3.c and +0.0 to +0.5% on the RAD
  units, on one thread; -0.4 to +1.2% with the front on a second thread; -1.2 to +1.4% on four small units; and -2.3
  to +1.3% in wall time in seven arrangements of threads and cores (the layout is ahead only where two compiles share
  a core's two threads, by 1 to 2%). The same blocks in a random order cost 12.8 to 22.7%.
- **Smaller code gains nothing either.** The unit's functions compiled for size (static code 29 to 40% smaller, 18
  to 28% fewer fills) run 12.7 to 20.4% more instructions and 8.2 to 11.0% more cycles on sqlite3.c.
- **Why.** With every branch predicted the 9700X hides where code comes from: a block of 23 instructions costs 4.7
  cycles from the op cache, 6.2 to 6.5 from the decoders, and 6.4 to 6.7 with a fill from the second-level cache for
  every block. What the compile pays for is its mispredicted branches, and at a restart its code is at hand: the
  reorder buffer is empty 14.0 cycles a misprediction in the compile, 14.2 with a third of the fills gone and 13.6
  to 13.7 with the code 29 to 40% smaller.
- **What a misprediction costs.** A mispredicted branch that no older work outlasts costs the cycles it waits from
  dispatch to completion plus 14 (0.93 cycles for each cycle the wait grows): 20 at the least, for a branch whose
  inputs are ready when it is dispatched, and 23 for a jump that waits for one load. Where older work that the right
  path waits for is still under way when the branch is found out, the restart hides behind it cycle for cycle, down
  to nothing (`restart/behind.c`). The compile's mispredicted branches wait 18.5 cycles on average in sqlite3.c and
  20.3 in raddbg_server_main.c, and half of them are the last of their work to finish: a misprediction costs between
  14.0 and 32.5 cycles (11.2 to 26.1 M of sqlite3.c's 70.8 M user cycles) and between 13.4 and 34.3 (6.3 to 16.1 M
  of the server unit's 51.8 M).
- **Where the lateness is.** With every wait at the least, sqlite3.c's compile would be 6.3 to 10.0 M cycles
  shorter. A tenth of its mispredicted branches are at two indirect jumps that wait 24 to 25 cycles and are the last
  of their work to finish, the statement loop's on a statement's first token and the expression loop's on an
  expression's first pair: 1.2 to 1.4 M of that. Neither was changed here.
- **One placement.** No sweep of placements was run. Each build is one placement of its code, and a placement alone
  moves this path's compile of sqlite3.c by 1 to 3%: the layouts' rows rule out a gain of the size the supply was
  thought to hold, not a difference of 1%.

## The build, the trace and the variants

`study.patch` is the only change to buster's source (never merged): `c_tape_study.h` chooses a build, and `c_tape.c`
compiles the unit's functions for size (`BUSTER_TAPE_STUDY_SIZE` 1: all; 2: the generator's) or adds a `SIGTRAP`
handler that writes every instruction's address while the trap flag is set (`BUSTER_TAPE_STUDY_TRACE`, with
`BUSTER_STUDY_TRACE` naming the file). The scripts name this study's directories (the cloud session's scratch
directory and `/dev/shm/3743-claude-next` on the 9700X); set them before running one.

| build | what | how |
| --- | --- | --- |
| `main-d7083aa6` | main, unchanged (the study header at 0, 0 gives main's link bit for bit) | `scripts/variant.sh` |
| `v1-minsize-all` | every function of the tape unit `minsize` | `scripts/variant.sh` |
| `v2-minsize-gen` | the generator's functions `minsize` | `scripts/variant.sh` |
| `v3-trace` | the trace hook | `scripts/variant.sh`, run by `scripts/trace.sh` |
| `L1`, `L64`, `L1024` | the tape unit's blocks entered at least 1, 64, 1,024 times in the trace, each function's in chains along the transfers taken most (Pettis and Hansen's), linked first; the rest out of line | `scripts/mklayout.py`, `scripts/cc_tape.sh`, `scripts/mklink.sh` |
| `RC` | `L1`'s chains in a random order: the same fall-throughs on other lines | the same, mode `random-chains` |
| `SH` | `L1`'s blocks in a random order: every fall-through a jump | the same, mode `shuffled` |

The layouts are clang's `-fbasic-block-sections=list=` (`layout/*.clusters`) over the same source and flags, with
the listed clusters (`.text.hot.FUNCTION`) taken in `layout/*.order`'s order by one more output section in front of
`.text` (`scripts/mklink.sh`). `layout/*.txt` has each layout's bytes: 259,210 hot bytes of the unit's 640,628 for
`L1`, `RC` and `SH`, 171,105 for `L64`, 96,366 for `L1024`. `scripts/ship.sh` and `scripts/shipd.sh` send a link to
the 9700X, where it is baked under the lock (a cloud container is not a Zen 5). `SHA256SUMS` has the links, the
objects and the baked compilers.

**The trace** (`trace/sqlite3-v3.t32.zst`, 2.5 MB; `zstd -d` gives 697,508,844 bytes, a 64-bit count and then the low
32 bits of each address; SHA-256 in `SHA256SUMS`): one compile of sqlite3.c by `v3-trace`, 174.38 M instructions
(the counter reads 174.05 M for main's build), taken in 109 s at 634 ns a step (`logs/trace-v3.log`; not a timing
run). `scripts/mkinsn.py` gives the model its instruction lengths (`trace/*.insn.xz`, `*.syms.xz`);
`trace/sqlite3-v3.t32.blocks.npz` is `mklayout.py`'s cache of the trace by basic block (entries, instructions,
transfers), which `band.py` and `ibs_hot.py` read.

## The compile as main builds it

Whole processes on CPU 3 (`logs/base1.log`, `top1.log`, `top2.log`; `scripts/base1.sh`, `topdown.sh`, `top2.sh`),
sqlite3.c, `perf stat -r 10` to `-r 20` a row:

| | a compile | a source byte | a final token |
| --- | ---: | ---: | ---: |
| user cycles | 70.5 to 71.3 M | 7.4 to 7.5 | 98.5 to 99.6 |
| the kernel's cycles | 5.3 to 6.6 M | 0.56 to 0.70 | 7.4 to 9.2 |
| instructions (user) | 174.05 M | 18.3 | 243 |
| mispredicted branches | 803 to 806 K | 0.085 | 1.12 |
| wall time | 14.04 to 14.48 ms | | |

Of the 804 K mispredictions 589 K are conditional branches' directions (17.03 M conditional branches retire) and
211 K indirect jumps' targets (664 K retire; `results/flush1-one-sqlite3.txt`, `logs/top2.log`). Dispatch slots
(eight a cycle, `logs/top1.log`): 256.5 M without an op from the front end (45%), 236.9 M ops dispatched of which
167.1 M retire (30%) and 69.8 M are thrown away (12%), 73 to 84 M stalled by the back end (13 to 15%; that row's
runs are the least steady). 12.74 M op-cache misses in 53.2 M lookups; 42.6 M of the dispatched ops come from the
decoders; 3.77 M instruction fills from the second-level cache; the op queue is empty in 20.6 M cycles and the
reorder buffer in 11.1 M.

By part of the path (`results/parts.txt`: three profiles by function, 41,767 to 48,361 samples each, scaled to the
counters; `scripts/parts.py` has the functions of each part):

| part | user cycles | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| generator: expressions and values | 23.81 M | 49.84 M | 340 K |
| front: lexing | 15.17 M | 51.42 M | 121 K |
| generator: declarations, types, initializers | 7.16 M | 21.86 M | 70 K |
| generator: statements, control, functions | 6.24 M | 14.06 M | 70 K |
| front: segments, resolution, the rest | 5.65 M | 11.70 M | 76 K |
| front: macro expansion | 2.82 M | 7.96 M | 27 K |
| front: directives and files | 2.68 M | 5.98 M | 36 K |
| generator: homes census | 2.49 M | 3.68 M | 17 K |
| front: skipped groups | 1.99 M | 4.14 M | 20 K |
| generator: instruction bytes | 0.83 M | 1.46 M | 14 K |
| libc, the object, the rest | 1.83 M | 1.97 M | 14 K |

`results/parts-front-end.txt` and `results/parts-slots.txt` have the front end's events the same way;
`results/fit.txt` the least squares over 77 functions (cycles = 0.18 x instructions + 46.13 x mispredictions, R2
0.990; with the op-cache misses as a third term 0.18, 28.28 and 1.16, R2 0.991: the layouts below move the op-cache
misses and not the cycles, which is against the third term being a cause).

**The code the compile runs** (`results/hotset.txt`, `results/band.txt`, from the trace): 75,935 distinct
instructions in 310.7 KB; the generator's 40,066, of which 8,915 (35.7 KB) hold 90% of its work and 17,997 (71.1 KB)
99%; the front's 21,566 (25.4 KB for 90%, 54.1 KB for 99%). By how often a block is entered a compile:

| entered | generator: KB | instructions | front: KB | instructions |
| --- | ---: | ---: | ---: | ---: |
| 16,384 times or more | 4.2 | 34.10 M | 4.8 | 47.78 M |
| 1,024 to 16,383 | 46.1 | 53.22 M | 33.3 | 30.71 M |
| 64 to 1,023 | 41.7 | 3.47 M | 33.7 | 2.84 M |
| 1 to 63 | 66.8 | 0.23 M | 21.1 | 0.08 M |
| never | 209.7 | | 47.8 | |

**Fetch samples** (IBS, one fetch in 20,000 over 40 compiles; `results/ibs.txt`, `results/ibs-by-block-class.txt`):
20.4 M fetches a compile; 1.23 M complete from the second-level cache having missed the op cache and the instruction
cache, 12.6 cycles each, 15.4 M cycles summed; 0.82 M of those (10.6 M cycles) are in the blocks entered 1,024 to
16,383 times. That table is what made the layout the strongest candidate.

**The op-cache model** (`sim/opsim.c` over the trace, `results/opsim.txt`): 64 sets of 16 ways of 6 ops and a 32 KB
instruction cache give 6.30 M misses for the code as built (the counter reads 12.7 M: the model sees the retired
path alone), 6.43 to 6.47 M with the run code packed, and 2.76 M with twice the sets. The model said a layout would
not lower the op cache's misses much; it could not say what a miss costs.

## The experiment: the hot code laid out by the trace, in doses

`scripts/lay.sh` (counters) and `scripts/wall.sh` (wall time): a round takes the variants in turn, the order rotated
a round, each variant in a lock hold of its own with three unmeasured compiles first; a counter row is `perf stat -r
5`. The tables are medians over the rounds (`scripts/lay.py`, `scripts/wall.py`); `results/lay*.txt` have every
counter and each variant's range of cycles. `perf stat -x,` printed 0 for `duration_time`, so wall time is
`wall.sh`'s alone.

**One hardware thread** (CPU 3), user cycles and what moved, against main's build:

| sqlite3.c (8 rounds) | main | `L1` | `L1024` | `L64` | `RC` | `SH` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| user cycles | 70.789 M | +1.3% | +2.4% | +1.1% | +1.1% | +12.8% |
| range of the 32 readings, M | 70.67..71.00 | 71.54..72.48 | 72.34..72.90 | 71.42..71.83 | 71.40..74.57 | 79.65..80.77 |
| instructions | 174.050 M | +0.0% | +0.1% | +0.1% | +0.1% | +7.3% |
| mispredicted branches | 0.804 M | +3.9% | +4.0% | +3.6% | +3.0% | -4.1% |
| taken branches | 10.414 M | -38.3% | -35.3% | -38.2% | -37.7% | +124.3% |
| op-cache misses | 12.719 M | -8.6% | -6.1% | -10.2% | -10.4% | +40.3% |
| ops from the decoders | 42.453 M | +19.5% | +17.3% | +16.0% | +15.6% | -4.3% |
| instruction fills from L2 | 3.784 M | -31.5% | -30.1% | -32.9% | -23.9% | +73.1% |
| instruction-cache misses | 9.578 M | -33.5% | -35.5% | -37.9% | -26.4% | +60.3% |
| cycles with the op queue empty | 20.669 M | +0.0% | +3.2% | -0.2% | +0.6% | +28.2% |
| slots without an op | 256.5 M | +1.4% | +4.9% | +1.4% | +1.7% | +36.5% |
| the kernel's cycles | 5.563 M | +1.3% | +0.7% | +0.5% | +0.5% | +2.7% |

| user cycles, 6 rounds | main | `L1` | `L64` | `RC` | `SH` |
| --- | ---: | ---: | ---: | ---: | ---: |
| raddbg_server_main.c | 51.821 M | +0.2% | +0.5% | +0.0% | +16.0% |
| raddbg_main.c | 284.952 M | +0.3% | +0.5% | +0.3% | +17.1% |
| metagen_main.c | 45.379 M | | +0.5% | | +16.6% |

In the RAD units the layouts remove 29.5 to 30.6% of the taken branches, 9.7 to 12.8% of the op-cache misses and 15.3
to 24.6% of the fills, add 10.8 to 16.0% to the ops from the decoders, and leave the mispredictions within 1.2% and
the empty-queue cycles within 1.1% (`results/lay2-one-*.txt`). The layout is sqlite3.c's trace's: for the RAD units
it is a profile of another program.

**What one placement can say.** The path's own sweeps (a pad of 0 to 3,696 bytes of nops ahead of the code, eight
placements; `sweep.sh` in
[`tape-path-3743-2026-11-29/generator-round`](../tape-path-3743-2026-11-29/generator-round)) move one build's user
cycles for sqlite3.c by 0.6 to 1.8 M from end to end, and its mispredictions by 4 to 9 K. No sweep was run here, so
each variant is one placement; the four layouts, which are four placements of the hot blocks, span 1.3% among
themselves. These rows do not show that a layout is slower, and they could not have shown a gain of 1%. They show
that no gain of the size the fills and the taken branches suggested is there. The rows of wall time where a layout
is ahead (two compiles on one core's two threads, 1 to 2%) are one build's at one placement as well.

**The front on a thread of its own** (`--tape-pipe`; user cycles summed over both threads; `results/lay3-*.txt`):

| | main | `L1` | `L64` | `SH` |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c, one core's two threads (CPUs 3 and 11) | 90.809 M | -0.4% | -0.3% | +18.4% |
| sqlite3.c, two cores (CPUs 3 and 4) | 70.978 M | +1.2% | +1.0% | +12.5% |
| raddbg_main.c, one core's two threads | 392.192 M | | -0.4% | +22.7% |
| raddbg_main.c, two cores | 286.246 M | | +0.5% | +16.7% |

On one core's two threads the layouts take 4.3 to 5.6% of the empty-queue cycles (31.5 M for sqlite3.c, 90.1 M for
raddbg_main.c, where the two threads share the op cache and the instruction cache) and 0.3 to 0.4% of the cycles.

**Wall time**, median of 6 rounds (5 for raddbg_main.c) of `perf stat -r 5`, `results/wall.txt` (`logs/wall1-*.log`,
and `logs/wall2-*.log` for the fourteen at once):

| | main | `L64` | `SH` |
| --- | ---: | ---: | ---: |
| sqlite3.c, one thread (CPU 3) | 13.991 ms | +1.2% | +11.9% |
| sqlite3.c, piped on one core's two threads (CPUs 3, 11) | 12.229 ms | -0.0% | +16.5% |
| sqlite3.c, piped on two cores (CPUs 3, 4) | 10.101 ms | +1.3% | +12.2% |
| two plain compiles at once on one core's two threads, both done | 22.499 ms | -2.2% | +19.1% |
| four at once on CPUs 2 to 5, all done | 17.117 ms | +0.5% | +9.5% |
| eight at once on CPUs 0 to 7, all done | 19.580 ms | +0.7% | +9.0% |
| raddbg_main.c, one thread | 58.201 ms | +1.2% | +15.7% |
| raddbg_main.c, piped on one core's two threads | 51.054 ms | +0.1% | +20.5% |
| raddbg_main.c, piped on two cores | 40.417 ms | +0.4% | +15.9% |
| raddbg_main.c, two at once on one core's two threads | 95.070 ms | -1.1% | +21.8% |
| raddbg_main.c, eight at once on CPUs 0 to 7 | 80.923 ms | +0.1% | +12.3% |
| sqlite3.c, fourteen at once on both threads of seven cores, all done | 29.003 ms | -2.3% | +16.1% |
| raddbg_main.c, fourteen at once on both threads of seven cores | 132.066 ms | -1.3% | +16.7% |

The fourteen are CPUs 0, 1, 3 to 7 and their siblings 8, 9, 11 to 15 (`logs/wall2-fourteen-*.log`; CPU 10, core 2's
second thread, was offline on 2026-12-06, so there is no row of sixteen). Round 5 of sqlite3.c's was disturbed (main's
build read 48.786 ms +- 5.761 in it and `SH` 39.234 +- 2.996; a `git` at 100% of a CPU was at a hold's edge in that
log): without that round main's median is 28.658 ms and `L64`'s 28.366, -1.0%.

**Small units** (`scripts/small.sh`, `logs/small1.log`, `results/small.txt`; 6 rounds, a variant and unit a lock hold,
100 compiles a row on CPU 3): an empty file, `hello.c` (`<stdio.h>` and one call) and Lua 5.4.8's `lapi.c` and
`lvm.c`, each written by the tape path and to the same object by every variant.

| | main: user cycles | `L1024` | `L64` | `SH` | main: the kernel's cycles | `L1024` | `L64` | `SH` | page faults, main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| an empty file | 211.2 K | -0.8% | -0.6% | +16.8% | 542.2 K | +0.2% | +1.4% | +3.8% | 90 |
| hello.c | 1,429.1 K | +1.3% | -1.2% | +22.2% | 1,371.0 K | +0.6% | +0.6% | +3.5% | 266 |
| lapi.c (36,182 bytes) | 5.666 M | +1.4% | +0.4% | +18.5% | 2.064 M | +2.0% | +0.9% | +2.2% | the others within 0.4% |
| lvm.c (59,115 bytes) | 10.695 M | +1.2% | +0.4% | +19.4% | 2.570 M | +0.8% | +0.2% | +1.6% | the others within 0.3% |

The variants' page faults are 89 to 91 for the empty file and 267 to 268 for hello.c. Wall time: lapi.c 1.544 ms,
`L1024` +1.3%, `L64` +0.5%, `SH` +12.7%; lvm.c 2.552 ms, +1.2%, +0.5%, +14.8%; the empty file's and hello.c's
readings span 0.12 to 0.25 ms and 0.45 to 0.72 ms in every variant, wider than the variants differ, and say nothing.

**Compiled for size** (`results/lay4-one-sqlite3.txt`, `lay4-one-server.txt`; 8 and 6 rounds). The executable has
the tape unit twice (`c_tape.c` and `c_tape_g.c`); the two copies' functions together are 746.8 KB of generator and
291.1 KB of front in main's link, 442.6 and 180.7 KB in `v1` (40% less) and 445.6 and 289.2 KB in `v2` (29% less; `nm
-S` of the links, by `parts.py`'s parts):

| | main | `v1-minsize-all` | `v2-minsize-gen` |
| --- | ---: | ---: | ---: |
| sqlite3.c: user cycles | 70.822 M | +11.0% | +8.2% |
| instructions | 174.050 M | +20.4% | +12.7% |
| taken branches | 10.414 M | +59.4% | +41.0% |
| mispredicted branches | 0.803 M | -2.6% | -1.5% |
| op-cache misses | 12.712 M | -3.6% | -0.2% |
| instruction fills from L2 | 3.774 M | -28.2% | -18.4% |
| cycles with the op queue empty | 20.729 M | +10.7% | +11.0% |
| raddbg_server_main.c: user cycles | 51.941 M | +15.9% | +10.1% |

## Why: what code costs by where it is, and what a misprediction costs

**`restart/restart.c`** (`scripts/restart.sh`, `results/restart.txt`): blocks of 23 instructions in one 64-byte line
each, 18 additions on six registers and an indirect jump to the block a sequence names next; the sequence either a
fixed order (every jump predicted) or random (every jump mispredicted). 20 M blocks a run, CPU 3:

| code | every jump predicted: cycles a block | a mispredicted jump adds, cycles | of them with the reorder buffer empty |
| --- | ---: | ---: | ---: |
| 0.25 to 16 KB (in the op cache) | 4.64 to 4.70 | 23.7 to 23.9 | 14.9 to 15.2 |
| 20 to 32 KB (the decoders, from the instruction cache) | 6.21 to 6.47 | 23.8 to 25.4 | 15.7 to 17.1 |
| 48 and 64 KB (a fill from L2 a block) | 6.39 | 30.0, 32.4 | 21.6, 24.2 |
| 128 KB | 6.67 | 36.8 | 28.3 |
| 256 KB | 6.51 | 39.5 | 31.2 |
| 512 KB | 6.60 | 44.6 | 36.3 |
| 1 MB | 8.43 | 49.5 | 41.1 |

Predicted, a block from the decoders costs 0.07 cycles an instruction more than from the op cache and a fill from the
second-level cache for every block nothing beyond that until the code is a megabyte: the fetch runs ahead of the
decoders. Mispredicted, where the code is decides: nothing was fetched ahead.

**The compile against that** (`scripts/layn.sh`, `results/lay5-one-sqlite3.txt`, 8 rounds): the cycles nothing
retires because the reorder buffer is empty, for each mispredicted branch: 13.95 in main's build, 14.22 in `L64`,
17.02 in `SH`, 13.57 and 13.74 in the two size builds. Neither a layout that removes a third of the fills nor code
40% smaller changes what a restart finds: the code a mispredicted branch goes to is at hand. (The figure answers to
the supply and is not the restart's cost: it is shorter by whatever older work is still in the buffer, and in
`behind.c` below it goes to nothing while the cost stays whole. Cycles with the op queue empty a misprediction:
25.8, 24.8, 34.6, 29.3, 29.1; the benchmark's least is 11.0 to 11.7.)

**`restart/depth.c`** (`scripts/depth.sh`, `results/depth.txt`): the same benchmark with the jump's target passed
through 0 to 8 multiplications by one, three cycles each, so that a mispredicted jump is found out later; with every
jump predicted they cost nothing (4.3 to 4.8 cycles a block of 19 instructions at every depth, the code in the op
cache).

| the jump's target is late by | 0 | 3 | 6 | 9 | 12 | 18 | 24 cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| a mispredicted jump adds, code in the op cache (16 KB) | 23.2 | 26.1 | 29.5 | 31.4 | 34.3 | 40.1 | 45.6 |
| ops dispatched and thrown away | 62 | 84 | 102 | 115 | 131 | 133 | 167 |
| code read from L2 (128 KB) | 36.9 | 39.8 | 42.7 | 44.7 | 47.7 | 53.7 | 57.9 |

0.93 cycles for each cycle the jump is late (0.88 from L2).

**Op samples** (IBS, `scripts/ibsop.sh`, `scripts/ibsop.py`; one dispatched op in 250,000 over 2,000 compiles a unit,
in four holds of 500; `results/ibsop-*.txt`). A sample carries the cycles from its op's dispatch to its retirement
and from its completion to its retirement; the difference is how long the op waited to complete, which for a branch
is when it is resolved. The measure's check is `depth.c`: its mispredicted jumps read 9.0, 20.2 and 32.0 cycles at 0,
12 and 24 cycles of lateness (a predicted branch 6.1 to 6.4), and the misprediction's cost above is the reading plus
14.2, 14.1 and 13.6.

| mispredicted branches | a compile | cycles from dispatch to completion, mean | 25% | 50% | 75% | 90% |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c | 0.816 M (the counter: 0.804 M) | 18.5 | 9 | 14 | 22 | 32 |
| the generator | 0.509 M | 16.4 | 9 | 14 | 20 | 28 |
| the front | 0.293 M | 21.9 | 9 | 16 | 28 | 38 |
| raddbg_server_main.c | 0.469 M (the counter: 0.469 M) | 20.3 | 9 | 15 | 24 | 35 |
| the generator | 0.187 M | 16.7 | 9 | 14 | 20 | 28 |
| the front | 0.262 M | 23.1 | 10 | 16 | 28 | 40 |

In sqlite3.c the predicted branches wait 14.8 cycles, the loads 16.7 and every op 17.4, where the benchmark's ops wait
6 to 9: the back end runs behind the front end throughout. The rounds alone read 17.9 to 18.9 for sqlite3.c and 19.8
to 20.9 for the server unit (`results/ibsop-rounds.txt`). By function (sqlite3.c; mispredictions a compile and their
mean wait): `tape_cc_expr` 152 K, 16.5; `front_lex_text` 92 K, 23.6; `tape_cc_function` 92 K, 19.6; `tape_cc_call`
57 K, 13.2; `front_window_fill` 52 K, 18.2; `front_segment` 35 K, 27.4; `tape_cc_reduce` 33 K, 14.1;
`tape_cc_binary` 18 K, 11.4; `front_skip` 16 K, 23.5; `tape_cc_load_into` 16 K, 17.5; `tape_cc_census` 15 K, 24.0;
`tape_cc_spec_token` 10 K, 26.5.

By the benchmark's rule (the wait plus 14 cycles) a misprediction costs sqlite3.c's compile 32.5 cycles and 26.1 M
cycles in all, 37% of its user cycles; the server unit's 34.3 and 16.1 M, 31%. That is the most they cost: the rule
is for a branch that no older work outlasts, with a right path that waits for nothing the branch waited for. The
other case, and the range the samples leave, are under `behind.c` below.

The same samples' loads (`results/ibsop-sqlite3.txt`): 42.7 M loads a compile, 0.708 M miss the first-level cache;
0.626 M of those report a latency of 200 cycles or less (median 12, 13.5 M cycles summed and overlapping), and
0.082 M report about 3,800, 0.063 M of them in `front_lex_text`, which this study did not explain (they cannot each
have cost that: they would sum to more than four compiles).

**Ops thrown away** (`scripts/flush.sh`, `results/flush1-one-*.txt`, `results/flush-by-part.txt`): the compiles
dispatch and do not retire 87 ops a misprediction (sqlite3.c), 98 (raddbg_main.c), 96 (raddbg_server_main.c) and 94
(metagen_main.c); the benchmark's minimum is 62. By part in sqlite3.c: the generator 75, the front 109 (the lexer
141, the homes census 158).

**`restart/behind.c`** (`scripts/behind.sh`, `scripts/behind.py`, `logs/behind1.log`, `results/behind.txt`): the
benchmark with work that outlasts the jump. Each block has a chain of 0 to 16 multiplications, three cycles each,
which the jump does not wait for (the jump waits 9 cycles for its target, as `depth.c`'s does at depth 0).
*Carried*, the chain goes on from block to block, so the next block's work waits for this block's; *local*, each
block begins its chain anew, so the next block waits for nothing. 128 blocks of 128 bytes, 20 M blocks a run, CPU 3
(`behind.sh` built the benchmark on the 9700X from a copy of the source beside the script):

| the chain, cycles a block | 0 | 6 | 12 | 18 | 24 | 30 | 36 | 48 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| carried: a block, every jump predicted | 2.49 | 6.43 | 12.42 | 18.41 | 24.41 | 30.42 | 36.42 | 48.42 |
| carried: a mispredicted jump adds | 24.15 | 20.18 | 14.21 | 9.19 | 3.35 | 0.22 | 0.22 | 0.22 |
| carried: of that, the reorder buffer empty | 14.99 | | 9.93 | 4.97 | 0.05 | 0.00 | 0.00 | 0.00 |
| local: a block, every jump predicted | 2.47 | 3.41 | 3.42 | 4.00 | 4.57 | 5.11 | 5.76 | 8.04 |
| local: a mispredicted jump adds | 24.17 | 23.23 | 23.25 | 24.31 | 23.14 | 23.57 | 23.07 | 21.68 |
| local: of that, the reorder buffer empty | 15.00 | 14.97 | 9.99 | 5.66 | 0.05 | 0.02 | 0.01 | 0.01 |

(The carried chain of 6 cycles has no reorder-buffer figure: that row's three runs were more than 5% apart.) With
the jump's target 12 cycles later, carried: 34.66, 26.42, 15.29, 4.28 and 0.22 at chains of 0, 12, 24, 36 and 48.

Carried, a block whose jump is mispredicted takes 26.6 cycles at every chain up to 12 (27.6 and 27.8 at 18 and 24)
and the chain's own time from 30 on: the restart and the older work overlap, and the misprediction costs what the
restart outlasts the chain by, down to nothing. Local, the misprediction costs the same 23 to 24 cycles at every
chain, though from a chain of 24 on the reorder buffer is never empty: older work that the right path does not wait
for hides nothing, and the cycles with the reorder buffer empty are not what a restart costs.

Op samples of six of the points (`logs/prof-behind1`, as `ibsop.sh` records them): a mispredicted jump's cycles from
completion to retirement are 5 where nothing outlasts it, and as many more as older work is still under way: 0.0,
4.9 and 20.5 above the 5 for local chains of 0, 12 and 24 cycles, 5.0 and 20.6 for carried chains of 12 and 24 (a
carried chain of 36 never catches up and reads about 200); the waits read 9.0, 8.1 and 9.0. That gives a sample of
the compile two ends. Its misprediction costs its wait plus 14 if the right path waits for none of the older work,
and 19 less the cycles older work outlasts it, never less than nothing, if the right path waits for all of it (the
carried chain of 12 costs 14.2 and reads 5.0; the sampled chains of 24 and 36 cost 3.4 and 0.2, at or above it).

**The compile's mispredicted branches by that** (`scripts/ibsretire.py`, `results/ibsretire-*.txt`; all four rounds
of op samples, 6,525 mispredicted branches of sqlite3.c's compile and 3,755 of the server unit's):

| mispredicted branches | older work outlasts them by 0 or 1 cycles | 2 to 13 | 14 or more | mean | a misprediction costs between |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c | 51.4% | 31.5% | 17.1% | 8.9 | 14.0 and 32.5 cycles: 11.2 and 26.1 M |
| the generator | 55.1% | 34.2% | 10.7% | 5.7 | 15.0 and 30.4 |
| the front | 45.2% | 26.7% | 28.0% | 14.5 | 12.2 and 35.9 |
| raddbg_server_main.c | 50.7% | 28.6% | 20.8% | 9.8 | 13.4 and 34.3 cycles: 6.3 and 16.1 M |
| the generator | 54.6% | 32.6% | 12.8% | 7.9 | 14.8 and 30.7 |
| the front | 47.7% | 26.4% | 25.8% | 10.3 | 12.6 and 37.1 |

With every wait at 6.1 cycles, which is what a branch reads whose inputs are ready when it is dispatched, sqlite3.c's
compile would be 10.0 M cycles shorter at the higher price and 6.3 M at the lower, and the server unit's 6.7 and
3.6 M. By function (sqlite3.c; mispredicted a compile, their wait, the share that are the last of their work to
finish, the two ends of their cost, and their waits above 6.1):

| | mispredicted | wait | last to finish | cost between | waits above 6.1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `front_lex_text` | 92 K | 23.6 | 31% | 0.82 and 3.47 M | 1.62 M |
| `tape_cc_expr` | 152 K | 16.5 | 48% | 2.14 and 4.62 M | 1.57 M |
| `tape_cc_function` | 92 K | 19.6 | 71% | 1.51 and 3.08 M | 1.24 M |
| `front_segment` | 35 K | 27.4 | 74% | 0.54 and 1.44 M | 0.74 M |
| `front_window_fill` | 52 K | 18.2 | 27% | 0.63 and 1.68 M | 0.63 M |
| `tape_cc_call` | 57 K | 13.2 | 40% | 0.77 and 1.54 M | 0.40 M |
| `front_skip` | 16 K | 23.5 | 84% | 0.28 and 0.61 M | 0.28 M |
| `tape_cc_reduce` | 33 K | 14.1 | 49% | 0.49 and 0.94 M | 0.27 M |
| `tape_cc_census` | 15 K | 24.0 | 36% | 0.14 and 0.55 M | 0.26 M |
| `front_lex_plain` | 10 K | 31.6 | 15% | 0.05 and 0.44 M | 0.25 M |
| `tape_cc_spec_token` | 10 K | 26.5 | 90% | 0.19 and 0.42 M | 0.21 M |
| `tape_cc_load_into` | 16 K | 17.5 | 79% | 0.28 and 0.49 M | 0.18 M |

**By address** (`scripts/ibssites.py`, `results/ibssites-*.txt`): the same samples by the branch instruction, with
how often each site's branches were taken. A site that mispredicts and is taken every time is an indirect jump; the
instructions in the tables are from a disassembly of main's link (`llvm-objdump -d --no-show-raw-insn
--start-address=0x4b20000 --stop-address=0x4bb0000 main.link`, the link `SHA256SUMS` names; the listing is not
kept). sqlite3.c:

| site | what it is | turns a compile | mispredicted | wait | older work outlasts it by | cost between | less at a wait of 6.1 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `tape_cc_function+0x17d7`, `jmpq *%rcx` | the statement loop's switch on a statement's first token | 89.0 K | 46.5 K | 24.8 | 1.4 | 0.84 and 1.80 M | 0.73 to 0.87 M |
| `tape_cc_expr+0x258`, `jmpq *%rcx` | the expression loop's switch on a pair: the operand state's own jump | 70.8 K | 29.6 K | 23.8 | 0.6 | 0.55 and 1.12 M | 0.44 to 0.52 M |
| `tape_cc_expr`'s 16 other jumps (`jmpq *%rbp`, `*%rax`) | its handlers' exits, the next handler loaded as a handler starts | 181.5 K | 79.5 K | 12.7 | 9.0 | 0.92 and 2.12 M | 0.39 to 0.52 M |
| `tape_cc_load_into+0x35`, `jmpq *%rax` | the switch on an operand's kind | 40.2 K | 14.5 K | 18.3 | 1.4 | 0.26 and 0.47 M | 0.17 to 0.18 M |
| `tape_cc_reduce+0x64`, `jmpq *%rcx` | the reduction's switch | 57.0 K | 11.0 K | 19.5 | 0.6 | 0.20 and 0.37 M | 0.14 to 0.15 M |
| `tape_cc_expr+0xa9b`, `cmpl; jne` | the member table's first compare | 37.2 K | 8.2 K | 33.0 | 0.1 | 0.16 and 0.39 M | 0.13 to 0.22 M |
| `front_segment+0x4fe`, `jmpq *%rdi` | a switch in the segment reader | 11.9 K | 4.8 K | 44.1 | 0.7 | 0.09 and 0.28 M | 0.08 to 0.18 M |

The first two together: 76.1 K mispredictions a compile, 91% of them the last of their work to finish, 1.39 to
2.92 M cycles as they stand and 1.17 to 1.39 M less at a wait of 6.1 (1.7 to 2.0% of the compile's user cycles). In
the server unit they are 6.8 K and 7.6 K at waits of 26.3 and 21.9: 0.22 to 0.26 M less. Nothing here changed either
jump; these are the samples' waits at the benchmarks' prices.

## The machine around the runs

`results/conditions.txt` (`scripts/conditions.py`) has, for each log, its time stamps, the load averages it printed
and the busiest other process its holds saw before or after their runs. `top2`, `lay1` to `lay3`, `wall1`, `restart1`,
`depth1`, `flush1`, `ibsop1` and `behind1` saw nothing above 0.1% of a CPU and one-minute loads of 0.16 to 2.61 (the
runs' own included). `small1` and `wall2-fourteen-raddbg` saw nothing above 0.2% and loads of 4.69 and 5.59, other
sessions' runs between their holds among them; `wall2-fourteen-sqlite3` a `git` at 100% of a CPU at a hold's edge (its
round 5, above). `base1.log`, `top1.log`, `size1.log`, `lay4-one-server.log` and `lay5-one-sqlite3.log` each saw a
just-started process of another session or of the run itself at 96 to 100% of another CPU at a hold's edge (`git`,
`rm`, `sha256sum`, `perf`) and loads of 3.4 to 5.7; their rows' spreads are in the logs, and `lay4-one-sqlite3.log`
saw a `git` at 19%. `restart.py`, `depth.py` and `behind.py` do not use the cycles of a row whose three runs differ by
more than 5% (six rows, named at the tables' ends).

## What this record does not have

- The binaries, links, objects, the disassembly and the unpacked trace: `SHA256SUMS` has their hashes and the
  scripts make them.
- A sweep of placements for any variant, and any change to the two jumps the samples name.
- A layout from a profile of the RAD units, a layout of the code outside the tape unit, and any change to the path's
  source: the experiment moved blocks and nothing else.
- A row of sixteen compiles at once: CPU 10 was offline on 2026-12-06, and the row with every thread busy is fourteen
  compiles on seven cores.

## Files

- `study.patch`, `SHA256SUMS`
- `scripts/`: the builds (`variant.sh`, `cc_tape.sh`, `mklayout.py`, `mklink.sh`, `ship.sh`, `shipd.sh`), the runs
  (`base1.sh`, `rows.sh`, `topdown.sh`, `top2.sh`, `trace.sh`, `lay.sh`, `layn.sh`, `flush.sh`, `wall.sh`,
  `small.sh`, `restart.sh`, `depth.sh`, `behind.sh`, `ibsop.sh`) and the tables (`parts.py`, `fit.py`,
  `footprint.py`, `hotset.py`, `mkinsn.py`, `band.py`, `ibs.py`, `ibs_hot.py`, `lay.py`, `wall.py`, `restart.py`,
  `depth.py`, `behind.py`, `flush.py`, `ibsop.py`, `ibsretire.py`, `ibssites.py`, `conditions.py`)
- `sim/opsim.c` (the op-cache and instruction-cache model), `sim/steptrace.c` (the first tracer, by
  `PTRACE_SINGLESTEP`; the hook in `study.patch` replaced it), `restart/restart.c`, `restart/depth.c`,
  `restart/behind.c`
- `layout/`: each variant's clusters, order and summary; `bbmap.txt.xz`, the unit's basic blocks
  (`llvm-readobj --bb-addr-map`)
- `trace/`: the trace and what the model and the layouts read from it
- `logs/`: every run's log as the 9700X wrote it, and the profiles and samples (`prof-*`)
- `results/`: the tables above, as the scripts print them

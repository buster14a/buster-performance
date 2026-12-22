# The optimizing path's first executable code (buster#5829), 2026-12-22

What does code from `buster-wf-opt -O2` cost to run and to make, now that the path makes machine code
([buster#5829](https://github.com/buster14a/buster/issues/5829), [buster#5978](https://github.com/buster14a/buster/pull/5978)),
and do B2's static loop weights match what runs?

## Answer

- **speedtest1 runs in 0.892 of `-O0`'s user cycles.** clang -O2 needs 0.555.
- **Lua's five scripts take 1.101 of `-O0`'s, so they are slower.** The cause is constants that B1 doesn't fold. With folding
  (`fold`, the next change) Lua takes 0.926 and speedtest1 0.869, and in its later form 0.870 and 0.865.
- **Encoding misses its budget:** about 7.0 M cycles for `sqlite3.c`'s 257,434 operations, relaxation included, against
  [#5520](https://github.com/buster14a/buster/issues/5520)'s 2.80 M.
- **The static weights say little about what runs.** Weighed by how much two blocks' executed counts differ, `10^depth` puts
  0.592 of the pairs in the right order on speedtest1 and 0.463 on Lua, where 0.5 is chance. Scaled by a dispatch's fan-out
  ([#5680](https://github.com/buster14a/buster/issues/5680)) it is 0.643 and 0.569. K-RA still uses `10^depth`.

## Runtime

Ryzen 7 9700X, Linux 6.18.50, governor `performance`, CPU 2, `perf stat`, user mode. Nine rounds, each a lock hold of its own
with the arms rotated. Each number is the median over three link orders of the median over rounds.

| M user cycles (of `-O0`) | `-O0` | `opt` | `fold` | clang -O2 |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 `--size 25 --testset main` | 2,176.7 | 1,941.1 (0.892) | 1,891.9 (0.869) | 1,207.6 (0.555) |
| Lua arithmetic | 323.4 | 474.4 (1.467) | 320.4 (0.990) | 178.0 (0.550) |
| Lua calls | 182.6 | 209.1 (1.145) | 166.1 (0.909) | 99.5 (0.545) |
| Lua closures | 478.5 | 480.1 (1.003) | 432.9 (0.905) | 218.4 (0.456) |
| Lua strings | 325.8 | 300.9 (0.924) | 296.5 (0.910) | 189.8 (0.583) |
| Lua tables | 373.7 | 389.4 (1.042) | 342.9 (0.918) | 173.2 (0.464) |
| **Lua, sum** | **1,684.1** | **1,853.9 (1.101)** | **1,558.7 (0.926)** | **859.0 (0.510)** |

Instructions and mispredicts are in `results/runtime-summary.txt`. On Lua, `opt` runs 1.175 times `-O0`'s instructions and
`fold` 0.958. Mispredicts are about the same in all three: 8.6 M on speedtest1 and 3.0 to 3.4 M on Lua.

- `-O0` is `buster-wf-cc` and `opt` is `buster-wf-opt -O2 --opt-strict`, both at `742917cca`, #5978's first head. Every
  function of both programs is optimized. `sqlite3.o` and Lua's 33 objects from that commit are byte-identical to the ones
  measured. Later commits of the PR drop duplicate strings from `.rodata`; `sqlite3.o`'s `.text` keeps its size.
- `fold` is a development build, not merged. It folds integer constants and turns a multiplication by a power of two into a
  shift, which an address can hold.
- The link orders are the objects as listed, reversed, and with 1,040 bytes in front (speedtest1) or shuffled (Lua). The
  slowest order of an arm takes at most 1.022 of its fastest on speedtest1, and on single Lua scripts at most 1.030 (`opt`),
  1.033 (`fold`), 1.064 (`-O0`) and 1.085 (clang). So differences of a few percent on one script are within placement.
- All builds of speedtest1 print the same verification hash, and all builds of each Lua script the same output.

### At the PR's reviewed head

#5978 changed after the run above: strings of static initializers are in `.rodata` once, and `main` was merged. The same
measurement at `d10685197`, whose `sqlite3.o` and 33 Lua objects are byte-identical to the measured ones, three rounds
(`results/runtime-d10685197.txt`):

| M user cycles (of `-O0`) | `-O0` | `opt` | `fold` | clang -O2 |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 2,167.4 | 1,936.5 (0.893) | 1,875.7 (0.865) | 1,206.8 (0.557) |
| Lua, sum | 1,684.0 | 1,856.0 (1.102) | 1,465.8 (0.870) | 856.6 (0.509) |

`fold` is a later build of that change here. It folds `~` and unary minus as well, which the first one missed. It is
[buster#5988](https://github.com/buster14a/buster/pull/5988), whose objects are byte-identical to the measured ones. Compiling
`sqlite3.c` with it takes 1.003 of the user cycles (median of 15 pairs, 1.0005 to 1.0050) and 0.995 of the instructions
(`results/compile-cost-folding.txt`, where `opt_s3` is without and `opt_s4` with folding).

**Why Lua is slower:** its instruction macros are constant expressions such as `(~((~(Instruction)0) << 8)) << 0`. `-O0`
folds them while it parses. B1 emits the `not`, the shifts by constants and their extensions, for each VM instruction.

## Compile cost

`sqlite3.c`, `-march=znver5 -O3` drivers without a start order, median of 15 interleaved runs (`results/compile-cost.txt`):
`buster-wf-cc` 46.5 M user cycles, `buster-wf-opt -O2` 228.4 M.

Where the 228 M go, from `rdtsc` around each stage in an instrumented build, median of 9 (`results/stages.txt`). Ticks are
converted by the run's own ratio of cycles to ticks, 1.45, with the TSC at 3.8 GHz, so the cycles are approximate and hold the
kernel's share of each stage:

| Stage | M cycles |
| --- | ---: |
| `-O0`'s lowering, for the constraint checks | 34.4 |
| B1 with SSA construction | 88.5 |
| B2 with its row-to-column conversion | 60.3 |
| K-Emit | 18.5 |
| Encoding and relaxation | 7.0 (27 an operation) |
| Relocations and symbols | 2.7 |

Alone and warm, the same encoder took 8.5 cycles an operation
([record](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/wavefront-opt-encoder-5829-2026-12-22)).
Here each function is a job of its own, 101 operations on average, in a cold process. Which of the two makes the difference
wasn't measured.

## Static weights against executed counts

callgrind counts each instruction of the same code, run with `--dump-instr=yes`, in a container. An instrumented driver prints
each block's address, loop depth and fan-out frequency, and `scripts/join.py` joins them. The join is exact: on `calls.lua` the
counts add up to callgrind's total, and in `luaV_execute` all 10,019 pairs of neighbours inside a block have equal counts.

| Pairs in the right order | `10^depth` | with fan-out |
| --- | ---: | ---: |
| speedtest1 (`--size 4`), 933 functions, by executed operations | 0.592 | 0.643 |
| `sqlite3VdbeExec` | 0.603 | 0.736 |
| Lua, five scripts, 435 functions | 0.463 | 0.569 |
| `luaV_execute` | 0.432 | 0.567 |

A tie counts as half. Functions of more than 1,500 blocks use their 1,500 most executed. Spill loads and stores are 6.4% of
the executed operations on speedtest1 and 3.4% on Lua, so better weights can only win part of that.

## Files

- `results/`: every run (`runtime.txt`: program, link order, arm, round, cycles, instructions, mispredicts, exit status, hash
  of the output; speedtest1's output holds times, so its hashes differ), the summary, the compile-cost runs, and the two
  weight tables.
- `scripts/`: `build.sh` makes the arms, `rt.sh` is one round, `sum.py` the summary, `cost.sh` the compile cost, `join.py` the
  weights.

Session: https://claude.ai/code/session_01TiDLnwFHdmgapCcaMzFqHD

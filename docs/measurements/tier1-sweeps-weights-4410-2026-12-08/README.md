# Tier 1's sweeps with weights, a loop rule and phi hints: the 9700X record (2026-12-08)

The second record of [buster#4410](https://github.com/buster14a/buster/issues/4410) (step 1 of
[buster#4336](https://github.com/buster14a/buster/issues/4336)), after
[tier1-sweeps-back-4410-2026-12-07](../tier1-sweeps-back-4410-2026-12-07), which measured the forward sweep as it
merged. Since then `tier1_sweep.c` orders the blocks and estimates their frequencies before its backward pass, weighs
each value by its uses' frequencies, gives the callee-saved registers by weight, starts a seldom-read value in its slot
in a loop that calls, defines a value into the register its phi has, and keeps recomputed values out of liveness. It
can also take the 16-byte vectors of large aggregates' copies, **on request alone**, for the reason section 4 gives.

- buster `04bc11a7cfb16f03556965f9bfe87e4e25068303` (the branch `opencode/4410-tier1-sweeps-slice` before it was
  rebased and squashed for its pull request: the same change), `./build.sh --config Release`; the executable's SHA-256 and the
  inputs' are in [host.txt](host.txt). clang 23.1.1 is the programs' reference compiler.
- Host: `benchpress`, Ryzen 7 9700X, Linux 6.18.50. Every measurement was its own hold of the lock
  ([run.sh](run.sh)), pinned with `taskset -c 2`, one lane. One hold listed another process as it began
  ([busy.txt](busy.txt): the GitHub runner's worker, asleep).
- Inputs: as the first record's.
- Every figure below is [summary.txt](summary.txt)'s, which [summarize.py](summarize.py) prints from the files here, or
  a line of the named file. "with the vectors" is `--tier1-sweeps=back:0-16777215:20`.

## 1. The generated code (`measure-tier1-programs --runs 11`, [programs.txt](programs.txt))

Medians of 11 rounds; the ratios are against `--tier1`'s CFG consumer in the same rounds.

| program | `--tier1`, cycles | sweeps, cycles | ratio | instructions' ratio | the first record's ratios | with the vectors: cycles, instructions |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 708.3 M | 706.4 M | 0.997 | **0.988** | 0.989, 0.998 | 1.002, **1.010** |
| `arithmetic.lua` | 159.5 M | 153.5 M | 0.962 | 1.002 | 0.972, 0.969 | 0.964, 1.002 |
| `calls.lua` | 105.5 M | 104.6 M | 0.991 | 0.970 | 0.947, 0.980 | 0.990, 0.970 |
| `closures.lua` | 276.6 M | 275.8 M | **0.997** | 0.989 | 1.020, 1.020 | 0.995, 0.989 |
| `strings.lua` | 228.6 M | 222.7 M | 0.974 | 0.935 | 0.972, 0.978 | 0.975, 0.935 |
| `tables.lua` | 195.0 M | 192.0 M | 0.985 | 0.974 | 0.972, 0.991 | 0.975, 0.973 |
| Lua's five (sum of medians) | 965.2 M | 948.6 M | **0.983** | **0.975** | 0.983, 0.991 | 0.980, 0.975 |

- **No program is slower than `--tier1`'s now**: `closures.lua`, 2.0% slower in the first record, is 0.3% faster.
  The instructions fall on every program but `arithmetic.lua` (+0.2%, from 3.1% fewer in the first record).
- **In cycles the sums are where the first record had them** (speedtest1 0.989 and 0.9945 there in two runs, 0.997
  here; Lua 0.983 both): what the weights bought is instructions, 1.2% of speedtest1's and 2.5% of Lua's, and the
  one regression.
- speedtest1's wall time is its I/O's: its cycles are the measure.

## 2. The compile of `sqlite3.c`

| `-c sqlite3.c --lanes 1` | `--tier1` | `--tier1 --tier1-sweeps=back` | | the first record |
| --- | ---: | ---: | ---: | ---: |
| user instructions ([counts.txt](counts.txt), three runs) | 6,771.2 M | 5,202.6 M | -23.2% | 5,192.6 M |
| wall, median of 11 ([measure-compile.txt](measure-compile.txt)) | 551.2 ms | 441.8 ms | -19.8% | 443.4 ms |
| user cycles, median of 11 | 2,955.1 M | 2,347.2 M | -20.6% | 2,343.1 M |
| `wait4` peak, median of 11 | 342,376 KiB | 356,716 KiB | +4.2% | 349,616 KiB |
| the object's text ([objects.txt](objects.txt)) | 1,514,130 | 1,445,978 | -4.5% | 1,472,130 |
| `emit` | 2,565.7 M | 998.5 M | | 986.4 M |
| the back half | 3,360.6 M | 1,793.4 M | | 1,781.5 M |
| `emit` of the 1,315 functions taken | 2,118.4 M | 549.2 M | 3.86x | 537.5 M, 3.94x |
| ... for each optimized row | 3,394 | 880 | | 861 |
| without the inlining: user instructions | 3,896.8 M | 3,128.4 M | -19.7% | 3,123.5 M |

- The order, the weights and the loops' calls cost the sweeps 11.7 M instructions on the taken functions (2%), and
  7 MiB of peak memory; the text is 26,152 bytes smaller than the first record's.
- `--tier1-sweeps=none`'s object is `--tier1`'s, the sweeps' at eight lanes is theirs at one, and
  `back:0-16777215:0`'s is `back`'s, byte for byte (objects.txt).

## 3. By origin, against the CFG consumer's on the whole unit

| | CFG consumer | sweeps | the first record's sweeps |
| --- | ---: | ---: | ---: |
| records | 331,883 | 314,591 | 319,345 |
| stores (spills and around calls) | 18,824 | 15,607 | 15,982 |
| loads | 32,803 | 23,416 | 25,341 |
| recomputations | 3,826 | 23,685 | 23,240 |
| edge moves | 19,754 | 23,480 | 25,931 |
| slots | 2,756 | 6,806 | 6,491 |
| frame bytes | 110,642 | 134,166 | 136,214 |

Edge moves are still 19% over the CFG consumer's, and a slot is still a value's own.

## 4. With the 16-byte vectors: `sqlite3VdbeExec`

A large aggregate's copy reaches the back end as 16-byte vector loads and stores, which the sweeps refuse by type:
14 of `sqlite3.c`'s 15 type refusals. `back:0-16777215:20` takes them (13 more functions, `sqlite3VdbeExec` among
them):

| `-c sqlite3.c --tier1` | sweeps | with the vectors |
| --- | ---: | ---: |
| functions taken, of 1,353 | 1,315 | 1,328 |
| user instructions | 5,202.6 M | 4,919.2 M |
| `emit`; the back half | 998.5 M; 1,793.4 M | 715.1 M; 1,510.0 M |
| `emit` of the refused functions | 449.2 M | 105.8 M |
| `sqlite3VdbeExec`'s `emit`; its records | 259.2 M (the CFG consumer's); 16,913 | 41.2 M; 18,334 |
| speedtest1: cycles, instructions against `--tier1` | 0.997, 0.988 | **1.002, 1.010** |

- **The sweeps compile `sqlite3VdbeExec` in a sixth of the instructions, and its code is slower**: 8% more records,
  and speedtest1 runs 2.3% more instructions with it than without (2,273.6 M against 2,223.0 M) and loses the sweeps'
  cycles. A sampled profile on a desktop put the function itself at 14% more instructions, in register moves, loads
  from slots and jumps: the cost of conforming every case's end to the one state its loop's header was given.
- That is why the vectors are behind a bit: taken, they would make #4336's gate Q1 fail on speedtest1's
  instructions. The whole compile would be 4,919.2 M instructions, 27.4% under `--tier1`'s.

## 5. Lua's 34 units

`emit` 434.9 M to 134.7 M, the back half 574.2 M to 274.1 M (131.3 M and 270.6 M in the first record); 638 of 646
functions taken, none failed.

## What this record does not have

- The certificates (`--verify` is the CFG consumer's), as in the first record.
- A fix for section 4: a header's state chosen for the loop, where it is now its first predecessor's.

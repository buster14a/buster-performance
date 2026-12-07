# Tier 1's back half by two sweeps, on today's selection plan: the 9700X record (2026-12-07)

The record of [buster#4410](https://github.com/buster14a/buster/issues/4410)'s first part, step 1 of
[buster#4336](https://github.com/buster14a/buster/issues/4336)'s Tier 1 redesign: `--tier1-sweeps=back`, which
compiles each function in its slice by `tier1_sweep.c` (a backward pass for liveness, next uses and hints, and a
forward pass that allocates as it emits) from the plan `tier1_select_plan_verified` builds, in place of the CFG
consumer's liveness, intervals, allocation and emission. Selection is unchanged in this part.

- buster `af6b023ba6b3324a8a648ab82336ad0037f6ddfe` (the branch `opencode/4410-tier1-sweeps-back`),
  `./build.sh --config Release` with the 9700X's toolchain; the executable's SHA-256 and the inputs' are in
  [host.txt](host.txt). clang 23.1.1 is the programs' reference compiler.
- Host: `benchpress`, Ryzen 7 9700X, Linux 6.18.50. Every measurement was its own hold of the lock
  ([run.sh](run.sh)), pinned with `taskset -c 2`, one lane. `exclusive.sh` listed another process as two of the holds
  began ([busy.txt](busy.txt): a `sha256sum`), and none at the others.
- Inputs: the frozen `sqlite3.c` (SHA-256 `0a409f16…`), SQLite 3.53.2's `speedtest1.c` (`b5eaf4bb…`), Lua 5.4.8's
  sources and the five scripts of `tier1-burs-lifetimes-141-2026-11-02`.
- [first-run](first-run) has the same script's counts, times and programs at `8aeb7bdb1`, one commit earlier, on a host
  where no hold listed another process: the sweep zeroed its record buffers there (28.0 MiB more peak memory, 28.6 M
  more instructions) and is otherwise this one.
- Every table below is [summary.txt](summary.txt), which [summarize.py](summarize.py) prints from the files here, or a
  line of the named file.

## 1. The compile of `sqlite3.c`

| `-c sqlite3.c --lanes 1` | `--tier1` | `--tier1 --tier1-sweeps=back` | |
| --- | ---: | ---: | ---: |
| user instructions ([counts.txt](counts.txt), three runs) | 6,771.7 M | 5,192.6 M | -23.3% |
| user cycles, the three runs | 2,958 to 2,990 M | 2,357 to 2,429 M | |
| wall, median of 11 ([measure-compile.txt](measure-compile.txt)) | 550.5 ms | 443.4 ms | -19.4% |
| user cycles, median of 11 | 2,945.4 M | 2,343.1 M | -20.4% |
| `wait4` peak, median of 11 | 343,980 KiB | 349,616 KiB | +1.6% |
| the object's text ([objects.txt](objects.txt)) | 1,514,130 | 1,472,130 | -2.8% |
| without the inlining (`--tier1-passes=-inline`): user instructions | 3,897.3 M | 3,123.5 M | -19.9% |
| without the inlining: the object's text | 1,026,890 | 989,554 | -3.6% |

`--tier1-sweeps=none`'s object is `--tier1`'s, byte for byte, and the sweeps' object at eight lanes is their object at
one (objects.txt).

## 2. The pipeline by part (`--tier1-function-work`)

User instructions of the compiling thread (two runs each, which agree to four digits):

| part | `--tier1` | with the sweeps | without the inlining | with the sweeps |
| --- | ---: | ---: | ---: | ---: |
| front (unit, summaries, lower, expand, passes) | 2,062.9 M | 2,062.9 M | 895.7 M | 895.7 M |
| `select` | 792.9 M | 792.9 M | 368.3 M | 368.3 M |
| `emit` | 2,565.7 M | **986.4 M** | 1,281.7 M | **507.0 M** |
| **back** | 3,360.7 M | **1,781.5 M** | 1,653.0 M | **878.4 M** |
| the back half, for each optimized row of the functions with Tier 1's code | 4,644 | 2,462 | 4,707 | 2,501 |

## 3. The functions the sweeps took, and those they refused

| | `--tier1` | `--tier1-passes=-inline` |
| --- | ---: | ---: |
| functions given to the sweeps; taken; failed | 1,353; 1,315; 0 | 2,602; 2,562; 0 |
| refused: a value's type; a variadic definition; ABI records | 15; 20; 3 | 17; 20; 3 |
| the taken functions' optimized rows | 624,156 | 305,457 |
| their `emit`, the CFG consumer's | 2,118.4 M | 1,089.7 M |
| their `emit`, the sweeps' | 537.5 M | 314.2 M |
| the ratio | **3.94** | **3.47** |
| `emit` a row: the CFG consumer's; the sweeps' | 3,394; **861** | 3,567; **1,028** |
| `select` a row (unchanged) | 1,068 | 1,043 |
| their records: the CFG consumer's; the sweeps' | 288,076; 275,538 | 189,981; 177,924 |
| the refused functions: how many; their rows; their `emit` (the CFG consumer's either way) | 38; 99,547; 447.3 M | 40; 45,718; 192.0 M |

- **On the functions they take, the sweeps' `emit` is a quarter of the CFG consumer's.** #4336's gate C1 for the back
  half is 930 instructions a row for `select` and `emit` together; the taken functions are at 1,929 (1,068 + 861)
  from 4,462. `select` is now the larger share, and is #4410's second part.
- **The 38 refused functions are 45% of what `emit` still costs** (447.3 M of 986.4 M): `sqlite3VdbeExec` 260.0 M (a
  value type outside the slice), `yy_reduce` 73.1 M (a by-value aggregate), `sqlite3WhereCodeOneLoopStart` 53.7 M
  (type), `sqlite3_test_control` 10.6 M (a variadic definition).
- The report's counts for the unit, the CFG consumer's against the sweeps' (the refused functions' in both): records
  331,883 and 319,345; stores 18,824 (6,245 spills and 12,579 around calls) and 15,982; loads 32,803 and 25,341;
  recomputations 3,826 and 23,240; edge moves 19,754 and 25,931; slots 2,756 and 6,491; frame bytes 110,642 and
  136,214. The sweeps give each spilled value its own slot: no slot is shared yet.

## 4. Lua's 34 units

[function-work-lua-base.txt.xz](function-work-lua-base.txt.xz) and
[function-work-lua-back.txt.xz](function-work-lua-back.txt.xz), a compile each: `emit` 434.9 M to 131.3 M, the back
half 574.2 M to 270.6 M (`select` 138.5 M in both). The sweeps took 638 of the 646 functions with Tier 1's code (5
variadic definitions, 3 by type) and failed on none; `luaV_execute` is among the taken.

## 5. The generated code (`measure-tier1-programs --runs 11 --variant --tier1-sweeps=back`)

[programs.txt](programs.txt): each build's speedtest1 printed the same verification hash and each script clang -O0's
output, then 11 rounds in a Williams design's order. Medians:

| program | `--tier1`, cycles | sweeps, cycles | ratio | `--tier1`, instructions | sweeps, instructions | ratio | clang -O2, cycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 711.8 M | 703.8 M | **0.989** | 2,251.0 M | 2,247.0 M | 0.998 | 634.4 M |
| `arithmetic.lua` | 159.1 M | 154.6 M | 0.972 | 874.4 M | 847.0 M | 0.969 | 176.3 M |
| `calls.lua` | 106.4 M | 100.8 M | 0.947 | 482.1 M | 472.6 M | 0.980 | 99.8 M |
| `closures.lua` | 274.9 M | 280.3 M | **1.020** | 1,248.6 M | 1,274.0 M | 1.020 | 270.2 M |
| `strings.lua` | 228.5 M | 222.1 M | 0.972 | 964.3 M | 942.6 M | 0.978 | 194.4 M |
| `tables.lua` | 197.9 M | 192.4 M | 0.972 | 863.2 M | 855.0 M | 0.991 | 178.4 M |
| Lua's five (sum of medians) | 966.8 M | 950.2 M | **0.983** | 4,432.6 M | 4,391.3 M | 0.991 | 919.1 M |

- #4336's gate Q1 (the generated code no slower than today's on speedtest1 and Lua) holds on both sums, here and in
  the first run (0.9945 and 0.9831 in cycles). **`closures.lua` is 2.0% slower** in cycles and instructions; the other
  four scripts and speedtest1 are faster.
- speedtest1's wall time is its I/O's (1.9 to 2.8 s a run, a fresh database each): its cycles are the measure.

## What this record does not have

- The certificates: a function compiled with `--verify` is the CFG consumer's, so nothing here ran Tier 1's
  allocation or code certificate over the sweeps' code. The checks are the programs' outputs here, c-testsuite and the
  driver's fixtures in the tree.
- Eight lanes' times, and a loop rule, slot sharing and the families the sweeps refuse (vectors and the other value
  types, by-value aggregates, variadic definitions): #4410's and #4340's.

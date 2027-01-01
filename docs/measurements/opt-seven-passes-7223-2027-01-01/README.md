# Seven optimizer changes in one (buster#7223)

[buster#7223](https://github.com/buster14a/buster/pull/7223) brings loop tests at the end (#6076), division by constants (#7019), reuse of values and loads (#7029, #7063),
conditional moves and `lea` (#7020, #7032) and loops without what is fixed (#7030) to `buster-opt`. First the qualification of the reviewed head, then the author's measurements from while it was
written.

## Qualification of `98ef3b3d`

The review was clear at 18:25 UTC on 2027-01-01. Base `9d4cb47a9`, both on the 9700X that evening.

**Compile time is over the 1% gate.** [The sweep](opt/report.md), eight placements, each cell timed again with twice the copies:

| | mean | slowest placement | main again |
| --- | ---: | ---: | ---: |
| sqlite3.c | **1.1195** | 1.1240 | 0.9998 |
| shell.c | **1.0936** | 1.0980 | 1.0007 |

David accepted that price on 2027-01-01, for this pull request alone, when it was known as +12% and +9%.

**What it generates is within the limits.** [The runtime profile](runtime/table.md): 25 interleaved pairs of each program at three placements, 1,200 runs, all with full counters. Cycles, main = 1:

| Program | p0 | p1 | p2 | cycles | time | instructions | limit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 0.9648 | 0.9672 | 0.9635 | **0.9648** | 0.9695 | 0.9829 | 1.01 |
| speedtest1 (`main`, `-march=x86-64-v3`) | 0.9715 | 0.9743 | 0.9746 | **0.9743** | 0.9740 | 0.9786 | 1.01 |
| radbin | 0.9682 | 0.9850 | 1.0051 | **0.9850** | 0.9842 | 0.9657 | 1.01 |
| lua-arithmetic | 1.0113 | 0.9947 | 1.0090 | **1.0090** | 1.0093 | 0.9795 | 1.02 |
| lua-calls | 1.0778 | 0.9121 | 0.9832 | **0.9832** | 0.9828 | 0.9560 | 1.02 |
| lua-closures | 0.9808 | 0.9752 | 1.0268 | **0.9808** | 0.9804 | 0.9845 | 1.02 |
| lua-strings | 0.9999 | 1.0144 | 1.0037 | **1.0037** | 1.0042 | 1.0002 | 1.02 |
| lua-tables | 0.9932 | 1.0249 | 0.9919 | **0.9932** | 0.9925 | 0.9579 | 1.02 |
1200 runs, 1200 with all counters scheduled all the time, 0 over the limit

`lua-calls` reads 1.078, 0.912 and 0.983 at the three: see below for why. The programs come from the sweep's own two drivers with `-O2 --opt-strict --opt-verify`, by
[the kit](../wavefront-o1-types-2026-12-30/runtime/) of #6202. `lru-cache`, `collatz`, `lists` and `floyd` compile to the same objects as in the tables below, so those numbers hold for this head.

## While it was written

- **Base:** `9d4cb47a9`. **Head:** `451eaa97` of `claude/youthful-hypatia-pzv8yw`, built with `-O3` and the flags of `BUSTER_HOST_ARCH=znver5`.
- **Machine:** the Ryzen 7 9700X, core 2, under `exclusive.sh`, each comparison one hold of less than two minutes. User cycles, builds interleaved.
- **"Alone"** is a build with the named pass and none of the others, made by `scripts/price.sh`. Divisions in B1, `lea`, `bswap` and the return value in rax are in all of them, as "always on".

## Compile time, main = 1

| | sqlite3.c | shell.c |
| --- | ---: | ---: |
| always on | 1.010 | 1.006 |
| and loop tests | 1.010 | 1.009 |
| and the scan that the three passes share | 1.034 | 1.027 |
| scan and values | 1.059 | 1.054 |
| scan and conditional moves | 1.036 | 1.028 |
| scan and loops | 1.052 | 1.037 |
| **everything** | **1.119** | **1.093** |

40 runs each, one code placement: differences below about 1% mean nothing. The scan alone read 1.018 and 1.013 in an earlier run of the same script. Instructions are 7.7% and 6.0% up, mispredicted
branches 14% and 12%.

David accepted this price on 2027-01-01, for this pull request alone.

## Programs, main = 1

Four placements, four runs each (`scripts/go.sh`), the last column the whole head.

| | always on | + loop tests | + values | + conditional moves | + loops | everything |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| collatz | 0.254 | 0.246 | 0.255 | 0.184 | 0.254 | 0.185 |
| lists | 0.551 | 0.505 | 0.551 | 0.549 | 0.548 | 0.504 |
| floyd | 0.998 | 0.859 | 0.996 | 0.998 | 0.842 | 0.753 |
| lru-cache | 0.999 | 0.985 | 0.993 | 1.023 | 0.994 | 1.017 |
| speedtest1 | 0.998 | 0.997 | 0.985 | 1.009 | 0.998 | 0.972 |
| a maximum in an array | 0.765 | 0.733 | 0.773 | 0.484 | 0.766 | 0.511 |
| a loop with fixed values | 0.998 | 0.846 | 0.999 | 1.002 | 0.811 | 0.665 |

Lua's scripts over twelve random link orders with random paddings (`scripts/lua12.sh`), mean and standard error:

| arithmetic | calls | closures | strings | tables |
| ---: | ---: | ---: | ---: | ---: |
| 0.995 ± 0.006 | **1.042 ± 0.014** | 0.985 ± 0.006 | 1.000 ± 0.004 | 0.999 ± 0.006 |

**`calls.lua` is slower,** with 4.5% fewer instructions and 3.7% more mispredicted branches. Its time depends on the shape of single branches: over the link orders the same code takes 0.97 to 1.09 of main's
time. Main's Lua with only `ldo.o` replaced takes 1.02 to 1.03 with ours and 0.98 with clang's. Turning one `jle` over a `jmp` in our `luaD_precall` into a `jg` by hand, which saves an instruction, made that
1.09. Failed store-to-load forwards don't explain it: clang's version has the most of them and is the fastest.

## Code

36 units (SQLite, its shell, Lua). Loads are those outside of the frame.

| | instructions | loads | jumps | divides | text |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c | -1.5% | -4.3% | -3.7% | 427 to 139 | -1.1% |
| shell.c | -1.6% | -9.8% | -8.1% | 75 to 21 | -0.6% |
| lvm.c | -3.1% | -12.3% | -1.6% | 15 to 11 | -2.7% |

## Random programs

- **`scripts/rg.py`** writes functions with pointers that are null behind a test, divisors that are zero behind one, loops without a turn and up to 14 live values, compiles each with `buster-opt`
  and with clang, and calls both on the same numbers. Two faults that about 1,000 csmith programs and the corpora had passed show in 17 of its first 60 files. Since they were mended, no file
  has shown a difference:
  - the final code: 1,200 files at `-O2`, and 700 with the compiler under ASan and UBSan, 100 of them with `-fperiodic-loops`;
  - two versions shortly before it: 3,250 at `-O2`, 700 at `-O1` and 700 for `-march=x86-64-v3`.
- **`scripts/cs.py`** compares csmith's programs with clang's: 134 equal on the final code and 516 on those two versions. 100 more took too long to compare. None was different.

## After the review of `451eaa97`

The review found that an OR that puts two bytes into one place could become a `bswap`. **`scripts/bsg.py`** writes byte swaps and sums that are nearly one, 200 functions a file, and compares
buster-opt's results with clang's: 1 wrong function in 2,400 on `451eaa97`, none in 40,000 on `4649a6f0`, where 15,307 `bswap` are left. On that head `rg.py` had 600 more files and `cs.py` 63 more programs
without a difference (17 too slow). The objects of the 36 units above are the same on both heads, so the tables hold for both.

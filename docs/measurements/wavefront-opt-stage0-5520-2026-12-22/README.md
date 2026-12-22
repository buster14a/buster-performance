# Baselines for the optimizing path's next steps (buster#5520), 2026-12-22

Where do the run time and the compile time of `buster-wf-opt -O2` go, what could each planned step bring, and how far ahead are clang, ISPC,
MLIR and Forge on the same code? This is stage 0 and the first scoreboard of the plan in [buster#5520](https://github.com/buster14a/buster/issues/5520).
Nothing in buster was changed.

## Answer

- **Selection and registers are about three quarters of our run-time gap on speedtest1 and Lua.** Over clang -O2's cycles, ours takes 1.68 and LLVM's back end alone 1.14 (geomean of six programs).
  Inlining takes LLVM to 1.04. Cleanup and folding after it add nothing on average there, but 26% on `radbin`.
- **`radbin` runs 1.69 times slower as optimized code than as `-O0` code.** Half of its time is in two instructions that copy a struct with one 16-byte load right after two 8-byte
  stores ([buster#6086](https://github.com/buster14a/buster/issues/6086)).
- **`sqlite3.c` compiles in 46.1 ms, clang -O2 needs 6,090 ms** with the same timer: 132x. For znver5 it's 45.9 against 6,722 ms, 147x.
- **The compile's 227.6 M user cycles all have a stage now.** Lowering each function first with `-O0`, only for its checks, is 14% of them, and more than in the `-O0` driver.
  The encoder is close to its budget (3.0 against 2.8 M). The kernel adds 24.3 M, two thirds of it to clear 36 huge pages
  in five arenas. One small function needs 15 of them: 7.4 M kernel cycles, where `-O0` takes 0.7 M.
- **On 19 core array loops our code takes 22 times clang `-O3 -march=znver5`'s time,** since it vectorizes nothing. On loops that clang leaves
  scalar, hand-written AVX-512 is 3 to 219 times faster than clang's code.
- **On loops that clang vectorizes, ISPC 1.32 is about level:** as fast or faster on 10 of 19, and 1.1 to 2.0 times as long on 7. Two with interleaved data take it 6 and 10 times as long,
  because it gathers there. On loops that clang
  leaves scalar it's far ahead: 11 to 25 times on strict matrix products, 20 on a filter, 26 to 149 on compaction, about 50 on an early-exit search. On byte tables it gains nothing.
  MLIR reaches 36 times on the matrix product and 20 on the filter, with a schedule written for each.
- **Dropping the first lowering loses 74 of 300 errors** that `buster-wf-cc` reports.
- **LTO with a profile takes clang 9% below its own -O2** on speedtest1 and Lua. That is what is left to win past clang by those means.

## What was measured

- **buster** `2f5b6515f` (`main` at 19:41 UTC). `buster-wf-cc` is `-O0`, `buster-wf-opt -O2 --opt-strict` is ours. Drivers: `clang -O3` with the
  Zen 5 version's features, `-enable-ipra`, static, as in the records of buster#5829 and buster#5994 (`scripts/build-drivers.sh`).
- **Programs:** speedtest1 on SQLite 3.53.2 (`--size 25 --verify --testset main`), the five Lua 5.4.8 scripts of `tests/wavefront/lua`, RAD's `radbin`
  at `5b0d5f6` (`--rdi raddbg_c0g`, the input of the optimization-family study), and the loop suites of `tests/wavefront/opt_bench`.
- **LLVM arms** (clang 23.1.8, `tool/cfg.py` of the family study): `be` is SROA, mem2reg and `always_inline`, then the full -O2 machine pipeline. `bei`
  adds inlining and unit-wide analysis. `bec` adds control-flow cleanup and scalar folding.
- **Host:** Ryzen 7 9700X, CPU 2, one lock hold for each program and placement, each under 2 minutes. x86-64 baseline code unless a row says
  znver5.
- All arms print the same results, and no run failed.

## 1. Run time of whole programs

Median over three placements or link orders of the median over 25 rounds (`radbin`: 9), arms rotated. M user cycles, and in brackets over clang -O2.

| | `-O0` | **ours** | `be` | `bei` | `bec` | clang -O2 | clang -O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 2,168.2 (1.80) | 1,874.6 (1.56) | 1,417.6 (1.18) | 1,261.5 (1.05) | 1,201.3 (1.00) | 1,203.5 (1.00) | 1,203.8 (1.00) |
| `arithmetic` | 323.1 (1.82) | 290.0 (1.63) | 164.8 (0.93) | 149.5 (0.84) | 188.6 (1.06) | 177.8 (1.00) | 177.2 (1.00) |
| `calls` | 183.4 (1.86) | 154.6 (1.56) | 94.8 (0.96) | 102.6 (1.04) | 109.1 (1.10) | 98.8 (1.00) | 100.5 (1.02) |
| `closures` | 480.7 (2.20) | 416.6 (1.91) | 273.5 (1.25) | 244.6 (1.12) | 223.8 (1.03) | 218.3 (1.00) | 219.0 (1.00) |
| `strings` | 328.9 (1.76) | 291.1 (1.56) | 250.5 (1.34) | 221.8 (1.19) | 196.0 (1.05) | 186.5 (1.00) | 184.6 (0.99) |
| `tables` | 372.8 (2.16) | 327.0 (1.89) | 216.3 (1.25) | 183.3 (1.06) | 179.0 (1.04) | 172.9 (1.00) | 175.1 (1.01) |
| `radbin` | 3,316.0 (4.03) | 5,594.7 (6.81) | 1,755.2 (2.14) | 1,115.1 (1.36) | 830.4 (1.01) | 822.0 (1.00) | 823.5 (1.00) |
| **geomean without `radbin`** | **1.925** | **1.679** | **1.141** | **1.044** | **1.045** | **1.000** | **1.003** |

Instructions, millions:

| | `-O0` | **ours** | `be` | `bei` | `bec` | clang -O2 | clang -O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 7,668 | 6,365 | 4,035 | 3,655 | 3,406 | 3,516 | 3,431 |
| `arithmetic` | 2,203 | 1,902 | 936 | 868 | 998 | 990 | 990 |
| `calls` | 976 | 844 | 490 | 466 | 478 | 468 | 467 |
| `closures` | 2,256 | 1,923 | 1,257 | 1,157 | 1,115 | 1,118 | 1,117 |
| `strings` | 1,484 | 1,256 | 943 | 878 | 850 | 844 | 788 |
| `tables` | 1,859 | 1,629 | 905 | 822 | 779 | 769 | 756 |
| `radbin` | 12,746 | 10,702 | 6,212 | 4,249 | 2,960 | 2,907 | 2,900 |

Mispredicted branches, thousands:

| | `-O0` | **ours** | `be` | `bei` | `bec` | clang -O2 | clang -O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 8,632 | 8,616 | 8,478 | 8,488 | 7,793 | 7,769 | 7,787 |
| `arithmetic` | 146 | 499 | 102 | 100 | 157 | 111 | 99 |
| `calls` | 544 | 544 | 319 | 322 | 491 | 314 | 315 |
| `closures` | 1,042 | 1,078 | 1,003 | 999 | 602 | 601 | 604 |
| `strings` | 644 | 605 | 568 | 556 | 539 | 539 | 534 |
| `tables` | 591 | 592 | 593 | 593 | 592 | 589 | 588 |
| `radbin` | 6,682 | 6,617 | 6,922 | 5,236 | 3,399 | 3,293 | 3,346 |

The largest spread between placements of one arm is 8.9% (`closures`, `o0`).

## 2. What executes more than in LLVM's back end

callgrind in a container, same inputs. Lua's hash seed is fixed at build time (`-Dluai_makeseed(L)=0x5eedu`), so counts repeat to the instruction; without
that, `closures.lua` moves by 0.75% from run to run. Each executed instruction is in one class (`tool/account.py`).

| M instructions | speedtest1 | `arithmetic` | `calls` | `closures` | `strings` | `tables` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| ours | 6,402 | 1,902 | 844 | 1,937 | 1,260 | 1,630 |
| LLVM back end alone (`be`) | 4,073 | 936 | 490 | 1,268 | 947 | 906 |
| **extra** | **2,330** | **966** | **354** | **669** | **313** | **724** |
| Stack loads and stores | 795 | 417 | 165 | 248 | 90 | 268 |
| Register copies | 498 | 157 | 94 | 158 | 91 | 148 |
| `lea` | 241 | 99 | 46 | 84 | 24 | 146 |
| Sign and zero extensions | 250 | 117 | 36 | 50 | 16 | 46 |
| Constants into registers | 148 | 39 | 10 | 50 | 21 | 26 |
| Compares, tests, `setcc` | 97 | 78 | 12 | 49 | 50 | 41 |
| Other loads and stores | 117 | 31 | 9 | 26 | 4 | 14 |
| Jumps, calls, pushes, pops | 239 | 58 | -7 | 3 | 23 | 9 |
| Arithmetic and the rest | -54 | -30 | -10 | 2 | -6 | 27 |
| Share of the extra to cut for 1.10x of `be` | 83% | 90% | 86% | 81% | 70% | 87% |

**The stall in `radbin`.** The optimized code executes 16% fewer instructions than `-O0`'s and takes 1.69 times the cycles. The counter `ls_bad_status2.stli_other` counts loads that
conflict with an earlier store and have to wait for it (`results/r2.stlf.txt`; `results/radprof.*.txt` has the samples):

| Loads that conflict with an earlier store, millions | `-O0` | **ours** | clang -O2 |
| --- | ---: | ---: | ---: |
| speedtest1 | 12.7 | 9.9 | 11.8 |
| `arithmetic` | 7.4 | 8.9 | 17.4 |
| `calls` | 2.2 | 3.0 | 0.6 |
| `closures` | 2.1 | 2.5 | 1.0 |
| `strings` | 2.1 | 1.4 | 1.6 |
| `tables` | 2.0 | 3.3 | 2.5 |
| `radbin` | 57.5 | 292.8 | 69.7 |

The ten-line reproducer (`src/stlf.c`, 200 M calls):

| | M cycles | M instructions | M conflicting loads |
| --- | ---: | ---: | ---: |
| `-O0` | 1,008 | 6,000 | 0.0 |
| ours | 6,406 | 7,000 | 305.0 |
| ours, `main` at `dbf45891b` | 6,406 | 7,000 | 302.2 |
| clang -O2 | 800 | 2,000 | 0.0 |

**Patterns that single fixes would remove** (`tool/patterns.py`); they are parts of the classes above:

| M instructions of ours | speedtest1 | `arithmetic` | `calls` | `closures` | `strings` | `tables` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| buster#6074: moves of stale `double` values | 0.1 | 0.0 | 61.0 | 27.2 | 0.3 | 16.9 |
| buster#6075: set, widen and test before a jump | 81.3 | 74.3 | 14.3 | 59.1 | 35.7 | 50.6 |
| buster#6075: a constant that is tested | 108.6 | 17.2 | 0.0 | 14.7 | 15.0 | 3.7 |
| buster#6076: jumps back to a short loop test | 49.8 | 0.0 | 0.0 | 6.8 | 6.6 | 3.1 |
| buster#6065: label tables rebuilt at each call | 0.0 | 0.0 | 0.0 | 49.8 | 0.2 | 175.5 |
| buster#5772: frame set-up | 431.2 | 28.5 | 15.3 | 138.8 | 107.7 | 103.0 |

## 3. Compile time of `sqlite3.c`

Wall time of a fresh process by `wf_bench`, the same timer, input and object writing for both compilers. clang is 23.1.4, CI's.

| | ms | lowest and highest | over ours |
| --- | ---: | ---: | ---: |
| clang -O2, x86-64 | 6,089.9 | 6,081.6 to 6,112.6 | 132x |
| clang -O3, x86-64 | 6,539.0 | 6,533.6 to 6,575.6 | 142x |
| **`buster-wf-opt`** -O2, x86-64 | 46.1 | 45.7 to 46.4 |  |
| clang -O2, znver5 | 6,722.4 | 6,710.5 to 6,771.1 | 147x |
| clang -O3, znver5 | 7,186.4 | 7,169.8 to 7,195.3 | 157x |
| **`buster-wf-opt`** -O2, znver5 | 45.9 | 45.7 to 47.0 |  |

In a separate paired run with four copies of each driver, `buster-wf-cc` takes 9.14 ms and `buster-wf-opt -O2` 45.9 ms (x86-64) and 45.7 ms (znver5), so the optimizing driver takes 5.0 times `-O0`.

## 4. Where the compile's cycles go

The complete driver, sampled by address (`perf record`, no more than 55 samples a millisecond, because this kernel drops samples above
63,300 a second). `tool/stages.py` gives each address to one stage by its section or function. Cutting the driver after each stage, which was the first plan, doesn't
work: `static` functions are compiled when the last stage's code refers to them, so a cut driver compiles fewer functions.

| Stage | M user cycles | Share | Insns/token | Mispredicts/token | IPC | L1I misses, K | Op-cache misses, K | L2 misses, K | Earlier records |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Front end and ELF | 29.8 | 13.1% | 118 | 0.58 | 2.14 | 1133 | 3,943 | 281 | 21.3 |
| `-O0` lowering, for its checks | 32.1 | 14.1% | 115 | 0.93 | 1.95 | 1085 | 6,536 | 114 | 22.5 |
| Capture and side tables | 5.2 | 2.3% | 21 | 0.09 | 2.18 | 170 | 777 | 27 | 4.2 |
| B1 lowering | 45.4 | 20.0% | 188 | 1.02 | 2.24 | 1868 | 8,982 | 102 | 42.2 |
| Names across blocks | 32.2 | 14.1% | 87 | 1.12 | 1.46 | 595 | 5,349 | 53 | 32.0 |
| B2: K-LiveDCE | 15.6 | 6.8% | 53 | 0.51 | 1.83 | 175 | 1,917 | 20 | 14.5 |
| B2: K-Match | 12.0 | 5.3% | 46 | 0.39 | 2.05 | 203 | 1,669 | 19 | 11.0 |
| B2: K-RA | 24.3 | 10.7% | 81 | 0.84 | 1.81 | 329 | 3,046 | 50 | 22.6 |
| K-Emit | 16.2 | 7.1% | 73 | 0.44 | 2.44 | 337 | 2,588 | 36 | 18.5 (`rdtsc`) |
| Encoder | 3.0 | 1.3% | 15 | 0.04 | 2.70 | 92 | 719 | 24 | 7.0 (`rdtsc`) |
| Rows to columns, relocations, symbols, data | 6.8 | 3.0% | 27 | 0.09 | 2.13 | 137 | 954 | 52 | 4.4 and 2.7 (`rdtsc`) |
| Memset and memmove | 3.9 | 1.7% | 10 | 0.08 | 1.31 | 144 | 799 | 77 |  |
| Everything else | 1.0 | 0.5% | 2 | 0.01 | 0.83 | 65 | 112 | 11 |  |
| **Total** | **227.6** | | **833** | **6.14** | **1.99** | **6,333** | **37,391** | **867** | |

The same split of the `-O0` driver: front end and ELF 24.3 M, lowering and encoding 21.5 M, and 1481 K L1I misses in all.

Page faults, 1090 a compile, by the code that touches the page first: front end and ELF 41%, memset and memmove 31%, capture and side tables 20%, libc, start and exit 2%, names across blocks 2%.

**Kernel:** 24.3 M cycles for `buster-wf-opt -O2` (1158 page faults) and 6.6 M for `buster-wf-cc` (376). By the kernel function sampled: clearing pages 70%, page faults and page tables 15%, the rest 12%, output file and reads 4%. Part of it is a fixed cost:

| | user, M cycles | kernel, M cycles | page faults | ms |
| --- | ---: | ---: | ---: | ---: |
| `-O0`, one small function | 0.29 | 0.67 | 151 | 0.29 |
| ours, one small function | 0.63 | 7.37 | 234 | 1.59 |
| `-O0`, `int x;` | 0.28 | 0.64 | 135 | 0.28 |
| ours, `int x;` | 0.33 | 0.72 | 184 | 0.30 |

Both come from huge pages. The driver reserves five arenas, and each array in them has its full size from the start, so most arrays begin in a page of their own.
`sqlite3.c` touches 36 pages of 2 MB there, and one small function 15 (`results/arena-pages.txt`, counted in the container). At 0.44 M cycles to clear a page, that is 16 M of the 24.3 M.

## 5. Loops

Geomean of the time an element, over clang `-O3 -march=znver5`:

| | `-O0` | ours | ours, znver5 | clang -O3 | clang -O3, znver5 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 19 core loops | 31.03 | 21.14 | 22.27 | 5.37 | 1.00 |
| 3 `double` loops | 8.02 | 1.92 | 1.94 | 1.25 | 1.00 |
| 6 that hardly vectorize | 1.80 | 1.15 | 1.20 | 0.90 | 1.00 |

Over clang `-O3` for x86-64, our 19 core loops take 3.94, and `-O0` 5.78.

T1 to T5, microseconds a call:

| | ours, znver5 | clang -O3, znver5 | by hand | ours / by hand | clang / by hand |
| --- | ---: | ---: | ---: | ---: | ---: |
| `t1_matmul_f32_480` | 47,367.500 | 68,605.000 | 713.950 | 66.3 | 96.1 |
| `t1_matmul_f64_480` | 80,963.500 | 70,351.000 | 1,466.600 | 55.2 | 48.0 |
| `t1_matvec_f32_480` | 85.555 | 142.755 | 46.180 | 1.9 | 3.1 |
| `t1_fir_f32_taps64` | 115.757 | 65.218 | 3.068 | 37.7 | 21.3 |
| `t2_compact_u8_50` | 155.110 | 129.070 | 0.589 | 263.4 | 219.2 |
| `t2_compact_u32_50` | 153.380 | 137.150 | 2.224 | 69.0 | 61.7 |
| `t2_compact_u64_50` | 155.170 | 136.850 | 5.914 | 26.2 | 23.1 |
| `t3_find_u8_1023` | 0.206 | 0.205 | 0.004 | 51.8 | 51.5 |
| `t3_find_u8_4095` | 0.761 | 0.758 | 0.014 | 53.2 | 53.0 |
| `t4_lut16_4096` | 1.483 | 0.756 | 0.015 | 98.9 | 50.4 |
| `t4_lut64_4096` | 1.484 | 0.773 | 0.015 | 97.4 | 50.8 |
| `t4_lut256_4096` | 0.753 | 0.668 | 0.025 | 30.2 | 26.8 |
| `t5_crc_const_4096` | 5.910 | 5.909 | 0.050 | 119.1 | 119.1 |
| `t5_crc_runtime_4096` | 5.909 | 5.909 | 0.049 | 120.4 | 120.4 |

## 6. The alternative without B1

buster#5520 asked what K-RA over `-O0`'s micro-ops would give, with B1 dropped. A micro-op is 8 bytes (`wf_mop_pack`): an operation, a size, three physical registers and a
32-bit constant. It has no value, type, `volatile` or object, which the checker, inlining and a loop engine need. And a perfect allocator, which removes every stack access and
register copy above LLVM's, would leave this many instructions, over LLVM's back end:

| | speedtest1 | `arithmetic` | `calls` | `closures` | `strings` | `tables` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `-O0`'s operations, perfect allocator | 1.33 | 1.55 | 1.34 | 1.27 | 1.21 | 1.38 |
| B1's code, the same allocator | 1.25 | 1.42 | 1.19 | 1.21 | 1.14 | 1.34 |
| ours today | 1.57 | 2.03 | 1.72 | 1.53 | 1.33 | 1.80 |

## 7. Without the first lowering

`buster-wf-opt` lowers each function with `-O0` first, only for its checks. `results/checks.tsv` has 451 units through clang, `buster-wf-cc`, `buster-wf-opt`, and two throwaway drivers
without that pass (`scripts/no-first-lowering.patch`; the second has the shared checks on in B1).

| Units | clang refuses | `buster-wf-cc` refuses | of those, accepted without the first lowering | and with the shared checks on in B1 |
| --- | ---: | ---: | ---: | ---: |
| 275 with a token that no C program has there (`tests/wavefront/diag/tokens-bad.txt`) | 275 | 275 | 59 | 45 |
| 70 with one constraint error in a function body | 68 | 25 | 15 | 14 |
| 106 valid neighbours of the first group | 0 | 0 | 0 | 0 |

With the shared checks on, B1 also refuses valid code: `sqlite3.c` fails with "unexpected ')' after 'sLastToken'".

## 8. Scoreboard

Loops in C and ISPC with the same harness, digests and buffers. ISPC 1.32.0 (Debian's package, sha256 `cd2df5a5…`), `--target=avx512icl-x16`, `x32` and `x64`, `--cpu=znver5`. MLIR 23.1.8: linalg and the transform dialect (`src/*.mlir`).
Every version gives clang's bits, with multiply-add fused and not.

Nanoseconds an element. `restrict` gives clang the promise that an ISPC `foreach` makes. ISPC is at its best width for each loop.

| | ours, znver5 | clang -O3 | with `restrict` | ISPC, fused | ISPC, not fused | MLIR |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sum_i32` | 0.1891 | 0.0145 | 0.0145 | 0.0137 (x64) | 0.0137 (x64) |  |
| `sum_u8` | 0.1826 | 0.0074 | 0.0074 | 0.0074 (x64) | 0.0074 (x64) |  |
| `dot_i16` | 0.3631 | 0.0116 | 0.0116 | 0.0141 (x64) | 0.0141 (x64) | 0.0163 |
| `max_i32` | 0.4217 | 0.0063 | 0.0066 | 0.0067 (x64) | 0.0067 (x64) |  |
| `count_eq_u8` | 0.3617 | 0.0197 | 0.0198 | 0.0103 (x64) | 0.0103 (x64) |  |
| `cond_sum_i32` | 0.3922 | 0.0271 | 0.0271 | 0.0312 (x16) | 0.0312 (x16) |  |
| `popcount_u64` | 0.3685 | 0.0136 | 0.0137 | 0.0178 (x32) | 0.0178 (x32) |  |
| `aos_sum` | 0.3763 | 0.0522 | 0.0576 | 0.3208 (x32) | 0.3210 (x32) |  |
| `add_i32` | 0.3668 | 0.0145 | 0.0145 | 0.0144 (x64) | 0.0145 (x64) |  |
| `saxpy_f32` | 0.3657 | 0.0152 | 0.0152 | 0.0148 (x32) | 0.0147 (x32) |  |
| `scale_u8` | 0.3621 | 0.0186 | 0.0186 | 0.0146 (x32) | 0.0150 (x32) |  |
| `blend_u8` | 0.3960 | 0.0290 | 0.0288 | 0.0246 (x16) | 0.0245 (x16) |  |
| `clamp_i32` | 0.5063 | 0.0172 | 0.0172 | 0.0170 (x64) | 0.0170 (x64) |  |
| `i32_to_f32` | 0.2771 | 0.0135 | 0.0132 | 0.0134 (x32) | 0.0134 (x32) |  |
| `fill_u32` | 0.3666 | 0.0114 | 0.0114 | 0.0114 (x64) | 0.0114 (x32) |  |
| `copy_u8` | 0.3618 | 0.0029 | 0.0029 | 0.0057 (x64) | 0.0056 (x64) |  |
| `stencil3_u8` | 0.4694 | 0.0183 | 0.0246 | 0.0311 (x32) | 0.0327 (x64) | 0.0315 |
| `rgb_to_gray` | 0.9062 | 0.0480 | 0.0480 | 0.4983 (x64) | 0.4983 (x64) |  |
| `matmul_f32` | 0.3750 | 0.0600 | 0.0564 | 0.0634 (x32) | 0.0607 (x32) |  |
| `daxpy_f64` | 0.3725 | 0.0299 | 0.0299 | 0.0294 (x32) | 0.0293 (x64) |  |
| **geomean of the 19, over clang -O3** | **22.30** | **1.00** | **1.02** | **1.30** | **1.30** | |

At one width for all loops ISPC takes 1.83 at x16, 1.44 at x32, 1.39 at x64.

T1 to T4, microseconds a call:

| | ours, znver5 | clang -O3 | ISPC x16 | x32 | x64 | MLIR | by hand |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `t1_matmul_f32_480` | 44,884.500 | 68,641.000 | 4,868.000 | 2,843.500 | 2,739.000 | 1,926.000 | 737.450 |
| `t1_matmul_f64_480` | 80,990.500 | 70,374.500 | 7,154.500 | 6,335.000 | 6,545.000 |  | 1,497.000 |
| `t1_matvec_f32_480` | 85.645 | 142.740 | 39.765 | 39.545 | 38.210 |  | 46.466 |
| `t1_fir_f32_taps64` | 115.852 | 65.213 | 4.385 | 3.623 | 3.237 | 3.235 | 3.062 |
| `t2_compact_u8_50` | 154.735 | 131.685 | 2.975 | 1.490 | 0.885 |  | 0.595 |
| `t2_compact_u32_50` | 152.565 | 131.470 | 3.000 | 2.720 | 2.705 |  | 2.223 |
| `t2_compact_u64_50` | 155.545 | 140.875 | 5.485 | 5.560 | 6.890 |  | 4.611 |
| `t3_find_u8_1023` | 0.204 | 0.204 | 0.014 | 0.007 | 0.004 |  | 0.004 |
| `t3_find_u8_4095` | 0.759 | 0.758 | 0.065 | 0.038 | 0.014 |  | 0.024 |
| `t4_lut16_4096` | 1.483 | 0.756 | 0.831 | 0.928 | 0.756 |  | 0.015 |
| `t4_lut64_4096` | 1.118 | 0.776 | 0.831 | 0.939 | 0.776 |  | 0.024 |
| `t4_lut256_4096` | 0.753 | 0.668 | 0.780 | 0.799 | 0.671 |  | 0.025 |

**ISPC's early-exit search is not the plain loop.** At 32 and 64 lanes it reads past the hit and faults in the harness's guard-page probe.

**Forge** (`4182f6b`), its own 16 kernels, nanoseconds a call. Two of them overflow `int64_t` at the sizes that Forge's harness times, so the C reference is unsigned here (`src/forge-gen.sh`). All sums agree at the timed sizes.

| | Forge -O2 | **ours** | `-O0` | clang -O2 | clang -O3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `int_mix` | 1432.78 | 1433.27 | 1432.65 | 1429.85 | 1430.40 |
| `fib` | 25.24 | 42.21 | 22.19 | 9.89 | 9.87 |
| `branch_walk` | 158.10 | 179.87 | 170.66 | 147.15 | 148.46 |
| `reg_pressure` | 1.63 | 1.21 | 1.65 | 1.05 | 1.05 |
| `float_poly` | 273.62 | 184.75 | 816.60 | 181.75 | 181.78 |
| `memory4` | 4.87 | 0.72 | 0.72 | 4.87 | 4.87 |
| `call_chain` | 3.61 | 3.61 | 3.79 | 2.88 | 2.89 |
| `float_calls` | 2.89 | 2.89 | 8.33 | 2.16 | 2.16 |
| `memory_sum` | 5.23 | 0.90 | 0.84 | 5.23 | 5.23 |
| `memory_update4` | 1.80 | 0.90 | 1.26 | 0.82 | 0.90 |
| `call_live` | 1.62 | 1.44 | 1.44 | 1.44 | 1.44 |
| `multi_recurrence` | 38.44 | 42.21 | 47.77 | 29.20 | 29.30 |
| `branch_merge` | 75.78 | 93.52 | 87.39 | 69.63 | 69.53 |
| `float_dot4` | 1.97 | 0.81 | 2.84 | 0.76 | 0.78 |
| `store_overwrite` | 0.90 | 0.72 | 0.90 | 0.72 | 0.90 |
| `global_store_overwrite` | 0.72 | 0.72 | 1.08 | 0.72 | 0.72 |
| **geomean over clang -O2, without `memory4` and `memory_sum`** | **1.41** | **1.25** | **1.73** | **1.00** | **1.03** |

Ours over Forge, without those two: 0.89. `memory4` and `memory_sum` say little: the harness, like Forge's own, stores one element just before the call, and clang and Forge then load it together with its neighbour, which stalls as in buster#6086.

**What LTO and a profile add to clang -O2,** cycles, three placements, nine rounds. The profile comes from other inputs (speedtest1's `cte`, `fp`, `star`, `json`, `orm` and `parsenumber`; `src/train.lua`).

| M cycles, over clang -O2 | clang -O2 | with LTO | with a profile | with both |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 1,206.9 (1.000) | 1,189.8 (0.986) | 1,112.8 (0.922) | 1,103.4 (0.914) |
| `arithmetic` | 177.7 (1.000) | 181.8 (1.023) | 180.8 (1.017) | 186.3 (1.048) |
| `calls` | 100.2 (1.000) | 102.6 (1.025) | 103.7 (1.035) | 98.6 (0.985) |
| `closures` | 218.7 (1.000) | 202.4 (0.926) | 216.2 (0.989) | 172.5 (0.789) |
| `strings` | 187.5 (1.000) | 178.5 (0.952) | 174.8 (0.932) | 174.7 (0.932) |
| `tables` | 174.4 (1.000) | 150.4 (0.862) | 169.6 (0.973) | 139.9 (0.802) |
| **geomean** | **1.000** | **0.961** | **0.977** | **0.907** |

**Compile time** of the same kernels, in a cloud container (Xeon), medians. These rows compare compilers with each other, not with section 3.

**The 28 loops, source to object (20 of them in ISPC)**

| | ms |
| --- | ---: |
| buster-wf-cc (-O0) | 2.2 |
| buster-wf-opt -O2 | 9.2 |
| clang -O2 -march=znver5 | 288.9 |
| clang -O3 -march=znver5 | 226.2 |
| ispc -O3 x16 (20 loops) | 601.7 |
| ispc -O3 x32 (20 loops) | 799.8 |
| ispc -O3 x64 (20 loops) | 1378.0 |

**Forge's 16 kernels to an object:** Forge from its own IR, the others from C.

| | ms |
| --- | ---: |
| forge -O2, its IR to object | 5.8 |
| buster-wf-opt -O2, C to object | 10.4 |
| buster-wf-cc, C to object | 2.0 |
| clang -O2, C to object | 56.9 |

**The matrix product from MLIR to an object, by step**

| | ms |
| --- | ---: |
| mlir-opt, schedule | 46.0 |
| mlir-opt, lowering | 60.9 |
| mlir-translate | 44.9 |
| clang -O3 on its LLVM IR | 65.3 |

## What to keep in mind

- **`radbin`:** 68 functions of its unit still took `-O0`'s code at `2f5b6515f`, most for vectors. buster#6054 has landed since, and buster#6087 is to bring that to none. That PR reads 5,530 M
  cycles on `main` and 5,331 M with it.
- **Sampling adds cycles:** a sampled run takes 2.5% more than a counted one. Section 4's cycles are scaled to the counted 227.6 M. Its instructions and mispredicts
  add up to the counted totals as they are.
- **Section 4 samples each counter in runs of its own,** so a stage's rates mix runs.
- **The scoreboard's loops** (section 8) ran at one placement. Section 5's are medians over three. It matters for two hand-written loops: the search to byte 4,095 and the 64-entry table are
  1.6 times slower at the first placement than at the other two, and section 8 has the first.
- **Five holds of the first round hit their own limit** of 118 s. Their parts were repeated in smaller holds, as `r2.*`. The hold with the kernel's samples hit it too, so those are from
  about 98 of 120 runs.

## Files

- `results/`: every run. `st`, `lua`, `rad`, `head`: program, placement, arm, round, exit status, user cycles, instructions, mispredicts, kernel cycles, hash of the output. `al`, `t2`, `sb.*`: arm,
  placement or none, trial, then the harness's own line. `r2.*`: the second round. `functions.txt`: the 70 functions with most of the compile's cycles. `arena-pages.txt`: huge pages of each arena.
  `classes-*.txt`, `patterns.txt` and `callgrind.txt`: section 2. `checks.tsv`: section 7. `sha256.txt`: drivers, programs and inputs.
- The address samples behind section 4 (`samples.*`: event, address, samples) are archived: `ARCHIVED.tsv` says how to get them.
- `scripts/`: `build-drivers.sh`, `arms.sh` (every arm's objects), `hold.sh`, `hold3.sh`, `hold5.sh`, `hold6.sh`, `hold7.sh`, `sb.sh`, `head.sh` and `radprof.sh` (one lock hold each), `queue.sh`, `cg.sh` (callgrind),
  `jcount.sh`, `ct.sh` (compile times in the container), `no-first-lowering.patch`.
- `tool/`: `account.py`, `patterns.py`, `class_tables.py`, `stages.py`, `stage_table.py`, `tables.py`, `mkreadme.py`, `arenapages.py`; `be.pipe`, `bei.pipe` and `bec.pipe` are the LLVM pipelines.
- `src/`: the ISPC and MLIR kernels, the Forge harness and its generator, the stall reproducer, the training script, and the clang loops with `restrict` as a patch.

Binaries and objects are left out; the scripts make them.

Session: https://claude.ai/code/session_01TiDLnvQPY4D4Y1569wjUAr

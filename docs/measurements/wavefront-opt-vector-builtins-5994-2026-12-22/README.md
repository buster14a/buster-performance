# The vector builtins in the optimizing path (buster#5994), 2026-12-22

What does code that calls `<immintrin.h>`'s functions gain when `buster-wf-opt -O2` compiles their builtins itself, where they
kept `-O0`'s code, and what does compiling cost? It follows the
[vector values and operators](../wavefront-opt-vectors-5994-2026-12-22/README.md) of buster#6054.

## Answer

- **No function of RAD takes `-O0`'s code,** where main has 111.
- **`radbin` runs 0.964 and 0.965 of main's user cycles** in two holds, with the same output in all 72 runs. The instructions are
  1.004 of main's.
- **Loops of intrinsics take between as many cycles as main's and 0.28 of them.** Every intrinsic is still a call: clang, which
  inlines them, takes 3 to 54 times fewer.
- **Compiling `radbin` costs 1.015 and 1.013 of main's cycles at `-O2`,** because 21 more of its functions are optimized. They
  are 5.6% of its code and take 134 instructions for each byte of it, where the unit takes 366
  (`results/newly-optimized-in-radbin.txt`). What has no such builtin costs the same: `sqlite3.c -O2` 1.0005 and 1.0019.

## The combined head

`main` moved to `2fa933369` with buster#6067, #6049, #6070 and #6073, and a review found that `__builtin_nondeterministic_value`
evaluated its argument. Head `2a15b132` has both. Measured the same way (`results/combined/`):

| M user cycles | main | head | ratio | second hold | instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `radbin --rdi raddbg` | 5,551.0 | 5,330.7 | 0.9603 | 0.9642 | 1.0042 |
| compiling `sqlite3.c -O0` | 47.91 | 47.83 | 0.9984 | 0.9964 | 1.0001 |
| compiling `sqlite3.c -O2` | 227.74 | 227.60 | 0.9994 | 0.9985 | 1.0000 |
| compiling `radbin_main.c -O0` | 46.80 | 46.90 | 1.0021 | 1.0012 | 1.0003 |
| compiling `radbin_main.c -O2` | 149.69 | 151.94 | **1.0150** | **1.0132** | 1.0133 |

- **`radbin_main.c -O2` is above the gate of 1%.** Its 4.8 M more instructions are in every stage, in no one place: the largest
  share of a function is 14% of them (`results/combined/where-the-instructions-go.txt`). In `MemCompareI_avx2`, the largest of the
  21 functions, 673 of 1,750 instructions copy 32-byte vectors to where a call takes them.
- **`buster-wf-cc` and `buster-wf` are main's byte for byte** (`results/combined/buster-wf-cc.txt`), so `0C` is the same.
- The loops give the ratios below, 1.00, 2.97, 1.50 and 3.59.

The rest of this page is from before that merge.

## One 64-byte load of what four stores wrote

In a cloud container with an Intel processor the first version ran the loops on 64 bytes 7 times as fast as main. On the 9700X
it was no faster, and slower in one (`results/loops-one-load-or-four.txt`, where `head` is that version and `v2` the final one):

| M user cycles (M loads that waited for a store) | main | one load | four loads |
| --- | ---: | ---: | ---: |
| 1: compare 64 bytes | 53.4 (2.07) | 48.7 (1.07) | 18.0 (0.04) |
| 2: a table of 128 bytes | 130.0 (9.28) | 138.1 (15.56) | 86.8 (1.68) |

A vector of 64 bytes is copied 16 bytes at a time, as any aggregate is. Zen 5 forwards a store to a load inside it, not four
stores to one load, so `vmovdqu8 zmm` waited until all four had left the store buffer (`ls_bad_status2.stli_other`). The
instructions now load their operands by `vmovdqu8 xmm` and three `vinserti32x4`.

## Measurements

Ryzen 7 9700X, CPU 2, `perf stat`, each hold under the host's lock. Main is buster `ce1ad6db`, head `6814a09a`, both built by
`scripts/build.sh` in a cloud container and copied to the host.

| `scripts/loops.c`, 4,000 times over 16 KiB, M user cycles | main | head | clang `-O2` | main / head | head / clang |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0: compare 16 bytes, count the equal ones | 58 | 58 | 21 | 1.00 | 2.8 |
| 1: compare 64 bytes | 53 | 18 | 1.5 | 2.97 | 12 |
| 2: a table of 128 bytes, then compare | 130 | 87 | 1.6 | 1.50 | 54 |
| 3: SHA-256 with the SHA instructions | 4,282 | 1,195 | 192 | 3.58 | 6.2 |

| M user cycles | main | head | ratio | second hold | instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `radbin --rdi raddbg` | 5,530.0 | 5,331.2 | 0.9641 | 0.9647 | 1.0046 |
| compiling `sqlite3.c -O0` | 47.97 | 48.33 | 1.0074 | 1.0109 | 1.0000 |
| compiling `sqlite3.c -O2` | 227.66 | 227.78 | 1.0005 | 1.0019 | 1.0000 |
| compiling `radbin_main.c -O0` | 46.94 | 47.07 | 1.0027 | 1.0008 | 1.0000 |
| compiling `radbin_main.c -O2` | 149.13 | 151.40 | 1.0152 | 1.0126 | 1.0131 |

- **`sqlite3.c -O0` is where the code lies in memory.** The instructions are the same and so is the code of that path. With both
  drivers' code moved by 0, 16, 32 and 48 bytes, 40 rounds each, the ratio is 1.0050, 0.9987, 1.0025 and 1.0003, 1.0016 for the
  means (`results/compile-sqlite3-O0-placements.txt`, `scripts/placement.sh`).
- **Compile cost:** four copies of each driver, which differ by up to 1.9%, and 20 interleaved rounds for `sqlite3.c`, 15 for
  `radbin` at `-O0`, 10 at `-O2`. All objects are main's byte for byte but `radbin`'s at `-O2`.
- **`radbin`:** the two objects linked with 0, 1,040 and 4,112 bytes in front of the code, six interleaved rounds a hold.
- **Loops:** seven interleaved rounds. All three programs print the same.

Columns: the job or arm, exit status, user cycles, user instructions, user branch mispredicts, kernel cycles (in
`loops-one-load-or-four.txt` the loads that waited), and in the loops' files a checksum of the output. `results/sha256.txt` has
the drivers, the programs and the inputs.

## Correctness checks kept here

- `scripts/random-vectors.py` and `random-vectors.sh`: random programs on vectors, about a third of their operations shuffles or
  builtins of baseline x86-64 (`SHUFFLES=.3`), their functions split between two files. 290 programs, compared with clang as both
  files optimized, one from `-O0`'s code and one from gcc: none differ, none falls back. They were run before the change to four
  loads, which their code doesn't use.
- `scripts/planted-mistakes.py`: 66 single changes to the compiler or its interpreters. 65 are noticed by `opt_exec/builtins.c`
  or `wf_opt_test`; the 66th (`shift by a word`) changes no result, since a count above 63 gives zero at either width.
  It takes its paths and helpers from the previous record's `scripts/planted-mistakes.py`.

Session: https://claude.ai/code/session_01TiDLnuhfaKaQo7i45XzXXh

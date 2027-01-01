# buster-opt beside Zev, gcc and clang on Zev's 12 programs

**Question:** what can buster learn from [Zev](https://github.com/zev-lang/zev), a small language whose compiler writes
x86-64 itself, as buster does? Zev is at `933c88b220`, buster at `0552739f`.

- **Run times:** Ryzen 7 9700X under its lock, CPU 2, fresh processes, versions interleaved in a changing order, the
  fastest of 5 runs (first table) or 7 (the others). One code placement each, so read nothing into less than 10%.
- **Every output was checked** against Zev's `expected.json`. All binaries but Zev's are linked statically with glibc 2.39.
- **Compilers:** gcc 13.3, clang 23.1.8, no fused multiply-add. `buster-opt --wf-opt -O2 --opt-strict`. Zev, buster, gcc v3 and
  clang make code for x86-64-v3. "gcc" is plain `-O3`, as Zev's own table has it.

## The 12 programs, ms

| | Zev | buster-cc | buster-opt | gcc | gcc v3 | clang -O2 v3 | buster-opt / clang |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| collatz | 99.7 | 423.4 | 538.5 | 136.6 | 136.3 | 75.0 | 7.2 |
| floyd | 162.9 | 262.8 | 190.2 | 111.9 | 56.8 | 90.6 | 2.1 |
| lists | 343.2 | 813.7 | 739.3 | 295.1 | 249.9 | 198.6 | 3.7 |
| loop | 45.2 | 45.2 | 45.2 | 45.2 | 45.2 | 4.6 | 9.8 |
| lru-cache | 87.8 | 79.6 | 44.3 | 38.1 | 38.1 | 36.9 | 1.2 |
| mandelbrot | 295.1 | 791.3 | 174.3 | 168.3 | 164.7 | 173.4 | 1.0 |
| n-queens | 25.1 | 23.1 | 22.1 | 19.5 | 18.5 | 20.9 | 1.1 |
| quicksort | 124.1 | 131.5 | 107.3 | 103.1 | 103.5 | 104.6 | 1.0 |
| sha256 | 119.8 | 359.0 | 84.2 | 75.4 | 74.1 | 65.5 | 1.3 |
| sieve | 162.7 | 118.0 | 122.1 | 88.2 | 83.1 | 84.7 | 1.4 |
| trees | 113.6 | 344.2 | 316.9 | 232.0 | 231.5 | 282.5 | 1.1 |
| vecsum | 24.7 | 139.7 | 91.9 | 90.9 | 45.9 | 24.2 | 3.8 |
| **geometric mean** | **100.9** | **184.9** | **127.7** | **92.0** | **80.0** | **62.1** | **2.06** |

## What each missing optimization costs

Each step is done by hand in the C source (`variants/`) and compiled by the same `buster-opt`. `s0` is the source with no
step, a control for the first table.

| | s0 | Step | ms |
| --- | ---: | --- | ---: |
| collatz | 538.4 | `/ 2` and `% 2` as shift and mask | **144.3** |
| | | and the loop's test at its end | 186.9 |
| | | and no branch in the loop | 146.0 |
| lists | 736.1 | `% 997` as multiply and shift | **466.8** |
| | | and the loops' tests at their ends | **365.4** |
| | | and the sum in lanes (`_Foreach`, AVX-512) | 299.2 |
| vecsum | 91.8 | test at the end | 91.8 |
| | | and the sum in lanes (`_Foreach`, AVX-512) | **24.4** |
| floyd | 190.3 | equal index expressions computed once | 186.5 |
| | | row addresses in front of the loop | 172.1 |
| | | test at the end alone | 172.8 |
| | | both of the last two | **109.1** |
| | | and in lanes (`_Foreach`, AVX-512) | **26.0** |
| sieve | 115.2 | the count without its branch | 101.7 |
| lru-cache | 43.7 | `% 15000` as multiply and shift | 43.7 |
| loop | 45.2 | test at the end | 45.2 |

- **Together** they take the geometric mean from 127.7 to 79: division 0.86, loop tests 0.97, addresses 0.96, sieve's
  branch 0.98, lanes 0.78. The lanes need AVX-512, which clang's and gcc's columns don't use. With
  `-march=x86-64-v4 -mprefer-vector-width=512`, clang takes 90.5, 24.6 and 89.1 ms and gcc 41.6, 23.3 and 228.3 for floyd,
  vecsum and lists.
- **The division step is a stand-in.** These operands fit in 31 bits, so it uses one 64-bit product, with the
  sign's correction. The general form needs the high half of a product. `__int128` can't express that today: `buster-opt`
  takes it through the stack.

## trees: the arena, not the compiler

Zev's `trees` allocates from an arena, and the C program calls `malloc` and `free` for each node.

| C with a bump arena | ms |
| --- | ---: |
| Zev | 113.9 |
| `buster-opt` | 94.4 |
| clang -O2 | 92.5 |
| gcc -O2 `-fno-inline` | 89.7 |
| `buster-opt`, the caller tests the base case (`treesw.c`) | **62.8** |
| gcc -O3, which inlines the recursion | **36.3** |

## Compile time, in a cloud container (Xeon, 2.1 GHz), so only for comparison with each other

Median of the 12 programs, process start included (`/bin/true` takes 0.97 ms): Zev to an executable 1.91 ms, `buster-cc -c` 1.55,
`buster-opt -O2 -c` 2.45, `buster-ld` with static glibc 4.72, `gcc -O3` with its link 48.4.

Generated files of small functions with one loop each, and one `main` that calls them all (`scale.py`), ms:

| Functions | Zev | `buster-opt -O2` | `buster-cc` |
| ---: | ---: | ---: | ---: |
| 250 | 22.0 | 5.0 | 2.0 |
| 1,000 | 82.8 | 12.4 | 2.9 |
| 4,000 | 520.9 | 66.3 | 5.9 |
| 16,000 | 5,830.6 | 717.1 | 25.5 |

- **Zev's executable for 16,000 functions crashes** (SIGSEGV). Those for 4,000, 8,000 and 12,000 give the right answer.
- **`buster-opt` isn't linear here either.** 54% of the time is in `wf_b2_soa_ra_list_moves`: for each of 8,284 values it
  reads a block of up to 169,656 operations from end to end, 206 million steps twice. With the walks bounded by each value's own stretch the file takes
  352 ms instead of 611, and the object is the same. What is left grows with blocks times values, in the live rows.

## Zev's hoisted bounds check stops valid programs

`zev-probes/early.zev` looks for a zero in a matrix loop over `n` by `n` and returns at index 1. Zev's compiler replaces
the checks in that loop by one in front of it, for index `n * n - 1` (`src/ir_opt/bce/range_guards.rs`, whose comment names the benchmark
`floyd`). The program never reads that far, and is stopped by an illegal instruction, with and without `--release`. `early2.zev` has
`<= n - 1` for `< n`, which the pass doesn't match, and prints 1. `order.zev` loses two lines of output in the same way.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnsx7g7Kf6Pg1a2Ye7Q)
Model: Anthropic / claude-opus-5-6

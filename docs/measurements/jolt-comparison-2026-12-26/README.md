# Buster and jolt: one program, two compilers, one machine

[jolt](https://github.com/isthisben/jolt) (MIT, commit `ea44825`, v0.3.0) is a small language whose compiler is written in itself.
It writes signed macOS arm64 executables in one process, without an assembler or a linker. Its README says that it compiles
itself in 3.409 ms on an M5 Pro. This record asks whether that holds, how it compares with buster on the same work, and what
buster can take from it.

Buster is `9ef886cf`. Host: Ryzen 7 9700X, CPU 2, SMT sibling offline, `performance`, inputs and outputs in tmpfs, every run under
the lock. Counts without cycles come from a cloud container. 26 December 2026.

## Answer

- **Jolt's claim holds.** Its published release is reproduced byte for byte on Linux, twice over: by its own source translated to C,
  and by the macOS executable itself, run in an emulator.
- **Buster is faster on the same program although it compiles C:** 2.1 times on 117 KB, 2.9 times on 1.1 MB, 4.0 times on 11.5 MB,
  there with a sixth of the memory. Per token it takes 34.5 cycles against jolt's 100.
- **Jolt is faster from a very small source to a finished program:** 0.13 ms against 0.36 ms, because it never opens a library.
- **Jolt's one-pass code is better than buster's `-O0` and worse than its `-O2`:** 1.60 times the instructions of clang `-O2` for the
  same processor, against 2.02 and 1.31.
- **On C without macros and comments buster takes 46 cycles a token, not 68.** That is the C that the speed gate of
  [buster#6430](https://github.com/buster14a/buster/issues/6430) compares with.

## The port

`scripts/port.sh DIRECTORY` does all of it from a clean clone.

- `jt2c.c` is a back end on jolt's own C lexer and parser. It prints `selfhost/jolt.jt` as C with the same names, statements and
  nesting, so types and conversions are jolt's. `darwin.c` has the macOS calls behind `jolt build`.
- Built by clang, by buster at `-O0`, `-O1` and `-O2`, and by gcc, it writes the published release: 85,376 bytes, SHA-256
  `6adc8293daf08f7fb445f61098aea772fa2334dcf22c749ed2b9d79754ac7d9e`. ASan and UBSan find nothing on eleven of jolt's programs.
- `mac_run.py` runs that release under Unicorn with a stand-in for libSystem. It rebuilds itself with the same digest.
- `replicate.c` makes the program 10 and 100 times as large, each copy with names of its own. Branch predictors learn copies, so the
  larger inputs flatter both compilers.

The generated C isn't stored, since it is jolt's program. Its SHA-256 is `c603297e…` (`results/a.host` has the inputs').

## Compile speed

The same program as jolt's source and as C. Jolt writes a signed executable, buster an object. Jolt is the translation, built static by clang
`-O3` with buster's own host flags, which is better code than jolt's own. Fresh processes in turn; wall time from `d.wall` (15 to 101
runs), cycles from `a.tsv` and `d.tsv` (medians of 7 to 12).

| | Wall | User + kernel | Instructions, user | Page faults | Peak memory |
| --- | ---: | ---: | ---: | ---: | ---: |
| jolt, 117 KB | 1.176 ms | 4.8 + 2.1 M | 9.2 M | 750 | 5.4 MB |
| **buster `-O0`** | **0.569 ms** | 2.4 + 1.8 M | 4.8 M | 109 | 9.8 MB |
| buster `-O2` | 2.155 ms | 10.7 + 3.2 M | 21.2 M | 312 | 16.0 MB |
| tcc 0.9.27 `-c` | 1.744 ms | 8.3 + 1.4 M | 22.9 M | 319 | 3.5 MB |
| clang 23.1.4 `-O0` | 24.5 ms | 117.6 + 15.1 M | 277 M | 3,196 | 64 MB |
| gcc 16.2.1 `-O0` | 120 ms | 645 + 18.5 M | 1,555 M | 3,086 | 57 MB |
| clang `-O2`, gcc `-O2` | 367 ms, 771 ms | | | | |
| jolt, 10 copies | 8.95 ms | 37.3 + 16.6 M | 86.6 M | 5,498 | 30 MB |
| **buster `-O0`** | **3.13 ms** | 15.6 + 2.5 M | 45.1 M | 132 | 14 MB |
| jolt, 100 copies | 102.0 ms | 414 + 153 M | 863 M | 43,370 | 272 MB |
| **buster `-O0`** | **25.4 ms** | 126 + 11.8 M | 449 M | 476 | 47 MB |

From source to an executable (`g.wall`): jolt 1.107 ms, buster 0.556 ms and 0.323 ms for `buster-ld`. For a hello world: jolt 0.131 ms,
buster 0.101 and 0.257 ms.

### By stage

User mode, warm, 10 copies: 314,947 tokens of jolt, 328,698 of C (`b.*`, `scripts/stages.c`, `buster-wf --perf-stages`).

| Per token | jolt: instructions, mispredicts, cycles | buster |
| --- | --- | --- |
| Text to tokens and names | 95.1, 0.67, 45.4 | 22.1, 0.03, 6.0 |
| Parse, types, code | 136.9, 0.37, 48.8 | 115.5, 0.16, 28.5 |
| Image | 0.9, 0.00, 0.7 | in the line above |
| Signing: SHA-256 of each page | 16.6, 0.00, 4.9 | none |
| **Sum** | **249.6, 1.04, 100.0** | **137.7, 0.19, 34.5** |

- Jolt keeps a token in 24 bytes and an expression in 80, on `calloc`'s fresh pages: 27% to 31% of its cycles are the kernel's.
- Signing costs jolt about what encoding and writing the object cost buster (4.2 cycles). Each page of 4 KiB is hashed by itself, one after
  the other, although the hashes don't depend on each other.

### C as the language gate sees it

`sqlite3.c` as written and after `clang -E -P`, same tokens and functions (`f.*`; 7 warm repeats, 3 runs; the last column is 15 fresh processes
with start and kernel):

| Cycles per token | Text and names | Bodies and file scope | Encode, write | Sum | Instructions, mispredicts | Whole process |
| --- | ---: | ---: | ---: | ---: | --- | ---: |
| As written | 27.1 | 37.9 | 3.3 | 68.2 | 155.7, 0.96 | 77.6 |
| Preprocessed | **7.4** | 35.7 | 3.2 | **46.2** | 116.5, 0.65 | **52.5** |

[The design](https://github.com/buster14a/buster/blob/main/docs/buster-language.md#budget) budgets 7 cycles for the text stage of the new
language, and 24 (18 to 35) for all. The gate asks for twice the speed of the whole process on preprocessed C. On code like this that is
26 cycles for each of C's tokens, and the text stage can't contribute to it.

## Generated code

Jolt's compiler building itself, by what compiled it: instructions of its own functions, without the library's (`instructions.tsv`).

| | Instructions | Over clang `-O2`, same processor | Code |
| --- | ---: | ---: | ---: |
| arm64: **jolt** | 11.79 M | **1.60** | 56.0 KB |
| arm64: clang `-O0`, `-O1`, `-O2` | 16.71, 7.66, 7.37 M | 2.27, 1.04, 1.00 | 68.9, 58.4, 63.6 KB |
| x86-64: **buster `-O0`** | 16.09 M | **2.02** | 75.4 KB |
| x86-64: **buster `-O2`** | 10.45 M | **1.31** | 59.7 KB |
| x86-64: clang `-O0`, `-O1`, `-O2` | 14.41, 8.22, 7.98 M | 1.81, 1.03, 1.00 | 60.5, 64.5, 70.4 KB |

Instructions aren't time. On the 9700X buster's `-O0` code takes 57.7 M cycles for 10 copies, clang's 67.5 M at `-O0` and 37.1 M at `-O2`, and
buster's `-O2` 45.3 M (`c.tsv`). There is no time for jolt's arm64 code, because there was no Mac.

**Jolt's own benchmark** (`bench/compute.c`: fib(40), a sieve, a Mandelbrot set), user cycles on the 9700X: clang `-O2` 914 M, gcc `-O2` 463 M,
buster `-O0` 1,669 M, **buster `-O2` 1,788 M**. Jolt's README has its code at 1.03 times clang's time. The difference is `fib`: jolt and clang turn
the last call into a loop with a sum, and buster makes both calls.

- **`buster-wf-opt` makes no tail call at all** ([#6538](https://github.com/buster14a/buster/issues/6538)), not even to the function itself. In SQLite and Lua that hardly matters: at most 0.12 of 100
  executed instructions are calls in tail position, and none that ran calls its own function (`tail_census.py`).
- **It limits how deep a recursion goes.** With 8 MiB of stack a function that adds up a list reaches

| | buster `-O0` | buster `-O2` | clang `-O0` | gcc `-O0` | clang `-O2` |
| --- | ---: | ---: | ---: | ---: | ---: |
| Calls | 25,900 | 86,900 | 172,900 | 129,900 | 516,600 |
| Bytes of stack a call | 323 | 96 | 48 | 64 | 16 |

### Two changes tried in buster's `-O0`

Cycles over today's, mean of four code placements (`e.tsv`, `g.tsv`). Every build's output is the same.

| | speedtest1 | jolt's compiler | Lua: arithmetic, calls, closures, strings, tables | Code of `sqlite3.c` |
| --- | ---: | ---: | --- | ---: |
| **Frames as large as needed** | 0.986 | 0.963 | 0.976, 0.992, 0.977, 0.976, 0.967 | -0.6% |
| Registers by weighted uses, as jolt | **1.013** | 0.998 | 0.908, 0.949, 0.956, 0.985, 0.965 | -2.5% |

- **Frames.** `-O0` gives every function at least 256 bytes besides its saved registers, although the size it needs is known when the prologue is
  patched. With the exact size 25 of 28 comparisons are faster, 2.4% on average, at the same number of instructions, and the function above
  reaches 129,900 calls. `wf_objcheck` finds no access below the stack pointer in 24,058 functions.
- **Registers.** `-O0` gives its five registers to locals in the order of their declarations. Jolt ranks them by uses, each weighed by 8 for every
  loop around it, which is also what the language design plans. `rank_c.py` and `jt2c --rank` try that without a change to buster: a dead `&x` hides
  the losers. All 20 comparisons on Lua are faster, 4.8% on average, and all four on SQLite slower. The idea isn't new here: it is one of the
  owner's options in [buster#4961](https://github.com/buster14a/buster/issues/4961) ("homes by reference count"), which puts the counting at 1.3 to
  3.5 cycles a token, 2% to 5% of a compile, inside a design that was dropped. In today's loop it is unmeasured.

## Behaviour

| | jolt | buster |
| --- | --- | --- |
| `-o` names the input | refuses | wrote over the source, and deleted it if it had an error ([#6532](https://github.com/buster14a/buster/pull/6532) refuses) |
| Errors | file, line, column, source line, caret | file and message, seldom a line ([#6533](https://github.com/buster14a/buster/issues/6533)) |
| A failed build | leaves the last output | removes the object, as gcc and clang do |
| Random expressions | 57,120 more than its own test, from 119 other seeds: all right | |

## What came of it

- **Frames:** [buster#6537](https://github.com/buster14a/buster/pull/6537). The compile takes as long as before: means of 0.9986 to 1.0012 over eight
  corpora, slowest placement 1.0061. `frames/sweep-cc` and `frames/sweep-opt` have the tables, manifests and logs; `ARCHIVED.tsv` says where the raw samples are. They ran on
  `806b49d3e82f4967447a92c54b7ee06c75f4af82`; the pull request's `f96361ffa80e5e671ebb320afb50ec10116f2b32` has the same tree,
  `a2aadd77e55be641bdcfb80362f40259434c5ebf`.
- **No output over an input:** [buster#6532](https://github.com/buster14a/buster/pull/6532), merged as `9dbbb6926`. It asks who an input is only where what is
  known already leaves that open. That takes 40 instructions a file and no system call (`outputs-6532/steps`: `step.c` runs a batch of 300 files one
  instruction at a time). `outputs-6532/sweep-cc` and `sweep-opt` have the timings of its last change to the compiler,
  `332d4d833a2682c89f6b69ffd213a651116618ce`, over `399af41b09b315dfcfdcac909a9df4cd3392794b`.
  David decided to merge it with one case left, [buster#6541](https://github.com/buster14a/buster/issues/6541). To close that by asking every input always, once a batch writes over a
  file, costs (four copies of each executable, 25 rounds):

  | | c-testsuite, 220 files | musl, 1,336 | Lua, 33 |
  | --- | ---: | ---: | ---: |
  | `stat` with the whole path (`outputs-6532/cost`) | 3.3% | 3.0% | 0.35% |
  | relative to the directory, which is open already (`outputs-6532/cost-relative`) | 2.4% | | 0.04% |

  **Two earlier heads were over the gate because of where rare functions stood** (`outputs-6532/earlier`). `df497fd37` and `797a6a0cd` took 172 and
  42 instructions more a file and moved hot functions by 1.5 to 4 KiB. c-testsuite with `buster-wf-opt` read 1.0147 and 1.0107 at one of eight
  placements, with means of 1.0011 and 0.9999, and musl with `buster-wf-cc` 1.0047 and 1.0043 on average. In the last head the hot functions are at
  `main`'s addresses, or two cache lines further (`steps/addresses.txt`). It reads 1.0027 at the slowest for c-testsuite there, and 1.0025 on average
  for musl.

- **Tail calls:** [buster#6538](https://github.com/buster14a/buster/issues/6538).
- **An error's line:** [buster#6533](https://github.com/buster14a/buster/issues/6533), from the
  [comparison with ftlc](../ftlc-comparison-2026-12-26) of the same day.

## What isn't covered

- Jolt was timed as C that clang built, on Linux. Its release is built by itself, with 1.6 times the instructions, and starts as a
  process of macOS.
- One program and its copies. It has no macros, headers, floating point or structures by value to speak of.
- `jolt run` and `jolt watch` weren't tried.

## Files

`results/a.tsv` to `g.tsv` are `perf stat`'s counts, one line for each run and event, none multiplexed; `reduce.awk` prints the medians. `*.host` has
the host's state and the binaries' hashes, `versions.txt` buster's revision and flags. `hold-a.sh` to `hold-g.sh` are what ran under the lock. Hold a stopped
in its second part, because gcc 16 takes `bool` for a keyword, and hold d repeated that part. `perf` gave no durations, so wall times come from
`spawn.c`.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwWmZ2HQ1WHmasgVp2)
Model: Anthropic / Claude Opus 5.6

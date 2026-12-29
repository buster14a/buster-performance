# gpucc and buster compared (2026-12-29)

[gpucc](https://github.com/kklemon/gpucc) (MIT, commit `15c7fcf`, published 2026-12-27) is a C compiler in CUDA: 55,000 lines that preprocess, lex, parse,
generate x86-64 code and write ELF objects on an NVIDIA GPU. Its README says that it is 35 to 61 times faster than gcc on 31 cores, and that it compiles a Linux kernel that boots.
This record asks whether it's faster than buster, what each does better, and what buster can take over. gpucc's code isn't used, only its ideas.

**gpucc itself wasn't run.** Its times are its own (`docs/benchmarks.md`, RTX 3090). What is said about its behaviour comes from reading its source. Only its
parser for decimal constants was compiled for the CPU and tested. Buster's times are from the 9700X, on gpucc's inputs with gpucc's flags.

## Answer

| | buster | gpucc | Better |
| --- | --- | --- | --- |
| SQLite and its shell | **14.8 ms**, one core, a new process | 62.8 ms with a warm daemon, 212 ms without | **buster, 4.2 and 14 times** |
| zlib, Lua, zstd (31 of 32 files), mbedTLS, one core | 3.5, 7.4, 7.6, 13.9 ms | 21.0, 29.5, 34.4, 48.7 ms warm | **buster, 3.5 to 6.1 times** |
| FFmpeg 7.1, all 1,891 files, one core | 304 ms | 215 ms warm, 426 ms cold | gpucc warm, 1.4 times |
| … eight cores | **67 ms** | the same | **buster, 3.2 and 6.3 times** |
| Linux 6.12.6 | **refused** | 1,648 files in 0.57 s warm, boots in QEMU | **gpucc** |
| Speed of the code, time over gcc -O0's | -O0: 0.7 to 1.8. -O2: 0.5 to 1.3 | 0.8 to 3.8 | **buster** |
| Wrong programs | refused with a message, though not all | compiled, exit status 0 | **buster** |
| General inline assembly, `-mcmodel=kernel`, `-funsigned-char` | no | yes | **gpucc** |
| One command for a whole project, on all cores, with linking | no: one thread, `-c` only | yes | **gpucc** |

**What to take over, in this order:**

1. **General inline assembly** ([#6957](https://github.com/buster14a/buster/issues/6957)). It's 6 of the 7 files that buster refuses in gpucc's corpora (`.p2align` twice, `cpuid` twice, `rdtsc`, a `mulq` loop; the seventh is `__alignof`,
   [#6842](https://github.com/buster14a/buster/issues/6842)), and what stands between buster and a kernel. buster matches whole templates against a list. gpucc gives operands registers by their constraints and assembles the text itself, with an assembler of 2,448 lines, a formatter
   of 1,208 and an ELF merger of 721. That was enough for all 8,440 functions of Linux that need it. [#6801](https://github.com/buster14a/buster/issues/6801) and
   [#6803](https://github.com/buster14a/buster/issues/6803) each ask for one more template.
2. **Two gaps in `buster-opt`** ([#6958](https://github.com/buster14a/buster/issues/6958)) that make mbedTLS's SHA-256 slower than gcc `-O0`'s, 2.65 against 1.94 billion instructions ([issues/results.txt](issues/results.txt)). `s->A[4]` puts the member's
   offset into an index register: 2,370 memory operands in four projects, nearly none in gcc's code. A patch of 16 lines removes them. And a rotation of a value that is read twice stays two shifts. Hash
   functions write it that way: 1,431 rotations are found and at least 2,824 aren't. With both, SHA-256 takes 1.66 billion.
3. **Batches for `buster-opt`.** It refuses manifests, so each file is a process. FFmpeg takes 3.9 s on one core and 0.8 s on eight. How much of that a batch would save isn't measured: for `-O0` and
   Lua a process a file costs 3 times a batch ([#5249](https://github.com/buster14a/buster/issues/5249)).
4. **Evidence for two parked designs,** [#5717](https://github.com/buster14a/buster/issues/5717) and [#5863](https://github.com/buster14a/buster/issues/5863), [below](#the-two-parked-designs).
5. **An answer for C to [#6439](https://github.com/buster14a/buster/issues/6439)'s question,** [below](#can-a-gpu-win).

## Compile time

[results/compile-time.txt](results/compile-time.txt). Milliseconds, medians of 15 rounds in an order drawn anew each round, sources in the page cache, new objects in tmpfs. gpucc: best of 2 or 3 runs.

| Files | buster -O0, one core | eight | buster -O2, one core | eight | gcc -O0, 15 threads | gpucc, daemon | gpucc, new process | gcc -O0 over buster, over gpucc |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| gpucc's own test, 1 file | **1.4** |  | 2.0 |  | 24.2 | 15.9 | 150 | 17, 5 |
| zlib 1.3.1, 15 | **3.5** | **5.3** | 17.1 | 5.3 | 62.0 | 21.0 | 159 | 18, 6 |
| Lua 5.4.7, 33 | **7.4** | **6.7** | 42.6 | 9.3 | 134 | 29.5 | 171 | 20, 8 |
| zstd 1.5.6, 31 | **7.6** | **6.6** | 42.7 | 11.6 | 741 | 34.4 | 198 | 112, 47 |
| mbedTLS 2.28.9, 96 | **13.9** | **8.6** | 107 | 28.6 | 266 | 48.7 | 319 | 31, 8 |
| SQLite 3.47.2, 2 | **14.8** | **10.9** | 48.2 | 38.7 | 1,842 | 62.8 | 212 | 169, 61 |
| FFmpeg 7.1, 1,891 | 304 | **67.2** | 3,882 | 785 | 7,893 | 215 | 426 | 118, 35 |

- **"Eight cores" are eight `buster-cc` processes** with shares fixed before by file size. buster has no option for that. gpucc needs one command.
- **mbedTLS and zstd without `__GNUC__`,** which gpucc doesn't define either: so both compilers see the same C, without most inline assembly. zstd is also without its
  SSE2 code and `zstd_compress.c`, whose `cpuid` buster refuses. gcc and clang have `__GNUC__`.
- **FFmpeg with its own include paths.** With those of gpucc's script, clang refuses 31 of the 1,891 files and gcc 13.3 refuses 28, because `-Ilibavutil` puts FFmpeg's `time.h` and
  `internal.h` before others. buster accepts every file that clang accepts there (1,860). gpucc's table counts all 1,891 as compiled.
- **The factors in gpucc's README** compare with gcc `-O0`, and for Linux with gcc `-O2`, since the kernel doesn't compile at `-O0`. The last column has the same factor for buster, each on its
  own machine.
- **More processes don't always help.** zlib's 15 files are done before eight processes have paid for their start.

## Can a GPU win?

#6439 asks whether a GPU can compile faster than eight Zen 5 cores. **For C, gpucc on an RTX 3090 doesn't:** 215 ms against 67 on FFmpeg. A newer card would narrow that. Its stages say why:

| Share of gpucc's GPU time | SQLite | FFmpeg | Linux, 1,648 files |
| --- | ---: | ---: | ---: |
| Lexing, brace matching | 0.9% | 3.0% | 5.5% |
| Preprocessing | 24% | 16% | 23% |
| Declarations | 35% | 20% | 34% |
| Function bodies to IR | 29% | 53% | 33% |
| Registers, x86-64, ELF | 11% | 8% | 4% |

- **What a GPU does 100 times faster was never the cost.** 5.8 billion tokens a second in the lexer end as 0.1 billion for FFmpeg.
- **Bodies use one lane of 32.** `k_arch_d_parse_to_ir` returns at once in all others (`arch_d.cu:4128`), so the GPU is a machine with 1,640 slow scalar cores. Its author tried one file a
  thread, one a block, up to 8 lanes a warp and a small parser for simple functions. The defaults are one lane and the full parser. That agrees with buster's own census
  ([#5260](https://github.com/buster14a/buster/issues/5260)).
- **It needs many files.** One file of 231 lines takes 15.9 ms, buster 1.4.
- **For the new language** this moves the question to bodies. If a body still has to be read in order, the GPU has only its number of cores.

## The two parked designs

- **#5717's versioned macro table works.** gpucc finds and decodes all directives of all files once, in any order. One ordered pass a unit follows the directives and writes a row for
  each definition: which text, from when, until when (`PpMacroVer`, 16 bytes). Text between directives is then expanded in any order, each piece with its time. By its comments, 93 to 98% of
  the pieces are copied, from the text or from a cache of earlier expansions. Its `#if` lines are compiled once to a small bytecode and run for each unit.
- **#5863's fixed declarations work, at a price.** Declarations are finished first, then all bodies are lowered at once from tables that only grow. In exchange a body also sees names
  declared after it, and literals lie in the order in which workers came to them, so two runs can write different objects. buster allows neither.
- **Large functions are split:** the arms of a `switch`, the branches of a long `if` chain or groups of statements go to different workers and are joined after. Its README names
  `sqlite3VdbeExec` as the reason.
- **Neither says anything about one thread,** where both designs gain nothing.

## What gpucc gets wrong

From its source, except the first row, which was run:

| | |
| --- | --- |
| **Decimal constants** | `0.3` becomes 0.30000000000000004. 13,013 of the 48,295 different `double` constants in FFmpeg's text are wrong by up to 3 units in the last place, 21 of SQLite's 207 ([results/float-constants.txt](results/float-constants.txt)). `float` constants were right. Its parser multiplies by `pow(10, e)`. Run on the CPU with glibc's `pow` |
| **Errors** | No message for a wrong program: `#error` and `_Static_assert` are skipped, and the function compiler's error code is only ever 0 or an overflow. Overflows of its tables print a warning at most, and the exit status stays 0 |
| **Limits** | `case 0 ... 1000:` covers 257 values. Cases after the 1,024th are dropped. A full table of literals gives the next one offset 0 |
| **Types** | `_Complex` is skipped like `auto`. `long double` is computed and stored as `double`. `L"…"` in an expression has bytes for elements. `goto *p` emits nothing |
| **Unwinding, debugging** | no `.eh_frame`, no DWARF |
| **Made for its benchmarks** | Whether some `static inline` functions are inlined depends on `BUG`, `fxsr`, `ia32` or `compat` in the names of what they call (`arch_d.cu:1985`). Linux's `__const_hweight64` is recognized by its first and last tokens (`gpu_decl_pass.cuh:1674`) |

Its tests are 523 lines in three files. The kernel's configuration, file list and initramfs aren't in the repository, so the boot can't be repeated from it.

buster isn't complete either: [#5564](https://github.com/buster14a/buster/issues/5564) lists constraint violations that it accepts.

## Speed of the code

gpucc's own five programs ([results/run-time.txt](results/run-time.txt)), over gcc 13.3's `-O0` and `-O2` on the same machine. gpucc's columns are wall times from its table (EPYC 7H12),
buster's are user times in a cloud container (Xeon), where two sets of runs differed by up to 30%. Read them to one digit. zstd over gcc `-O2` compares different things: gcc's 5 ms leave out what
gpucc's 19 contain. All outputs are equal. zstd's `cpuid` was taken out for buster (`scripts/zstdfix.sh`).

| Time over gcc's | -O0: buster -O0 | buster -O2 | gpucc | -O2: buster -O0 | buster -O2 | gpucc |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| zlib, 4 MB | 0.7 | **0.5** | 0.8 | 2.0 | **1.4** | 2.6 |
| Lua, `fib(32)` | 0.9 | **0.7** | 1.8 | 2.3 | **1.8** | 4.6 |
| zstd, 4 MB | 1.3 | **0.7** | 1.8 | 7.0 | 3.6 | 3.1 |
| mbedTLS, SHA-256 of 16 MB | 1.8 | **1.3** | 3.8 | 3.6 | **2.6** | 7.2 |
| SQLite, 10,000 rows | 0.8 | **0.5** | 1.6 | 2.7 | **1.7** | 2.5 |

- **gpucc's README calls its code competitive with gcc -O0.** By its own table that's zlib. The other four are 1.6 to 3.8 times slower, and four of five are larger.
- **FFmpeg:** 50 of its test programs for `libavutil` and `libswscale` print the same with buster's objects, `-O0` and `-O2`, as with gcc's ([results/ffmpeg-tests.txt](results/ffmpeg-tests.txt)).
  Of the other seven, five print something else on each run, one is slow and one doesn't build.

## Linux

2,639 units of 6.12.6's defconfig, each with its own `-I`, `-D` and `-include` options. clang accepts 2,560 (most of the others need generated files).

- **28 of the 39 options** that at least 100 units use (warnings left out) **are refused** ([results/linux-options.txt](results/linux-options.txt)). Among them `-mcmodel=kernel`, `-mno-sse`, `-mno-red-zone`, `-funsigned-char` and `-fshort-wchar` change the
  code. Some others could be accepted as they are, like `-fintegrated-as` and `-mno-3dnow`.
- **Without those options,** 10 of the 2,560 compile. 2,516 stop at `register unsigned long current_stack_pointer asm("rsp")` at file scope. With that line changed, 2,472 stop at an
  alignment above 4,096. After both comes the inline assembly. 25 weren't copied to the 9700X.

## Not worth taking over

- **Lanes that execute the same function** (its architectures A and B, the lean parser): it left them itself.
- **Its daemon:** 12 of its 16 ms for one file are the GPU's. buster needs [#5249](https://github.com/buster14a/buster/issues/5249) for other reasons.
- **Functions shared by units** compiled once: [#5261](https://github.com/buster14a/buster/issues/5261) measured that for buster and closed it.

## Running it again

`plan.py` writes manifests and arm files, `split.c` times them, `accept.sh` and `linux.py` count what compiles, `rt.sh` and `rtbench.py` are the five programs, `fft.sh` FFmpeg's tests, `float-constants.cpp` gpucc's parser.
buster is `3ee23462`, built with clang 23.1.8 and the release flags, SHA-256 `31ff1819…` (`buster-cc`) and `be6faa9b…` (`buster-opt`).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnuE59xE2BhKJ2znUgQ)
Model: Anthropic / claude-opus-5-6

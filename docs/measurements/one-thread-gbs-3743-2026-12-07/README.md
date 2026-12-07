# Why one thread is not at several GB/s: main `86ddcaf3b` on four corpora (buster#3743, 2026-12-07)

The owner asked for a fresh reading of why one thread does not compile at several GB/s yet, what stops it and what
would have to be removed or added, over all four corpora and not `sqlite3.c` alone. This record is the measurements:
no change to the compiler. Issue: [buster#3743](https://github.com/buster14a/buster/issues/3743).

Everything is the Ryzen 7 9700X's (`benchpress`), under its lock, one hold a list, a Release build for `znver5` of
buster's main `86ddcaf3b` (with the default debug information, where the 9700X job builds without: one placement of
the code). Whole fresh processes on one hardware thread (CPU 3, `taskset` outside `perf stat`), started by the
`runset2` of
[tape-small-memory-3743-2026-12-03](../tape-small-memory-3743-2026-12-03) from a list of command lines, with their
objects on tmpfs. The core ran at 5.53 GHz (80.1 M cycles in 14.49 ms of task clock).

The corpora, each by the default command (`-c`, which is the tape path since buster#4132; `scripts/lists`):

| | units | command line | entered bytes | final tokens |
| --- | ---: | --- | ---: | ---: |
| SQLite | 1 | the 9700X job's (`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`, the host's headers) | 9,507,037 (the main file) | 716,157 |
| the RAD Debugger at `5b0d5f6` | 5 | the frozen bundle's `options.sh` (`-w`, its own headers) | 74,198,362 (`units.tsv`) | 9,705,032 |
| Lua 5.4.8 | 34 (`src/*.c`) | `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`, the host's headers | 9,979,677 | 576,243 |
| musl 1.2.5 | 1,355 | the tcc comparison's lines (`-std=c99 -nostdinc -ffreestanding ...`, no `-w`), and the same with `-w` | 57,228,556 | 5,121,874 |

*Entered bytes*: every file a unit reads, each once a unit (`-E`'s line markers, `scripts/tokens.py`; RAD's from the
bundle), so a header that 1,355 units include counts 1,355 times. *Final tokens*: what the generator reads, counted
from `-E`'s text by a regular expression (it gives 716,136 for `sqlite3.c`, where clang counts 716,157).

## Where main stands

`results/stat-*.txt`, `scripts/table.py`. Medians of 20 runs (RAD 10, musl 5); the counters are means of as many.

| | wall | GB/s of entered bytes | M tokens/s | user cycles | the kernel's | instructions | mispredicted | page faults | units the path left |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 14.11 ms | 0.674 | 50.8 | 73.05 M | 7.05 M (8.8%) | 176.18 M | 820 K | 1,068 | 0 |
| RAD's five | 124.63 ms | 0.595 | 77.9 | 596.4 M | 86.3 M (12.6%) | 1,861.0 M | 4,583 K | 14,491 | 0 |
| Lua's 34 | 40.70 ms | 0.245 | 14.2 | 151.3 M | 65.7 M (30.3%) | 343.2 M | 1,747 K | 7,211 | 0 |
| musl's 1,355, as its lines are | 0.999 s | 0.057 | 5.1 | 2,857 M | 2,202 M (43.5%) | 6,730 M | 22,722 K | 325,616 | 291 |
| musl's 1,355 with `-w` | 685.7 ms | 0.083 | 7.5 | 1,781 M | 1,666 M (48.3%) | 3,968 M | 14,697 K | 235,458 | 114 |

For each final token:

| | cycles | of them the kernel's | instructions | mispredicted |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 111.9 | 9.9 | 246 | 1.14 |
| RAD's five | 70.3 | 8.9 | 192 | 0.47 |
| Lua's 34 | 376.6 | 114.1 | 596 | 3.03 |
| musl with `-w` | 672.9 | 325.2 | 775 | 2.87 |

At 3 GB/s of entered bytes the whole of `sqlite3.c` is 3.17 ms, 17.5 M cycles, 24.5 a token; RAD's five 24.7 ms;
Lua's 34 units 3.3 ms, 0.54 M cycles a unit; musl's 1,355 units 19 ms, 77 K cycles a unit. Main is 4.5, 5.0, 12 and
52 (36 with `-w`) times that.

(`stat.sh` sorts its wall times as text, which is the numbers' order where they have as many digits; musl's default
row has two readings over a second, and its median above is put right by hand, 998.9 ms for the 994.6 the file
prints.)

Against the tape path's page (`docs/tape-path.md`, "Where it stands", at `c62f0a949`): `sqlite3.c` read 12.68 ms,
64.2 M user cycles, 161.44 M instructions, 782 K mispredictions and 4.75 M of the kernel's there. Main is 11% slower
by the wall, on 9% more instructions; `tools/ci/compile-instructions.txt` has where they came from (#4132's checks
+3.82%, #4200's homes +4.63%, the rest under 1%). The kernel's share moves with the machine's free huge pages and
is not a reading of the tree alone.

## The dispatch slots (user mode, 8 a cycle)

| | retired | dispatched on a wrong path | no op from the front end | waiting on the back end | retired ops / 8 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 28.6% | 12.3% | 45.3% | 13.3% | 20.9 M cycles of 73.05 M |
| RAD's five | 36.8% | 9.3% | 33.8% | 18.9% | 219.2 M of 596.4 M |
| Lua's 34 | 26.5% | 12.8% | 49.1% | 11.8% | 40.1 M of 151.3 M |
| musl with `-w` | 26.5% | 7.5% | 47.8% | 17.8% | 471.5 M of 1,781 M |

`ex_ret_ops`, `de_src_op_disp.all`, `de_no_dispatch_per_slot.no_ops_from_frontend` and `.backend_stalls`, each
over 8 times the user cycles. The last column is what today's retired ops would take on a machine that fills every
slot: with the kernel's cycles as they are, `sqlite3.c` would be at 1.87 GB/s. Today's instructions, executed
perfectly, are not several GB/s.

## Where the user cycles are

`profiles/*.cycles.txt` (`cycles:u`, a sample every 100,003, 300 compiles of `sqlite3.c`, 40 passes over RAD's
five, 100 over Lua's, 4 over musl's), summed by `scripts/agg.py`'s prefixes of the symbols:

| | `sqlite3.c` | RAD | Lua | musl `-w` |
| --- | ---: | ---: | ---: | ---: |
| the front: text to tokens and names | 22.1%, 16.2 M | 24.8% | 21.0% | 10.3% |
| the front: skipped groups | 2.9%, 2.1 M | 1.0% | 6.4% | 3.7% |
| the front: directives, macros, files | 7.5%, 5.5 M | 10.6% | 25.5% | 12.0% |
| the front: segments and windows | 8.6%, 6.3 M | 9.7% | 20.1% | 17.0% |
| the generator: a window's scan, pairs, homes | 2.9%, 2.1 M | 3.6% | 1.0% | 0.7% |
| the generator: declarations, types, initializers | 10.2%, 7.4 M | 15.7% | 8.5% | 8.2% |
| the generator: statements, expressions, code | 43.0%, 31.4 M | 30.3% | 9.0% | 6.2% |
| the path's entry and object | 0.7% | 0.8% | 0.6% | 1.6% |
| outside the path | 1.8% | 2.9% | 7.5% | 39.4% |

Of musl's 39.4% outside the path, 23.1% is the full pipeline's symbols (`check_input_`, `parse_`, `pp_`, `type_`,
`refine_`, the lexer and the stages after them): the 114 units the path leaves, each compiled again. The driver's
reading of the command line and the predefined macros (`c_option_find`, `check_driver_`, `check_request_`,
`pp_parse_options`, `pp_predefines`) is 6.3%.

The mispredicted branches by the branch itself (`profiles/*.mispredicted.txt`, `perf record -j any`): in
`sqlite3.c` the generator has 71%, the lexer 12% and the front's rest 16%; in RAD 53%, 23% and 22%; in Lua 24%, 18%
and 47%.

`profiles/*.kernel.txt`: clearing pages is 23% of the kernel's cycles in `sqlite3.c`, 16% in RAD and 8% in Lua,
where listing the search directories (`btrfs_real_readdir`, `filldir64`) is another 8%.

## `sqlite3.c`'s bytes by class

`scripts/gen.py` makes inputs of one kind of byte each from `sqlite3.c` and its preprocessed text, and
`scripts/ladder.sh` compiles each as `sqlite3.c` was (`-c -w`, every one written by the tape path):

| input | bytes | tokens | wall | GB/s | user cycles | the kernel's | instructions a cycle | mispredicted | user cycles a token |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| its block comments, repeated to its size | 9,507,042 | 4 | 1.25 ms | 7.63 | 5.61 M | 2.06 M | 3.31 | 37 K | |
| the file inside `#if 0` | 9,507,071 | 4 | 0.90 ms | 10.5 | 3.69 M | 1.96 M | 2.58 | 32 K | |
| a table of bytes, `0x..,` to its size | 9,507,006 | 3,755,849 | 5.24 ms | 1.81 | 26.0 M | 3.67 M | 3.84 | 10 K | 6.9 |
| its file scope without the bodies | 627,212 | 146,688 | 1.68 ms | 0.37 | 7.86 M | 2.11 M | 3.16 | 69 K | 53.6 |
| one function of median size 7,215 times | 2,992,623 | 666,168 | 7.28 ms | 0.41 | 36.1 M | 5.07 M | 3.91 | 97 K | 54.3 |
| one large function 1,758 times | 2,987,097 | 930,756 | 8.83 ms | 0.34 | 45.2 M | 4.45 M | 3.97 | 98 K | 48.5 |
| its preprocessed text (`-E -P`) | 2,358,073 | 716,136 | 10.42 ms | 0.23 | 52.3 M | 3.65 M | 2.45 | 599 K | 73.0 |
| `sqlite3.c` | 9,507,037 | 716,157 | 14.11 ms | 0.67 | 73.05 M | 7.05 M | 2.41 | 820 K | 102.0 |

- Comments and skipped groups already pass at 7 to 10 GB/s, the process's start included.
- The file's 0.67 GB/s is its code at 0.23 GB/s of code text with three times as many bytes of comments, skipped
  groups and white space around it, which cost about a twentieth of the cycles.
- Preprocessing (the headers, directives, macros, comments and skipped groups) is the difference between the last
  two rows: 20.7 M user cycles, 28%, and 3.4 M of the kernel's.
- The two repeated functions are the same generator with its branches predicted: 0.10 to 0.15 mispredictions a
  token for 0.84, 3.9 to 4.0 instructions a cycle for 2.45, 48 to 54 user cycles a token for 73. `sqlite3.c`'s
  176.2 M instructions at that rate would be 44.6 M cycles, 1.0 GB/s with the kernel's as they are.

## The same file through the standalone vector kernels

In-process benchmarks of the same build on the same file, CPU 3 (`results/bench-*.txt`):

| | time | |
| --- | ---: | --- |
| `c_tokenize` (the block lexer of `c_lexer.c`) | 1.635 ms | 5.82 GB/s, 0.943 cycles a byte |
| `refine_tokens` (identifiers interned) | 1.219 ms | 5.74 cycles a raw token |
| the two together | 2.871 ms | 3.31 GB/s |
| `benchmark-preprocessor` (lexing and interning included) | 10.097 ms | 63.9 cycles an output token |
| the vector parser, to parents and roles | 3.741 ms | 28.8 cycles a token |
| the tree's columns | 1.214 ms | 9.3 cycles a token |

Lexing the file and interning its names alone is the whole of a 3 GB/s compile.

## Small units: the process, the headers, the units the path leaves

- **An empty unit** (100 of them, `results/stat-empty.txt`): 0.167 ms, 191.5 K user cycles and 611.0 K of the
  kernel's, 86 page faults. `profiles/empty.cycles.txt`: `pp_predefines` and the `printf` family it calls are about
  30% of the user cycles.
- **The units' preludes alone** (each file cut after its last `#include` line, `scripts/q4.sh`; 25 of Lua's units
  and 1,343 of musl's have one that stands alone):

  | | a unit, whole | its prelude alone | tokens a unit, whole | its prelude's |
  | --- | ---: | ---: | ---: | ---: |
  | Lua | 4.45 M user + 1.93 M kernel cycles | 3.44 M + 1.73 M | 16.9 K | 10.4 K |
  | musl `-w` | 1.31 M + 1.23 M | 1.04 M + 1.09 M | 3,780 | 3,522 |

  About four fifths of a unit's cycles in both are spent before the unit's own code. (Lua's two columns are over
  different sets of units, 34 and 25.)
- **Every unit in one process on one lane** (`--lanes 1 -c a.c b.c ...`, objects in the working directory):

  | | a process a unit | one process | user cycles | the kernel's | page faults |
  | --- | ---: | ---: | ---: | ---: | ---: |
  | Lua's 34 | 40.70 ms | 32.38 ms | 151.3 M to 136.7 M | 65.7 M to 41.4 M | 7,211 to 4,440 |
  | musl's 1,336 of distinct names, `-w` | 662.1 ms | 361.1 ms | 1,715 M to 1,229 M | 1,618 M to 753 M | 226,684 to 107,917 |

  One process is 1.26 and 1.83 times as fast. In it a musl unit still takes 81 page faults and 563 K of the kernel's
  cycles, and reads its headers again.
- **The units the path leaves** are compiled twice. With musl's own lines 291 leave, 236 of them for one warning
  (`-Wshift-op-parentheses` in musl's `include/endian.h`), and the library takes 0.999 s for 0.686 s with `-w`.

## Later the same day: what a process and its headers cost, by what removes them

The owner asked whether a solution exists that leaves a traditional compiler as it is: one process a unit, the
same command, nothing kept between runs. Two ceilings bear on that (`scripts/q6.sh` to `q8.sh`, `shadow.py`;
same build, same CPU, tmpfs).

**A process that does nothing.** A static `int main(void) { return 0; }` through the same runner, 100 of them:
54.7 us each, 58 K user and 196 K kernel cycles, 29 page faults. An empty unit by the compiler: 172 us, 194 K and
634 K, 89 page faults. The compiler's own start and end are 574 K cycles a process more than a process costs.

**Headers without their declarations.** `shadow.py` takes each unit's prelude (above; `sqlite3.c`'s is the headers it
includes itself, RAD's is `<tmmintrin.h>` and `<immintrin.h>` with the bundle's options), finds every header it
enters from `-MD`'s rule, and makes two trees of them: a copy, and a copy in which every line that is not a
directive's is empty. The preludes are compiled against each. The difference is what the headers' declarations
cost; what is left of the second is the process, the files and the directives.

| cycles a unit, user + kernel | the whole unit | its prelude, the headers as they are | its prelude, directives alone | an empty unit |
| --- | ---: | ---: | ---: | ---: |
| Lua (25 units with a prelude; the whole over 34) | 6.38 M | 3.36 M + 1.44 M | 1.94 M + 1.20 M | 0.19 M + 0.63 M |
| musl `-w` (1,338 units) | 2.54 M | 0.90 M + 1.07 M | 0.59 M + 1.09 M | |
| `sqlite3.c` | 80.1 M | 5.5 M + 2.3 M | 2.9 M + 1.9 M | |
| a RAD unit (the five's mean; the two intrinsic headers alone) | 136.5 M | 14.6 M + 4.4 M | 3.0 M + 2.1 M | |

So, of a whole unit:

| | the process's start and end | the headers' files and directives | the headers' declarations | the rest: the unit's own code, a second compile |
| --- | ---: | ---: | ---: | ---: |
| Lua | 13% | 36% | 26% | 25% |
| musl `-w` | 33% | 33% | 11% | 22% |
| `sqlite3.c` | 1% | 5% | 4% | 90% |
| RAD (the two headers alone) | 1% | 3% | 10% | |

`profiles/lua-shadow.cycles.txt` and `muslw-shadow.cycles.txt`: with nothing but directives in the headers, the
front's directive functions (`front_segment`, which holds `front_directive`, `front_condition`, `front_lex_line`,
`front_skip`, `front_define_from`, `front_evaluate`, `front_include_find`) are 85% of Lua's user cycles, 1.75 M a
unit; the headers Lua and `sqlite3.c` enter hold 9,005 directive lines in 171 files, 4,180 of them `#define`.

Sharing a prelude between units would find little to share: Lua's 25 preludes are 25 different ones, and musl's
1,343 units have 522 different sets of includes (the ten commonest cover 458 units).

(The copies are on tmpfs and the originals on btrfs, so the kernel's columns of the copy and of the earlier
prelude rows differ by the file system; Lua's prelude read 24.49 ms from the originals and 23.02 ms from the copy.
`sqlite3.c`'s prelude leaves out headers that give no token of their own to the file.)

## What a reader should not take from this

- One build, one placement of its code, one hold a row: differences under about 2% between rows mean nothing.
- `agg.py`'s stages are sums over symbol prefixes, not clocks; `front_segment` and `front_window_fill` hold what
  the compiler inlined into them.
- The prelude and one-process rows bound what sharing headers or a process could give; neither is a design.
- The machine was shared: each `stat-*.txt` has the load and the busiest processes before and after its hold. One
  hold of this study's (`prof.sh muslw 4`) kept the lock for 7.7 minutes while `perf report -b` disassembled the
  executable for each of 5,400 processes' branch records; it was killed, and `prof.sh` leaves that report out for
  lists of many processes since.

## Reproducing

`scripts/build.sh` (the tree and the frozen corpus), `setup.sh` (the lists; Lua's sources and RAD's bundle came from
other sessions' directories on the host, the bundle checked against its `SHA256SUMS`), then `q1.sh` to `q5.sh`, each
line of which is one hold. `scripts/lists` has the lists but musl's, which `setup.sh` derives from
`~/buster-fast-bench/3743-claude/small/lists/musl.new-tape`. The executable's SHA-256 starts `97e709f51ed0bd52`;
`sqlite3.o`'s `5f951bd8f506dd6c`, with `buster tape` in its `.comment`.

# Claude's review of #4961's 2026-12-17 follow-up issues (#5213 to #5291)

Small measurements behind the review comments posted on
[buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961)'s follow-up issues on 2026-12-17.

## encode-density/: how much `.text` the wavefront's fixed-width encodings cost (#5239, #5240)

**What:** objects compiled by `buster-wf-cc`, built in a cloud container from buster `main` at
`972214c8` (Ubuntu clang 23.1.8, with the `clang -O3 -march=znver5 ... -static ... tools/wavefront/wf_cc.c` command in buster's `docs/commands/wavefront.md`). The
inputs are four C files from that same tree: `tests/ci/campaign.c`, `tests/arena/resources.c`,
`tools/dco/dco.c` and `tools/ci/single_return.c`, each compiled with `buster-wf-cc -c FILE -o
NAME.o -I src`. The output bytes depend only on the wavefront's source, not on the host compiler.
The objects are not kept. Their SHA-256s, and the compiler's, are at the end of `density.txt`.

**How:** `encstat.py` walks `objdump -d`. For each instruction it decodes prefixes, REX,
the opcode and ModRM, and counts the bytes these encodings would save:
- a disp32 that fits disp8 (3 bytes), or a zero disp32 on a base that isn't rbp/r13 (4 bytes);
- `0x81`/`0x69` imm32 that fits imm8 (3 bytes);
- `mov r32, 0` as `xor` and `mov r32, imm32` (positive) as `B8+r`;
- `jcc`/`jmp` rel32 whose current displacement already fits rel8 (4 or 3 bytes). This is
  conservative: shrinking brings more targets in range.

`encstat2.py` counts bare `0x40` REX prefixes that no `spl/bpl/sil/dil` operand needs, `movabs` of
values below 2^31 and `cmp $0`. It also lists the functions whose rbp-relative operands lie
more than 4 KiB below rbp. The last block buckets every rbp displacement.

**Results** (`density.txt`):

| object | insns | bytes | B/insn | disp/imm/xor/B8 | + rel8 branches | bare REX 0x40 | `cmp $0` |
|---|---:|---:|---:|---:|---:|---:|---:|
| campaign.o | 35,148 | 200,946 | 5.72 | 12.0% | 14.8% | 4,113 (2.0% of bytes) | 338 |
| resources.o | 53,436 | 336,298 | 6.29 | 6.3% | 8.0% | 3,660 (1.1%) | 392 |
| dco.o | 11,606 | 63,664 | 5.49 | 14.6% | 18.7% | 1,459 (2.3%) | 229 |
| single_return.o | 2,120 | 11,362 | 5.36 | 16.7% | 21.7% | 338 (3.0%) | 17 |
| sqlite3.o | 285,640 | 1,581,343 | 5.54 | 23.4% | 27.6% | 39,839 (2.5%) | 4,199 |

Only 8-22% of rbp-relative operands fit disp8 in the four repo objects. In resources.o 72% lie more than 4 KiB below
rbp (campaign.o 36%).

**Correction (added later the same day).** The four repo objects are not representative. Most of their far operands
are the unrolled zeroing of large local arrays (`../zero-fill/`, `../frame/bounds.txt`): one 7-byte store per 8 bytes
of a `= { 0 }` array, 84% of resources.o's rbp operands and 65.5% of its `.text`. The earlier explanation, scalars
declared after large local arrays, holds for single cases (`../frame/f.c`) but not for the bulk. `sqlite3.o`
(`density-sqlite3.txt`, SQLite 3.54.1 with default options, the same object as `../relocations/` and `../flush/`)
has no such runs. There 67% of the 79,191 rbp operands fit disp8 and 2% lie below −4096. #5239's narrowings save
23.4% of its `.text`, or 27.6% with the rel8 branches that already fit, not the 6-17% the repo objects gave.
`buckets.py` buckets the rbp displacements. Operands based on rsp or r12, which
force `wf_encode_flush_sib_cold`, are rare in these objects: 21, 9, 2 and 0 instructions.

## relocations/: which `.rela.text` entries an assembler would not have written (#5253)

**What:** `relocs.txt` counts the `.rela.text` entries of six objects by type, by the target
symbol's binding and by its section:
- the four objects above;
- SQLite 3.54.1's amalgamation (`sqlite3.c` from the npm package `better-sqlite3` 13.2.0, SHA-256
  in `relocs.txt`), compiled with `buster-wf-cc -w -c -I DIR sqlite3.c` and with `clang -O0 -w -c`.
  These are default options, without the `-DSQLITE_ENABLE_*` set of `wf_gates`' SQLite gate.

**How:**
- `relstat.py` reads `readelf -r/-s/-S` and buckets each entry.
- `reldir.py` splits the PC-relative references to local `.text` symbols by whether the target
  lies before the referencing instruction, which means it was already emitted when the reference
  was encoded.
- `static-call.c` shows the difference on one small file: clang and gcc write no relocation for a
  call to a static function in the same `.text`, and `buster-wf-cc` writes a `R_X86_64_PLT32`
  against the function's local symbol.

**Results:**

| object | `.rela.text` entries | PC32/PLT32 to a local `.text` symbol | of those, target already emitted |
|---|---:|---:|---:|
| sqlite3.o (wavefront) | 15,917 | 11,443 (71.9%) | 10,133 (88.6%) |
| sqlite3.o (clang -O0) | 4,568 | 0 | |
| campaign.o | 2,074 | 1,067 (51.4%) | 1,067 |
| resources.o | 1,080 | 344 (31.9%) | 333 |
| dco.o | 959 | 277 (28.9%) | 277 |
| single_return.o | 105 | 40 (38.1%) | 40 |

At 24 bytes an entry, sqlite3.o's 11,443 resolvable entries are 275 KB of its 2,199,488 bytes
(12.5%).

## functions/: how much code small functions hold, and how often their code repeats (#5260)

**What:** `fnsizes.py` reads an object's sized `FUNC` symbols in `.text`. It prints how many
functions, and what share of function bytes, fall at or under 32 to 512 bytes. It then groups
the functions of at most 128 and 256 bytes whose machine code is byte-identical once every
`.rela.text` field is masked, a proxy for "the same token skeleton with the same types". The
objects are the ones above (`fnsizes.txt`).

**Results:** in sqlite3.o, functions of at most 128 bytes are 25.7% of functions and 3.5% of
function bytes, and functions of at most 256 bytes are 52.8% and 11.8%. Only 13 small functions
fall in groups of eight or more identical bodies (442 bytes, 0.03%), and 49 in groups of four
or more. The three tool objects have no group of four.

## cow/: what a write to a huge page shared after fork copies (#5268)

**What:** `cow.c` fills a 2 MiB huge page, forks, and has the child write to two of its 4 KiB
pages. It prints the child's `smaps` for the mapping and the TSC ticks of each write, next to a
2 MiB `memcpy`. Built with `cc -O2 -o cow cow.c`; it ran in a cloud container on Linux 6.18.44
with THP `madvise`, which the test asks for (`cow.txt`, three runs).

**Results:** after the two writes the child's mapping has `Private_Dirty: 8 kB`,
`Shared_Dirty: 2040 kB` and `AnonHugePages: 0 kB`. The first write splits the child's PMD and
copies 4 KiB; the second copies 4 KiB. The other 511 subpages stay shared with the parent, as
Linux has done since 5.8 ("thp: change CoW semantics for anon-THP"). So a pool captured on huge
pages before `fork` does not need small pages for its copies to be 4 KiB (#5268, step 6). The
ticks are a container's and only order the costs: the first write is tens of thousands of
ticks, the second a few thousand, the 2 MiB copy hundreds of thousands.

## slots/: what fixed 8-byte instruction slots would cost in `.text` (#5286)

**What:** `lens.py` reads `objdump -d` of `sqlite3.o`, compiled by the same `buster-wf-cc` from
the SQLite 3.54.1 amalgamation (`-c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`). It
counts instructions by length and the bytes the code would take with each instruction in an
8-byte slot, or two slots past 8 bytes (`sqlite3_lengths.txt`, with the object's SHA-256).

**Results:** 282,095 instructions in 1,562,934 bytes, 5.54 bytes average. 146,992 are seven
bytes long, and only 126, all ten-byte `movabs`, exceed eight. Fixed slots would take 2,257,768
bytes, 1.44 times, and 97% of instructions would need a NOP tail.

## coverage/: how many of sqlite3.c's functions a small SQL run executes (#5288)

**What:** `smoke.c` opens an in-memory database, creates a table, inserts 1,000 rows with a
recursive CTE, builds an index, and runs an aggregate, a `LIKE` with `ORDER BY ... LIMIT`, an
`UPDATE`, a `DELETE` and a `group_concat`. Built with clang 23.1.8 at `-O0` with source-based
coverage (`-fprofile-instr-generate -fcoverage-mapping`), with the same SQLite amalgamation and
defines as above. `fnshare.py` reads `llvm-cov export` and sums the lines inside executed
functions, from each function's first to last region (`smoke.txt`).

**Results:** 935 of sqlite3.c's 2,576 functions ran (36.3%, `llvm-cov report`), and they
hold 50.9% of the lines inside functions. A lazily compiled run like this one would still
compile about half of the bodies, not 5% to 15%.

## nowait/: whether `RWF_NOWAIT` and `RESOLVE_CACHED` report a cold page cache (#5285)

**What:** `nw.c` opens a path with `openat2(..., RESOLVE_CACHED)`, reads it with
`preadv2(..., RWF_NOWAIT)`, drops its pages with `POSIX_FADV_DONTNEED`, and reads again with
and without `RWF_NOWAIT` (`nw.txt`; Linux 6.18.44, ext4, a cloud container).

**Results:** on `/usr/include/stdio.h`, `RWF_NOWAIT` returns `EAGAIN` once the pages are
dropped, and the data again after one blocking read. A file just written behaves the same once
its pages are clean. In an earlier run the same steps kept such a file cached, because
`DONTNEED` only starts writeback for dirty pages.

## driver/: what the wavefront driver does with options it does not handle (#5301)

**What:** `options.txt` runs `buster-wf-cc` (SHA-256 at its end) with `-E`, `-S`, `-M`, `-MD -MF`,
`-funsigned-char -fshort-enums` and `-m32`, next to clang where useful, and a Ninja 1.11.1
build whose rule passes `-MD -MF $out.d` with `deps = gcc`.

**Results:** every one of these exits 0 and writes an x86-64 object. `-E` and `-M` print nothing,
`-S` writes an ELF object as `t.s`, and `-MD -MF` writes no depfile. `-funsigned-char
-fshort-enums` leaves the object byte-identical, where clang's differs. After editing the header,
Ninja reports `no work to do` and `#deps 0`.

**Include-path options** (`include-options.sh`, output in `include-options.txt`): the driver parses `-I`, `-isystem`,
`-iquote` and `-include`, but differently from clang, and takes the argument of an option it doesn't know for an input.
- `-isystem A -I B` with `x.h` in both: the wavefront takes `A/x.h`, clang `B/x.h`. The driver appends the
  directories in command-line order, where gcc and clang search every `-I` directory before every `-isystem` one.
- `-iquote Q` with a `Q/time.h`: `#include <time.h>` takes `Q/time.h`. clang searches `-iquote` directories only for
  `#include "..."`.
- `-idirafter d1` and `-imacros m.h` take `d1` and `m.h` for inputs. With `-o` that is a usage error; without it,
  `-imacros m.h imac.c` writes an `m.h.o` and compiles `imac.c` without the macros (`without_macros`, clang
  `with_macros`).
- Joined `-isystem../A` is dropped by the catch-all, and `x.h` is then not found, without an error (see
  `../missing-include/`). Joined `-oorder_joined.o` is dropped too: the object goes to `order.o`.

## t1m-repeats/: how many lanes of a T1M interning group repeat an earlier lane's key, and whether they hit (#5220)

**What:** `census.patch` (against buster main `972214c8`) counts, after the probe loop of each
group of at most 24 identifiers of 9 to 24 bytes in `wf_intern_batch_t1_2w`, the lanes whose
padded key equals an earlier lane's, split by the fast loop's hit or miss, and the lanes whose
set offset equals an earlier lane's. `sqlite.txt` has the counts on sqlite3.c, the object's hash
(identical to the unpatched driver's), and the production build's probe loop.

**Results:** of 55,171 lanes, 18,968 repeat an earlier lane's key (34.4%): 17,119 hits and 1,849
misses, a quarter of the 7,558 misses. Only 16 lanes share a set with an earlier lane without
sharing its key, so the set offsets the hash loop already stores flag repeats almost exactly.
The probe loop is 25 instructions a lane, the key-load, hash and prefetch block 70 for four lanes.

## inl-store/: how much of a unity unit's kept-body store is padding (#5223)

**What:** `census.patch` counts `wf_inl_store_body`'s bodies and tokens and the store's high-water mark;
it needs `../t1m-repeats/census.patch` applied too. `unity-sqlite.txt` runs it on `u.c`, which includes
two one-function `.c` files and the SQLite amalgamation, enough for `wf_unit_is_unity` to turn on
`lazy_static_fns`, and on `sqlite3.c` alone.

**Results:** as a unity unit, 2,289 bodies of 522,076 tokens fill 743,875 slots: each body starts at a
64-token boundary and is followed by 64 zero kinds, 97 slots a body, 42.5% on top of the tokens. Alone,
`sqlite3.c` keeps 12 bodies of 1,508 tokens with no padding.

## pp-windows/: macro stops and the cost of a preprocessor window (#5222)

**What:** `sqlite.txt` has the stock driver's census of macro stops by plan on sqlite3.c and the
production window head of `wf_pp_expand_raw_to_tile`.

**Results:** 28,613 stops, 868 of them empty object-like macros. A window costs 27 instructions before
its first macro test, among them five 64-byte loads and five 64-byte stores.

## archive/: what archiving a batch's objects costs next to compiling them (#5228)

**What:** `gen.py` writes 1,336 small units, one to four functions each. `times.txt` has five runs each of one
`buster-wf` batch with and without writing its objects, `cat` of the objects, GNU `ar rcs` and `llvm-ar rcs`, and
`strace -c` of the batch and of `llvm-ar`. These were run in a cloud container, so compare the ratios, not the times.

**Results:** the batch takes about 14 ms with its objects written and 11 ms without. `llvm-ar rcs` takes about 23 ms,
1.6 times the batch, and GNU `ar rcs` about 310 ms, 22 times. `llvm-ar` opens, `fstat`s, reads and closes every
member once, and brackets each with two `rt_sigprocmask` calls.

**Loose files against one archive file** (`arw.c`, `arw.txt`, added later for GPT-6's gate on #5228): 1,336 files of
2,638 bytes each written to tmpfs, first as new files and then over themselves, against one new file of 3,638,584
bytes. The sizes are musl's 3,524,496 object bytes over its 1,336 units and its `llvm-ar` archive, from #5228's
record. In this container, medians of 21 rounds in each of three runs: new files 3.14 to 3.70 ms, overwritten 2.48
to 2.88 ms, the single file 0.47 to 0.70 ms.

On the 9700X, `wf_write_elf_file` (`c_wavefront.c` at `972214c8`) makes an `openat`, an `fstat`, a `write` or
`writev` and a `close` for each object, and an `ftruncate` when the old file was longer. Splitting the ceiling review's
kernel profile of musl's batch (objects overwritten in place; `profiles/cold_musl.txt` scaled to its 26.41 M kernel
cycles) by call counts puts those at roughly 5.0 M cycles, about 0.9 ms:
- 3.0 M: the objects' 1,336 of the 3,298 opens, as a share of the at least 7.41 M cycles of path lookup, open and close;
- 0.41 M: their 5,344 of the 12,444 system call entries;
- 0.57 M: `fstat`, a third of the 1.7 M cycles the writer's comment gives for `ftruncate` on 1,336 objects;
- 1.0 M: the tmpfs write path (`shmem_write_end`, `inode_set_ctime_current`, `down_write`, `folio_unlock`).

## gc/: how much of sqlite3.c a small program's link discards (#5229)

**What:** `main.c` opens an in-memory database, runs a `CREATE`, an `INSERT` and a `SELECT`, and closes it.
`sqlite.txt` links it against sqlite3.c, compiled by clang with one section per function, with
`--gc-sections --print-gc-sections`, in the default configuration and with `SQLITE_OMIT_LOAD_EXTENSION`.
`count.py` totals the function sections and the ones removed.

**Results:** section GC removes 8 of 2,630 functions (399 of 907,120 bytes). The extension loader's table of
API pointers keeps the rest live. Without the loader it removes 185 of 2,617 functions (35,202 of 904,617 bytes,
3.9%).

## placement/: where the lowerer puts locals and parameters, and which saved registers no one uses (#5230, #5300)

**What:** `census.patch` (against buster main `972214c8`) counts, at each of the lowerer's three placement sites (the warm
local path, the cold local path and both parameter paths), whether a local or parameter gets a callee-saved register,
and if not, every condition that failed: declared in a nested block, declared inside parentheses (a `for`), no register
left, a pointer with only `r12` left (which pointers may not take), or address taken. At each function's end it counts
the registers the prologue saved against the registers it gave out. `summarize.py` totals the counts. `census.txt` has
them for SQLite 3.54.1's amalgamation (default options) and four of buster's own files (`tests/ci/campaign.c`,
`tests/arena/resources.c`, `tools/dco/dco.c`, `tools/ci/single_return.c`), whose objects are byte-identical to the
unpatched driver's. `unused_push.py` checks the last count on the objects themselves: for each function it lists the
callee-saved registers its prologue pushes and looks for each one in the body, leaving out the reloads before `leave`.

**Results:**

| input | scalar locals in registers | frame: address taken | frame: nested or `for` (register free) | frame: none left | parameters in registers | saved registers never used |
|---|---:|---:|---:|---:|---:|---:|
| sqlite3.c | 2,206 of 8,438 (26.1%) | 1,076 | 3,234 (903) | 1,490 | 5,689 of 6,250 (91.0%) | 4,052 of 11,947 (33.9%) |
| campaign.c | 185 of 699 (26.5%) | 48 | 412 (287) | 50 | 271 of 312 | 243 of 699 (34.8%) |
| resources.c | 206 of 622 (33.1%) | 53 | 279 (126) | 77 | 304 of 320 | 344 of 854 (40.3%) |
| dco.c | 92 of 291 (31.6%) | 13 | 140 (74) | 44 | 115 of 131 | 103 of 310 (33.2%) |
| single_return.c | 15 of 46 (32.6%) | 1 | 20 (6) | 9 | 38 of 43 | 19 of 72 (26.4%) |

- Registers go first to parameters, then to locals in declaration order, so most of them hold parameters. "Register
  free" counts the nested or `for` locals that found a register unused when they were declared; it is an upper bound,
  since giving them one would leave fewer for later locals.
- Only 9 of sqlite3.c's locals are declared inside parentheses; buster's files declare 117 (campaign.c), 64, 36 and 2.
- A function whose body is longer than 32 tokens always saves five registers (four for shorter bodies), whatever it uses.
  In 1,801 of sqlite3.c's 2,636 functions some of them are never given out: 4,052 dead pushes and as many dead reloads,
  24,268 bytes, 1.5% of `.text` (1,581,343 bytes; 8,104 of its 285,640 instructions). The objects agree:
  `unused_push.py` finds 4,053 saved registers the body never names. When the epilogue is lowered, the prologue's
  micro-ops are still in the buffer in 2,629 of the 2,636 functions (126 of 181 in resources.c), so they could still be
  rewritten.
- The address-taken scan runs in 908 functions, whose bodies hold 394,638 tokens. It visits only their `&` bits. A
  function with more than 64 distinct address-taken names would put every local in a frame slot; none of the five
  inputs has one.

## macro-spans/: how long the macro environment stays fixed (#5231)

**What:** `spans.py` reads `clang -E -dD` output, which keeps every `#define` and `#undef` in the order the preprocessor
met them, and counts the expanded tokens between consecutive changes. Its tokenizer is approximate (identifiers, numbers,
literals, punctuators). `versions.py` counts the macro names that change more than once. `spans.txt` has both for the
SQLite 3.54.1 amalgamation and for buster's `tests/ci/campaign.c` and `tests/arena/resources.c` (`-I src`).

**Results:**

| input | expanded tokens | `#define`/`#undef` | longest span | tokens in spans of ≥ 8,192 | ≥ 16,384 | names changed more than once |
|---|---:|---:|---:|---:|---:|---:|
| sqlite3.c | 709,087 | 5,759 | 45,027 | 47.2% (21 spans) | 22.2% | 140 of 5,362 (2.6%) |
| campaign.c | 59,225 | 2,608 | 11,819 | 52.4% (3) | 0 | 117 of 2,354 (5.0%) |
| resources.c | 368,048 | 10,501 | 18,538 | 19.0% (6) | 5.0% | 175 of 9,784 (1.8%) |

No span reaches a 49,152-token tile: every tile of these inputs contains a change to the macro environment. Few names
ever change twice, so most names have a single definition.

## hdr-bodies/: how many header `static inline` bodies a "no `#`, no macro name" test would let through (#5213)

**What:** `bodies.py` finds the bodies of static functions in the 164 headers that `#include <immintrin.h>` reads with
clang 23.1.8 at `-march=znver5` (`hdrs.txt`, from `clang -H`), the intrinsic headers that the RAD units read. It strips
comments and counts the bodies whose raw text has a `#`, or names a macro. A name counts as a macro when the `clang -E -dD`
output of the same include defines it anywhere, predefined macros included; a function-like macro's name counts only
when a `(` follows it. `immintrin.txt` has the counts.

**Results:** 4,624 of the 5,189 bodies (89.1%; 614,284 of 712,874 bytes, 86.2%) contain neither. 11 contain a `#`.
`_MM_FROUND_CUR_DIRECTION`, an object-like macro for the constant 4, stops 380 of the 558 bodies that name a macro.

## c17-gaps/: C17 that the wavefront compiles differently from clang without saying so

**What:** ten small files and `run.sh`, which compiles each with `buster-wf` (main `972214c8`) and with clang 23.1.8 and
prints the exit status, `.data` and the symbol table of both objects (`results.txt`).

**Results:** every compile exits 0.
- `_Pragma` (C99 6.10.9) is not implemented. At file scope it is dropped: `_Pragma("pack(push,1)")`, directly or through
  `#define DO_PRAGMA(x) _Pragma(#x)`, leaves `sizeof(struct { char c; int i; })` at 8, where clang gives 5 (`#pragma
  pack` itself gives 5). In a body, `_Pragma("GCC diagnostic push")` becomes a call to an undefined function `_Pragma`.
- The `#pragma` handler knows `once`, `push_macro`, `pop_macro` and `pack`. Others that change the object are dropped:
  `#pragma weak hook` leaves `hook` a global undefined symbol (clang: weak), and `#pragma GCC visibility push(hidden)`
  leaves `h` default (clang: hidden).
- Digraphs are not recognized. `%:define X 5` is not a directive, so `int a = X;` is 0. `int b<:2:> = <% 1, 2 %>;` becomes
  a 4-byte zero object, and `int get(int i) <% return b<:i:>; %>` leaves no `get` in the object.

**Digraphs in the preprocessor** (`digraph-pp.sh`, output in `digraph-pp.txt`, same binaries):
- `#if 0` closed by `%:endif` (GPT-6's case on #5303) and a group switched by `%:  else`: the skipped group runs to the
  end of the file, so the wavefront's object has no `good`, with exit 0.
- `#define CAT(a,b) a %:%: b` does not paste: `int CAT(go,od);` defines `go` (clang `good`). `#define STR(x) %:x`
  does not stringize: the wavefront's `s` holds no `abc`.
- Inside a string literal, and inside a comment in a skipped group, `%:endif` must stay inert. Both are right today
  only because no digraph is recognized; a fix needs them as tests.

## fold/: arithmetic on constants that the wavefront leaves to run time

**What:** `constops.py` walks `objdump -d --no-show-raw-insn` of the objects in `../placement/` and finds integer
instructions whose register inputs are all constants in straight-line code (known from `mov $imm`, copies, extensions,
`xor r,r` and `cltd`/`cqto`; state is dropped at function starts, jump targets, jumps, calls and anything not modelled).
It splits them by whether they sit inside a bitfield store (the `push %rcx` ... `pop %rcx` sequence) and, for `imul`,
by whether the product is then added to another register. `pow2div.py` classifies every `div`/`idiv` by the constant
its divisor register was loaded with. `f.c` and `idx.c` are small cases, compiled by `buster-wf` and by clang 23.1.8
at `-O0` (`fold.txt`).

**Results** (`fold.txt`):
- In sqlite3.o, 1,744 of 285,640 instructions compute a value from constants only: 1,260 arithmetic and 484 inside
  the 238 bitfield-store sequences (174 of which store a constant). 114 of the object's 216 unsigned `div`s divide two
  constants, and 652 of the 764 folded `imul`s scale a constant and add it to a register, the shape of `p[-1]` or
  `p[K]` with an enum constant `K`.
- The small cases show why. `int` arithmetic on constants folds; anything 64-bit does not: `sizeof(tab) /
  sizeof(tab[0])` is a run-time `div`, `sizeof(int) * 4` an `imul`, `296L % 7L` an `idiv`.
  `wf_fold_const_binop_cold` refuses results wider than 32 bits (`c_wavefront_lower.c:4412`), and the warm path in
  `wf_expr_binop_io_cold` folds only `int` with `int`. A literal index folds into the displacement (`p[3].b` is
  `mov 0x50(%rbx)`), but `p[-1].a` and `p[K].c` multiply at run time. clang -O0 folds every one of these, and turns
  the unsigned `x / 8u` into a shift.
- campaign.o, resources.o and dco.o have 36, 349 and 14 such instructions; resources.o's 214 `shl`s are 64-bit
  `1 << n` constants.

**64-bit literals** (`movabs.py`, output in `movabs.txt`): a `long` literal enters the lowerer as an INT64 pool leaf
and is loaded with a 10-byte `movabs` (GPT-6 on #5309). sqlite3.o has 126 `movabs`. 28 of them hold a value that fits
a sign-extended 32-bit immediate and one more fits a zero-extended one: 89 bytes in all. The rest are double
constants and values such as `INT64_MIN`. resources.o has 224 small ones (682 bytes) and campaign.o 10. The
leaf costs folds, not encoding size.

**Which path the constants take** (`fold-census.patch`, output in `fold-census.txt`): counters in the lowerer, printed
before the driver exits; the census build's sqlite3.o is byte-identical to the stock one. Counts are lowerer visits.
- `wf_leaf_slow`'s INT64 leaf (`c_wavefront_lower.c:3305`) is never reached in these inputs. The 64-bit literals go
  through `wf_expr_rare_atom_warm` (line 6631): 173 in sqlite3.c, 25 of them 8-byte typed and 5 of those small
  enough for an immediate; 232 in resources.c, 224 small (its `movabs` above).
- `wf_expr_binop_io_cold` meets 1,483 operator visits with two immediate operands in sqlite3.c. 316 are not `int`
  with `int`, so its warm fold refuses them. `wf_fold_const_binop_cold` is called 147 times and refuses 146 for a
  result wider than 32 bits. resources.c: 18 and 9 of 9; campaign.c: 8 and 8 of 8.
- So in sqlite3.c the folder's width limit is what loses most of these folds; literals that never become immediates
  (`296L % 7L`) are a few cases.

## pointee/: how many register homes the address-taken scan's `&p->f` and `&p[i]` marks cost (#5230, #5302)

**What:** `wf_scan_addr_taken_cold` marks `x` for `&x` and `&(x` whatever follows `x`, so `&p->f` and `&p[i]` put the
pointer `p` itself in a frame slot, though only what it points to has its address taken. It already skips those forms
behind two or more parentheses. `pointee.patch`, on top of `../placement/census.patch`, skips them in the direct form
too. `pointee.txt` has the placement census of the five inputs of `../placement/` with and without it, the output of
`../coverage/smoke.c` linked against each sqlite3.o, and `pt.c`'s code from both compilers.

**Results:** on sqlite3.c, locals put in a frame because their address is taken fall from 1,076 to 634 and
parameters in registers rise from 5,689 to 5,990 (91.0% to 95.8%). Registers go to parameters first, so 223 more
locals then find none left and locals in registers move from 2,206 to 2,193; register homes in all rise from 7,895
to 8,183, and saved registers that nothing uses fall from 4,052 to 3,764. Parameters in registers rise on the four
buster files too (271 to 299, 304 to 312, 115 to 123, 38 to 41). The smoke program prints the same output with
either object. `pt.c` shows the code for `&p[2]`, `&p->b`, `&p[i].c` and a pointer taken with `&p->c` and written
through, with `p` in `rbx`.

## pairs/: how predictable the next token's kind is in sqlite3.c's function bodies (#5217)

**What:** `pairs.py` tokenizes the `clang -E -dD` output of `../macro-spans/` with the same approximate tokenizer,
keeps the tokens of function bodies (a `{` at file scope right after a `)`), and maps each to a kind: identifier,
keyword, number, string, character or the punctuator itself. It prints what follows identifiers and how often a
predictor that knows only the previous k kinds would guess the next kind wrong. That predictor is online: it guesses
the follower it has seen most often after the same k kinds, then learns the real one. It is a model of the decision
"what comes next", not of buster's branches.

**Results:** 563,154 body tokens in 2,642 bodies; 25.9% are identifiers. After an identifier comes `->` (16.1%),
`=` (13.3%), `)` (13.1%), `,` (11.2%), `;` (9.8%), `(` (9.5%) and `[` (4.6%): 3.78 bits of entropy. Knowing the four
previous kinds, the model misses 0.351 times a body token (197,911 in all) and on 53.2% of identifiers' followers;
longer contexts do no better (0.361 with six kinds, 0.426 with eight, where contexts become too rare to learn).

**Statement starts** (`stmts.py`, output in `stmts.txt`, for #5276): the same bodies hold 89,295 statement starts
(after `{`, `}` or `;` outside parentheses, after `else`, and after an `if`/`for`/`while`/`switch` header), classed
by their first token: identifier 29.5%, `}` 17.5%, `{` 13.2%, `if` 11.9%, other 7.9%, `return` 4.6%, a type
keyword 3.9%, `else` 2.9%. A predictor that knows the previous two or three classes misses 0.494 of them (44,105);
no class history does better. The gate's statement-dispatch branches mispredict about 58,000 times on sqlite3.c
(16% of FUNC_BODY's 363.57K), about 1.3 times what the model misses.

## flush/: how often the encoder runs on sqlite3.c (#5217)

**What:** `flush.patch`, on top of `../placement/census.patch`, counts the calls of `wf_encode_flush` that find micro-ops
in the buffer, the micro-ops they encode, the largest batch and the batches under 1,024 micro-ops (`flush.txt`). The
object is byte-identical to the stock driver's.

**Results:** 61 flushes encode sqlite3.c's 312,732 micro-ops, 5,127 a flush on average and 7,940 at most (8 bytes a
micro-op); 5 batches have fewer than 1,024. The buffer is flushed when it passes 6,144 micro-ops
(`BUSTER_WF_MOP_FLUSH_AT`), mostly at a function's start, and at the end of each tile.

## wide/: constant offsets and type sizes of 2 GiB or more (#5310)

**What:** `wide.sh` compiles four units with the production static driver (`buster-wf-cc`, main `972214c8`) and with
CI's clang at `-std=c17 -O0`, links each with the same clang-built harness and prints what each function returns
(`wide.txt`). The functions only compute addresses, differences and sizes. Nothing reads or writes an array element,
so a 4-element array stands in for the large ones. `w.c` has constant subscripts, pointer plus or minus a constant,
`+=`, a large element size, a member after a subscript and `sizeof`. `s.c` and `b.c` have the sizes and member offsets of
large structs and arrays. `v.c` has the same arithmetic with run-time indexes, and `g.c` has file-scope arrays of 2, 3 and
4 GiB.

**Results:** every run-time index form in `v.c` matches clang. Of the constant forms in `w.c`, 11 of 14 differ. Only
the forms whose scaled offset fits in 31 bits match, plus the two with an `L`/`LL` literal, which take another path:
- `&p[536870912]`, `p + 536870912`, `536870912[p]` and `q += 536870912` give −2^31 bytes instead of +2^31.
- `p - 536870912` gives +2^31.
- `&s[2048]` with a 1 MiB element gives −2^31, as does `&p[524288]` with a 4 KiB row.
- `&p[89478485].b`, where the scaled index fits but adding the member's offset 20 does not, gives −2,147,483,636.
- `p[1073741823]` loads from `-0x4(%rbx)`, and the extern `g[536870912]` loads from `-0x80000000(%r8)`.

Sizes:
- `sizeof` of a type of 2^31 bytes or more is sign-extended (`0xffffffff80000000`), and from 2^32 it is 0.
- Struct layout counts the running offset in bits in a `uint32_t` (`WfStructFrame.bit_off`, `c_wavefront_lower.c:1617`,
  2010-2015). So a struct's size and member offsets come out modulo 2^29 bytes (512 MiB). `struct { char a[0x20000000];
  int x; }` gets size 4 with `x` at offset 0, and 768 MiB plus an `int` gets 256 MiB plus 4 (`b.c`). Structs below
  512 MiB match clang.
- The file-scope `char big4[1ull << 32]` gets symbol size 1. The `.bss` is 0x32d05e20 bytes instead of 0x232d05e10,
  and the next array starts inside `big4`'s range.

All the compiles exit 0.

## splice/: backslash-newline inside tokens and directive names (#5308)

**What:** `splice.sh` compiles each small file with the production static driver (`main` `972214c8`) and with CI's
clang at `-std=c17 -c`. Part 1 compares the symbols the objects define. Part 2 links each object with the same
clang-built harness and prints one value (`run_t.sh`). The files name their case, for example `s07_ident.c` is
`in\` newline `t good;`, and `od -c` shows their bytes. `splice.txt` has the output.

**Results:** every compile exits 0. A splice cut into a token separates two tokens instead of joining them:
- `in\⏎t good;` defines nothing, and `int go\⏎od;` defines `go`.
- `12\⏎34` is 12, `0x1\⏎0` is 1, `1.\⏎5` is 1 and `'\⏎A'` is 10 (the newline).
- `p-\⏎>a`, `a +\⏎= 2` and `a <\⏎< 3` lose the operator, and `M(4\⏎2)` passes 4.
- `#def\⏎ine X 1` and `#define FO\⏎O 7` define nothing, so the use reads 0.
- In a skipped group, `#endi\⏎f`, `#el\⏎se`, `#e\⏎lif` and `#\⏎endif` are not recognized, nested or not and with CRLF,
  and the rest of the file is dropped (#5308).

A splice inside a string literal and a splice between tokens behave as in clang. `c_wavefront_lex.c:2839-2842` skips a
backslash-newline like a space.

**How often:** `sqlite3.c` and buster's 220 C files under `src/` and `tools/` have 7,261 splices. None has an identifier
or number character on both sides. 24 have a non-space character on both sides, all `,\⏎/*` in sqlite3's
`OPFLG_INITIALIZER`, which forms no token.

## term/: binary operators whose right operand is a lone number before a terminator (#5305)

**What:** `term.py` uses the tokenizer and body finder of `../pairs/` on the same `clang -E -dD` output of sqlite3.c.
Unary `-`, `+`, `*` and `&` are guessed from the token before. For each binary operator it tests three conditions:
- `semi`: the right operand is a number followed by `;`, with no other operator, open parenthesis or assignment earlier
  in the statement. This is #5305's first step.
- `semi_assign`: the same, but allowing one leading assignment.
- `paren`: a number followed by `)` with no other operator since the `(`. This is #5305's extension.

For each condition it also runs the online predictor of `../pairs/`, keyed on the operator and the four kinds before it,
on whether the condition holds. That models the branch a shortcut would add.

**Results:** 30,506 binary operators in 563,154 body tokens. 14,033 have a lone number on the right. 9,404 of those
numbers are followed by `)`, 1,138 by `&&` and 1,031 by `;`.

| condition | accepted | predictor misses on the test |
| --- | ---: | ---: |
| `semi` | 120 | 78 |
| `semi_assign` | 528 | 477 |
| `paren` | 7,365 | 3,988 |
| any | 7,893 | 4,415 |

The tokenizer approximates the wavefront's own tokens.

## memmove/: who calls the static driver's out-of-line copy (#5238, #5297)

**What:** `buster-wf-cc` defines its own `memmove`, and `memcpy` is an alias of it (`tools/wavefront/wf_cc_start.c`).
That is the `memmove` of the cold profiles: 3.29 M cycles, 2.72% of `raddbg_main.c` in the ceiling record. `mm.patch`
makes it count calls and bytes by return address and print them at exit. `summarize.py` names the callers with
`addr2line`. The inputs are `sqlite3.c`, `../unity/u.c`, a unity unit that includes two small files and `sqlite3.c`,
and four buster files. `run.sh` rebuilds everything, and `memmove.txt` is the output. The census object for sqlite3.c
is byte-identical to the stock driver's. These are bytes and calls, not cycles.

**Results:**
- On `sqlite3.c` alone, the out-of-line copies total 0.60 MB in 16,316 calls, which is small.
- In the unity unit they total 3.19 MB. Of that, 2.60 MB in 2,277 calls is `wf_inl_store_body`, the two copies
  that store each deferred body's data and kinds: 2.08 MB and 0.52 MB.
- On the buster files the largest callers are the source load (`wf_load_source_buf_into_slab`), `wf_build_elf`
  and, in `resources.c`, `wf_try_defer_inline_lazy_cold`.

By GPT-6's [stored-token counts](../wavefront-5299-review-2026-12-17/README.md#deferred-work--5226-5235), raddbg
stores 1,716,461 body tokens, so its body copies move 8.58 MB. At 2.6 bytes a cycle that would be the whole 3.29 M,
so they are the likely bulk of raddbg's `memmove`. Only an LBR call graph on the 9700X can confirm that.

## frame/: a scalar or temporary allocated after a large local lands below it (#5239, #5314)

**What:** `f.c` has two functions that differ only in whether `char buf[4096]` is declared before or after two
`int`s. `f.dis` is the stock static driver's object (`main` `972214c8`, `buster-wf-cc -std=c17 -c`), disassembled with
the raw bytes.

**Results:**
- With the array first, `x` is at `-0x1038(%rbp)`. With the array last, `x` is at `-0x28(%rbp)`.
- In both, the two slots that stage the call's arguments are allocated after the array, so they sit at `-0x1040` to
  `-0x1050`.
- Every one of these operands is encoded with a 32-bit displacement.

The frame is laid out in allocation order, so everything allocated after a large local is beyond disp8's 128 bytes.

**What that is worth in whole objects** (`bounds.txt`, made by the scripts next to it from the objects of
`../encode-density/`):
- `reorder.py` bounds any layout that keeps the callee-save area and gives the 88 bytes down to rbp−128 to each
  function's 11 most-accessed rbp offsets. It overstates what a real layout reaches, because an aggregate's fields
  count as separate slots. sqlite3.o goes from 67% of rbp operands in disp8 to 75%: 20.9 KB, 1.3% of `.text`.
  resources.o goes from 8% to 12% and campaign.o from 22% to 36%: 1.3% and 3.2% of their `.text`.
- `zerofill.py` finds why the repo objects' frames look so bad. Runs of 8 or more same-register stores 8 bytes apart
  are the unrolled zeroing of large `= { 0 }` locals (`c_wavefront_lower.c:12229-12235`, and 6474-6479 for compound
  literals). They are 84% of resources.o's rbp operands and 65.5% of its `.text` (43 runs, the largest 8,192 stores
  for `memory_log_has`'s `char buffer[65536] = { 0 }`), and 40% and 21.0% in campaign.o, but 24 stores in sqlite3.o.
  `reorder2.py` recomputes the bound without those stores: resources.o 50% to 77%, campaign.o 35% to 59%, still 1.4%
  and 3.3% of their `.text`.
- `reuse.py` models statement-scoped reuse of temporary slots (accessed at most twice, never by `lea`, within W
  instructions; released LIFO). In sqlite3.o, 9,497 of 16,018 slots below the saves are such temporaries, and reuse
  shrinks the summed frame depth from 228 KB to 179 KB. But only 3% more operands then fit disp8 (8.6 KB, 0.5%).
- `slots.py` shows the access pattern. In sqlite3.o, 12,882 of 28,210 (function, offset) slots are accessed once and
  9,300 exactly twice (`yy_reduce`: 606 of 649). `memory_log_has` has 8,200 distinct offsets for 8,206 operands.

So frame layout is worth about 1-3% of `.text`, and the far operands of the repo objects come from zeroing, not
layout (#5314 was closed on this). `resources.o` here was recompiled with a different source path on the command
line, so its SHA-256 differs from `density.txt`'s; its `.text` is byte-identical.

## zero-fill/: what zeroing a large local array costs in code (#5275, #5315)

**What:** `run.sh` compiles `void f(void) { char b[N] = { 0 }; use(b); }` with the stock static driver (`main`
`972214c8`, sha256 in `zero-fill.txt`) and with `clang -O0`, for N from 64 bytes to 64 MiB, and prints each `.text`
size.

**Results** (`zero-fill.txt`): `buster-wf-cc` emits one 7-byte `mov %rax, disp32(%rbp)` per 8 bytes of the array, 43
bytes plus 7N/8: 3,627 bytes for 4 KiB, 917,547 for 1 MiB, 14.7 MB for 16 MiB. At 64 MiB the compile fails with
`text section overflow`. `clang -O0` calls `memset` at every size, in 51 bytes of `.text`. In whole objects
(`../frame/bounds.txt`), such runs are 65.5% of resources.o's `.text` and 21.0% of campaign.o's.

## missing-include/: an `#include` whose header doesn't exist (#5316)

**What:** `run.sh` compiles a missing angled include, a missing quoted include, a `config.h` that does not exist yet in
front of an `#ifdef`, autoconf's header probe and a `__has_include` test with `buster-wf-cc` (`main` at `972214c8`)
and clang 23.1.8, then runs a Ninja 1.11.1 build in which the compile does not wait for the rule that writes
`config.h` (`results.txt`). `census.patch` adds a print where an include's open fails; `census.txt` runs that build
on sqlite3.c and on `allhdr.c` (84 glibc, POSIX and clang headers) under four feature-macro settings.

**Results:** every missing header is skipped with exit 0 and no message, where clang stops. The `config.h` case
compiles the `#else` branch, and the probe passes. `__has_include` answers 0 correctly. The Ninja build with the
wavefront exits 0 with the `#else` object, and the next `ninja` says `no work to do`; with clang the first build
fails and the second compiles the right branch. The census finds no failed include in any of those inputs, so making
the failure fatal changes nothing for them.

## counter/: `__COUNTER__` read by `#if` next to text that also expands it (#5317)

**What:** `run.sh` compiles six small files with `buster-wf-cc` (`main` at `972214c8`) at its default tile target
and at `--tile-target` 16 to 80, and with clang 23.1.8, and prints each object's symbols and their 32-bit values
(`symvals.py`, output in `results.txt`). `ctr.c` is GPT-6's case from #5265.

**Results:** every compile exits 0. When a `#if` reads `__COUNTER__` in the same tile as earlier text that expands
it, the directive takes its value first. `ctr.c`, `seq.c` and `viamacro.c` drop the guarded definition and shift
the text's values by one at every target. `far.c` puts 300 declarations between the text and the directive: the
default target gives the wrong object, and every target from 16 to 80 gives clang's. Counter uses only in text
(`uniq.c`, unique names through `##`; `ids.c`, sequential ids) match clang at every target.

## gate-notes/: two checks on the #5230/#5250 gate's tables (#5245, #5274)

**What:** `cold_ops.py` ranks the functions that the gate's `partB/classify_buckets.py` puts in its group 4 (every
function outside its three named sets) by IBS Op sample share of FUNC_BODY (`cold_ops.txt`). `thresh.txt` is the
precedence-climb loop test of `wf_eval_expr` in a `buster-wf-cc` built from `972214c8` in a cloud container.

**Results:**
- On raddbg, group 4 holds 42.3% of FUNC_BODY's op samples. The largest are initializers and type inference, not
  calls: `wf_init_flat_struct_array_avx512` 6.86%, `wf_init_local_mem_cold` 4.54%, `wf_init_flat_2d_struct_array_cold`
  1.32% (12.7% together), `wf_infer_expr_type_cold` 4.18%. The call helpers have 6.6% (`wf_emit_call_full_cold`
  4.69%, `wf_expr_call_slow_cold` 1.89%). The initializers have almost no mispredicts or L1I misses. On sqlite3.c,
  group 4 holds 9.9%, led by `wf_emit_call_full_cold` (1.04%).
- `thresh` is stored once before the loop and reloaded by the loop test, `cmp 0x54(%rsp),%edi`, on every iteration.
  The reload depends only on `rsp`. The branch waits for `otop` in `%edi`.

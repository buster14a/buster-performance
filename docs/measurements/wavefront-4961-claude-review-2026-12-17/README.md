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

Only 8-22% of rbp-relative operands fit disp8. In resources.o 72% lie more than 4 KiB below rbp
(campaign.o 36%), because scalars declared after large local arrays are placed below them
(`dco_compose`: six `char x[BUSTER_DCO_PATH_BYTES]`). Operands based on rsp or r12, which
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

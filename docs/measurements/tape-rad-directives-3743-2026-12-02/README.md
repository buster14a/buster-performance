# System headers' object-like macros read where they are first used, and the directives' names scanned at once: the RAD Debugger's units on the 9700X

buster#3743's ninth round, after buster#3945 (kept expansions, a plan's plain uses). Two commits:

1. An object-like `#define` in a system header is recorded without its line being read, as #3911 did for function-like ones (`front_define_lazy`). Its first use reads it (`front_macro_read`) and makes it simple where its body is one token.
2. A lazy `#define`'s name is found 64 bytes a step (`front_name_end`), a directive's name by one 16-byte compare, and `front_macro_add` is inlined.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/). Release builds for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements ([`bp-ab.sh`](scripts/bp-ab.sh), summed by [`ab-sweep.py`](scripts/ab-sweep.py)). `n10` is `main` d23342429 with #3943 merged ([`m10.patch`](scripts/m10.patch)) and #3945's two commits ([`n10.patch`](scripts/n10.patch)).

## What the system headers hold

The system headers a unit includes hold 6,000 to 20,000 object-like `#define` lines, every group counted ([`define-shapes.txt`](census/define-shapes.txt), [`define_shapes.py`](scripts/define_shapes.py)). `metagen_main.c`'s: 6,562 function-like (lazy since #3911), 4,909 object-like whose line meets the lazy bytes, 867 that have one comment besides, and some 520 others. `raddbg_main.c`'s: 14,146, 4,759 and some 830 (glext.h's 5,110 constants, elf.h's, keysymdef.h's).

## The first form was slower

Taking an object-like line as the function-like ones are taken (`obj`, [patch](scripts/obj-src.patch), [`measure-obj.sh`](scripts/measure-obj.sh)) cost every unit ([summed](9700x/sweep-obj/summary.txt)): `n10` was 3.1% faster on `metagen_main.c`, 1.1% on the five and 3.0% on `sqlite3.c`, with some 10 M fewer instructions each. The census of the macro engine ([`census3.patch`](scripts/census3.patch)) gave `metagen_main.c` 11,639 engine substitutions against 5,993 ([before](census/metagen_main-before.txt), [first form](census/metagen_main-first-form.txt)), nearly all in math.h's declarations: `__MATHCALL_VEC` 320 fast uses to none, `__MATHDECL_1_IMPL` 0 substitutions to 762, `__CONCAT` 0 to 847. An instructions profile ([`bp-insn.sh`](scripts/bp-insn.sh); [before](9700x/insn-n10-metagen.txt), [after](9700x/insn-obj-metagen.txt)) put the increase in `front_substitute` and `front_engine`, and the cut in `front_number`, `front_lex_line`, `front_define_from` and `front_line_word`.

Two causes, each a use that a plan or a kept expansion had taken and the engine now did:

- **Names lexed before the first read.** The lexer writes a lazy macro's name as a macro's (`TAPE_FRONT_MACRO`), where a simple macro's is its one token. math.h's `_Mdouble_`, defined anew for each precision, is in every `__MATHCALL_VEC`'s arguments. The read now rewrites the raw tokens the lexer wrote since the `#define` (`front_raw_simplified`). That alone left 11,540 substitutions ([census](census/metagen_main-rewrite.txt)).
- **A kept expansion's check.** `front_kept_stands` refused a lazy macro: glibc's empty `__DECL_SIMD_cos` and its kin are each met first as the name a `##` of `__MATHCALL_VEC`'s plan makes. The check now reads a lazy object-like macro first: 6,088 substitutions ([census](census/metagen_main-final.txt); `radbin_main.c` 17,663 against 17,446).

With both (`obj2`, [patch](scripts/obj2-src.patch)) and the resolution copying a rewritten token with its run (`obj3`, [patch](scripts/obj3-src.patch)), against `n10` ([obj2](9700x/sweep-obj2/summary.txt), [obj3](9700x/sweep-obj3/summary.txt)):

| user cycles | `n10` | `obj3` | |
| --- | ---: | ---: | ---: |
| `metagen_main.c` | 49.89 M | 49.13 M | -1.5% |
| `raddbg_server_main.c` | 57.18 M | 56.15 M | -1.8% |
| `radbin_main.c` | 91.68 M | 91.00 M | -0.7% |
| `lnk.c` | 109.13 M | 108.55 M | -0.5% |
| `raddbg_main.c` | 321.42 M | 319.34 M | -0.6% |
| the five | 629.31 M | 624.17 M | -0.8% |
| `sqlite3.c` | 68.86 M | 68.42 M | -0.6% |

`obj2` reads the same within 0.1%: few rewritten tokens are hits.

## The names scanned at once

The second commit (`obj4`, [patch](scripts/obj4-src.patch), against `obj3`, [summed](9700x/sweep-obj4/summary.txt)): the five units 0.9% fewer user cycles, `metagen_main.c` 1.4%, `raddbg_server_main.c` 2.0%, `radbin_main.c` 0.8%, `lnk.c` 0.7%, `raddbg_main.c` 0.6%, `sqlite3.c` 0.4%, with 1.6% to 4.5% fewer mispredicted branches. A perf annotate had 88% of `front_macro_add`'s cycles on its copy of the caller's struct ([`bp-annotate.sh`](../tape-rad-kept-3743-2026-12-02/scripts/bp-annotate.sh)). `obj5` ([patch](scripts/obj5-src.patch), [summed](9700x/sweep-obj5/summary.txt)) is `obj4` without the inlining. It is 0.14% slower on the five units: four of the five RAD units are 0.13% to 0.22% slower, `metagen_main.c` and `sqlite3.c` within noise the other way.

## Correctness

- **The objects are the same**: the five units' and `sqlite3.c`'s, plain and `-g`, compiled in a cloud container by #3943's merge and by each form. `lnk.c` has `__TIME__`, so two of its compiles a second apart differ: compared back to back, they are the same.
- **`test-tape`** has a program of object-like macros in a system header (clang 23.1's 199 at `-O0`, at `-O2 -fwrapv` and under its undefined-behaviour sanitizer) and two units that must leave (a body right after a name, a name a splice joins to the next line).
- **Fuzzers.** [`obj_fuzz.py`](scripts/obj_fuzz.py), aimed at these macros: half the macros object-like, one-token, empty and spliced bodies, a body right after the name, a name a splice joins, a trailing comment, uses in `#if`, as plans' arguments, as the names a `##` makes, and many uses in a segment. It ran 1,500 units on the first form and 1,000 on the last, and the lazy macros' fuzzer 600 on the last, against #3943's merge: no difference ([outputs](fuzz/)).
- **Faults.** [`faults_obj.py`](scripts/faults_obj.py) ([log](faults/first-campaign.txt)), [`faults_obj2.py`](scripts/faults_obj2.py) ([log](faults/replanted.txt)), [`faults_obj3.py`](scripts/faults_obj3.py) ([log](faults/with-the-tests.txt)).
  - Correctness faults: any byte after an object-like name taken, a splice right after a name taken, a lazy macro standing unread, and every macro token rewritten. The fuzzer caught all four. `test-tape` caught the last at once, and the other three once its new units were in.
  - Speed-only faults: no simplification at the read, the raw tokens not rewritten, and stale hits taken. Neither caught them, as expected, since they only send uses to slower paths.

## A known file found by its path's hash (the next pull request)

An `#include`'s search asks, before each directory's open, whether the unit has read the path (`front_info_find`), and that scanned every file read so far with a `memcmp` where the lengths matched: some 500 questions of up to 440 files in a RAD Debugger unit (`front_include_find` 0.94% of `metagen_main.c`). The files are now hashed by their paths into a table of their indexes (`front_info_hashed`, [patch](scripts/info-src.patch), [`measure-info.sh`](scripts/measure-info.sh)). Against `obj4` (#3946's tree), eight placements ([summed](9700x/sweep-info/summary.txt)): the five units 0.52% fewer user cycles; `metagen_main.c` 0.66%, `raddbg_server_main.c` 0.92%, `radbin_main.c` 0.65%, `lnk.c` 0.70%, `raddbg_main.c` 0.33%; `sqlite3.c` the same within 0.1%. Every object is the same bytes, `test-tape` passes (its search directories' test among them), and the Clang Static Analyzer and `check-call-graph` find nothing.

## A directive's name by a perfect hash (the same pull request's second commit)

`front_directive_name` tested a name's length and then `memcmp`'d it against each directive's in turn, about 47 cycles a directive in `metagen_main.c` (1.49% of its profile). The name's first 8 bytes, zero past its end, are now hashed by a multiplier that gives each of the 12 keys a slot of 16 (`include_next` is `include_` and a tail of `next`), and one compare of the key and the length decides ([patch](scripts/dname-src.patch), [`measure-dname.sh`](scripts/measure-dname.sh)). Against the path table's tree, eight placements ([summed](9700x/sweep-dname/summary.txt)): the five units 0.19% fewer user cycles, every unit 0.08% to 0.25% fewer, `sqlite3.c` 0.34%. [`dname_check.py`](scripts/dname_check.py) compiled 290 names (the directives, their near-misses with a byte more or less, other cases, 15 to 17 letters) as live directives and in skipped groups with both builds: 580 units, no difference. Every object is the same bytes.

## The whole, then and now

The tree the speed-ups started from (`start`: `main` 76a77abcd with #3883's fixes, as in [tape-rad-total-3743-2026-12-01](../tape-rad-total-3743-2026-12-01/)) against #3947's (`now`: `main` d23342429 with #3943, #3945, #3946 and #3947), eight placements ([summed](9700x/sweep-whole/summary.txt), [`measure-whole.sh`](scripts/measure-whole.sh)). `now` also has what other sessions merged in between.

| | ms, start | now | | user cycles, start | now | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 13.34 | 10.44 | -21.7% | 59.68 M | 48.29 M | -19.1% |
| `raddbg_server_main.c` | 14.93 | 11.84 | -20.7% | 66.96 M | 55.00 M | -17.9% |
| `radbin_main.c` | 22.40 | 18.87 | -15.8% | 103.48 M | 89.73 M | -13.3% |
| `lnk.c` | 25.39 | 22.01 | -13.3% | 120.52 M | 106.57 M | -11.6% |
| `raddbg_main.c` | 80.10 | 63.58 | -20.6% | 390.82 M | 315.28 M | -19.3% |
| the five | 156.14 | 126.72 | **-18.8%** | 741.47 M | 614.88 M | **-17.1%** |
| `sqlite3.c` | 13.52 | 13.41 | -0.8% | 68.54 M | 67.85 M | -1.0% |

The kernel's cycles fell with them (`metagen_main.c` 14.13 M to 9.49 M, `raddbg_main.c` 53.17 M to 36.99 M). `sqlite3.c` runs 3.4% more instructions (162.97 M to 168.50 M, the identifier table's slots fetched ahead) in fewer cycles.

# `long double` in the tape path (buster#3743, 2026-11-30)

What stopped the tape path on musl after [the small units' round](../README.md) was `long double`: 284 of the
units it still left stopped there first. This directory has the runs for the change that takes it
(`c_tape_f80.c`), for the ABI corrections the work found (records that hold a `long double`, packed records), for
two conventions a cross-check against the checker's programs found wrong on `main` too (transparent unions, records
aligned past 16 bytes), and for what all of it costs a unit that has none of these.

Everything timed is from the Ryzen 7 9700X under its lock, a process a unit on CPU 2 (`scripts/small10.sh`,
`scripts/chain-ld*.sh`). The work was built first on `main` at `ec87a4b3f` and then on `main` at `580cfc785`,
which had the RAD Debugger's constructs (buster#3800); the product is that `main` with the pull request's diff
applied (`scripts/tree2.sh`), built Release for znver5. The pull request's head is `5e2ee4a1a` with the same diff:
one commit on, which gave an attribute flag a bit of its own.

## What the path takes now

| musl's 1,355 units | `main` `ec87a4b3f` | `main` `580cfc785` | the pull request |
| --- | ---: | ---: | ---: |
| written by the tape path | 958 | 1,013 | **1,191** |
| left to the direct path | 88 | 57 | 4 |
| left to the full pipeline | 309 | 285 | 160 |

`results/bails-tape-musl.txt` has each of the 164 units still left with its reason: `_Complex` results, parameters
and objects 59, a record defined inside a type name 44 (the bit casts of musl's `libm.h`,
`((union { float f; uint32_t i; }){ x }).i`), inline assembly the table has no row for 19 (the x87 instructions of
`src/math/x86_64`), `#pragma STDC FENV_ACCESS` 15, a function defined through a typedef 9, a compound literal of a
scalar 8, a name that isn't a constant in a type's constant 7, wide string literals 3.
`results/bails-direct-musl.txt` has the 160 the direct path then leaves too.

## Timings

`results/small10.log` is the pull request's head; `small10-main-580cfc785.log` is `main` in the hold before it.
(`small10-first-build.log` to `-fourth-build.log` are the four builds on `ec87a4b3f`, the fourth the last before
the merge; `-fifth-build.log` is the merge before the `++` helper was marked cold.) Two rounds of the whole lists,
then three rounds of three runs of the units the path writes.

| | tcc | buster, direct | `--tape` |
| --- | ---: | ---: | ---: |
| the 1,191 musl units the path writes | 0.823 to 0.825 s | 0.824 to 0.826 s (1,007 its own, 184 the full pipeline's) | **0.574 to 0.576 s** |
| user cycles | 2.956 to 2.961 G | 2.346 to 2.348 G | 1.626 G |
| kernel cycles | 1.354 to 1.362 G | 1.737 to 1.745 G | 1.183 to 1.189 G |
| all of musl's 1,355 | 0.921 to 0.926 s | 1.147 to 1.148 s | **0.980 to 0.999 s** |
| user cycles | 3.297 G | 3.406 to 3.410 G | 2.968 to 2.986 G |
| kernel cycles | 1.520 to 1.524 G | 2.330 to 2.335 G | 1.924 to 1.990 G |
| Lua's 33 units | 61.5 to 63.0 ms | 56.8 to 59.2 ms | 41.3 ms |

`main` at `580cfc785`: all 1,355 by `--tape` 1.199 to 1.201 s (1,013 its own, 57 the direct path's, 285 the full
pipeline's); the 1,013 it wrote 0.503 to 0.507 s for tcc's 0.713 to 0.714 and the direct path's 0.576 to 0.578.
On `ec87a4b3f` with the change (the fourth build): the 1,135 units the path wrote there 0.543 to 0.544 s for tcc's
0.773 to 0.778; all 1,355 in 1.058 to 1.070 s.

**The units the path leaves, three ways** (`results/refused.log`, `scripts/refused.sh`: the 164, three runs each,
twice):

| | elapsed | user cycles | kernel cycles |
| --- | ---: | ---: | ---: |
| the full pipeline alone (`--no-direct`) | 0.280 s | 0.876 to 0.877 G | 0.526 to 0.527 G |
| the direct path's attempt first (the default) | 0.332 to 0.334 s | 1.069 to 1.071 G | 0.627 to 0.635 G |
| `--tape`: this path's attempt, the direct path's, the full pipeline | 0.393 to 0.399 s | 1.297 to 1.301 G | 0.728 to 0.756 G |

The direct path takes 4 of the 164. Behind the tape path its attempt costs a unit 0.32 ms (1.2 M user cycles and
0.6 M of the kernel's) and the tape path's own 0.38 ms; without the direct path's, all of musl by `--tape` would
read about 0.93 s (an estimate from these differences, not a run).

`sqlite3.c` by the product (`results/prod-*.log`, 30 runs twice):

| | instructions | user cycles | task clock |
| --- | ---: | ---: | ---: |
| `main` `ec87a4b3f` | 157,957,804 | 63.39 to 63.40 M | 12.54 to 12.56 ms |
| with the first build | 159,222,241 | | |
| with the fourth (literals converted where compiled) | 157,877,869 | 63.11 to 63.14 M | 12.49 ms |
| `main` `580cfc785` | 157,669,492 | 63.08 to 63.11 M | 12.25 to 12.26 ms |
| the merge with it (`long-double-5`) | 158,001,666 | 63.38 to 63.64 M | 12.30 to 12.42 ms |
| the merge, the `++` helper cold (`long-double-6`) | 157,603,917 | 63.15 to 63.20 M | 12.27 to 12.28 ms |
| the pull request's head, `40feac918` (on `5e2ee4a1a`, with the vectors' exception) | **157,609,193** | 62.96 to 62.97 M | 12.23 to 12.24 ms |

(`prod-stale-tree.log` is a run of a tree that had not been rebuilt: `chain-ld.sh`'s first step failed on a patch
left applied there, which `chain-ld2.sh` cleans.)

Sweeps of eight placements of the tape harness on `sqlite3.c`, 16 readings a build:

| | cycles, mean (min to max) | instructions | mispredicted |
| --- | ---: | ---: | ---: |
| `results/sweep`: `ec87a4b3f` | 63.266 M (62.795 to 63.862) | 158.002 M | 758.7 K |
| with the fourth build | 63.140 M (62.942 to 63.546) | 157.924 M | 757.9 K |
| `results/sweep-merged`: `580cfc785` | 63.168 M (62.841 to 63.642) | 157.722 M | 756.3 K |
| the merge, the helper cold | 63.215 M (62.967 to 63.453) | 157.658 M | 755.2 K |

The change is the same cycles as `main` in both: the differences, 0.13 M under and 0.05 M over, are well inside what
a placement moves a build (1.1 M and 0.8 M between `main`'s eight).

## Checks

- **Programs against clang** (`programs/`, `scripts/run.sh NAME`): `t1.c` and `t2.c` (arithmetic, the comparisons
  with NaNs, every conversion, arguments and results, variable arguments, statics, members, conditionals), `t3.c`
  (folded NaNs and infinities, `__builtin_nanl`, `__builtin_infl`), `t4a.c` with `t4b.c` (objects and functions of
  another unit, through a shared library's GOT and PLT too): the same output, with and without `-fPIC`.
- **musl.** A `libc.a` of the path's objects (1,152 of its 1,315) runs the comparison's workload to its checksum,
  977155734192. `programs/mld.c` linked against it and against a musl built by clang `-O1` from the same sources
  prints the same 907 lines (`results/mld.out`): the `long double` library (70 functions over 14 arguments),
  `strtold`, `strtod` and `strtof` on 30 spellings, `printf` and `sscanf` of them.
- **The repository's own units** (the object oracle, 5,162 units in two modes, against `main` at `5e2ee4a1a`): of
  the 2,814 objects the path wrote at `main`, 2,774 are the same bytes and 40 are no longer written (the 20 units
  under "What the cross-check found"); 9 units more compile. Of those, four with a `tested()` give clang's
  results, two that are data are clang's bytes, and all have clang's global symbols but one that copies 300 bytes
  inline where clang calls `memcpy`.
- **The checker's programs** (below): 76 by the product and 152 objects by the harness in its two modes give
  clang's results.
- **Lua's 33 units** all compile by the path as before, and the interpreter gives clang's output on the
  comparison's five scripts; SQLite's shell, both of its units compiled by the product's `--tape`, gives clang's
  output on the repository's four SQL scripts (`scripts/xcheck/sqprod.sh`).
- **The RAD Debugger** (below): its five units compile by the path, as at `main`.
- **The front's tokens** are clang's on `sqlite3.c`, `shell.c`, c-testsuite's 220 programs and the preprocessor
  cases; `test-tape` (69 programs, 54 refusals) passes under the address, undefined-behaviour and memory
  sanitizers, the static analyzer has no finding, and the unit's call graph has no cycle.

## The ABI corrections

`programs/abi*.c` and `pk*.c` are a caller and a callee over eight record shapes with a `long double` and ten
packed ones; each pair was compiled by the path and by clang and linked in all four combinations.

- **Records of 16 bytes with a `long double`.** `main` passed and returned every one in memory. clang, by the ABI's
  merge of classes, passes `union { long double f; struct { uint64_t m; uint16_t se; } i; }` (musl's `ldshape`) in
  two general registers and returns it in `rax:rdx`; passes one with integers in the first eightbyte alone in
  memory; and passes a record that is the `long double` alone in memory and returns it in `st(0)`. With a caller by
  one compiler and a callee by the other, `main`'s objects crashed on the first. All four combinations agree now;
  the path leaves a unit that returns the third kind, or passes a shape whose classes depend on its members' order.
- **Packed records.** `main` classed every packed record with a member wider than a byte as memory's; clang's
  rule is a member that isn't at a multiple of its type's alignment. `struct { int a; int b; }` packed read zeros
  across the boundary with clang, or crashed. Ten shapes agree in all four combinations now.
- `test-tape`'s two probe cases (`programs/f.c`, `g.c`) call each function a second time through a pointer of the
  type its classes imply (two words in two registers, eight words whose last two are the stack's, a result's
  address first). Their expected results are clang's for the halves compiled as two units (`f_callee.c`,
  `f_caller.c`): in one unit the casts are undefined behaviour and clang `-O2` gives another answer.
- **A folded invalid operation** (`0.0 / 0.0`) was the hardware's NaN, whose sign is set; clang folds to the
  positive one. Fixed for `double` and `float` too (`programs/t3.c`).

## What the cross-check found

`scripts/xcheck/xcheck.sh` (with `harness.sh`, which cuts the checker tests' harness out of
`c_check_program_test.c`): every unit of the corpus's tests that the path writes an object for and that defines
`tested()`, linked with clang's build of the harness and with clang's build of the same unit whose globals are
renamed `oracle_NAME`, as `test-checker` makes its oracle; the harness runs both on the same inputs. (The scripts'
paths are the session's.)

`results/xcheck/harness-main-580cfc785.txt`: on `main`, 146 objects agreed and 22 lines did not. Two of the eleven
units are not disagreements: `hidden-result-direct-temporary-alignment.c`'s expected value is not clang's by the
test's own account (the path gives the test's `11 * n + 52`), and `overloadable-feature-query-native.c` asks
`__has_attribute(overloadable)`, which the record's harness answers 0 and the product answers as the full pipeline
does (it leaves the unit). The other nine were wrong code against clang:

- **A `transparent_union` attribute on a union's definition** was read and dropped. The union passed by its own
  classes where clang passes its first member's: `union { struct { float x, y; } p; struct { int a, b; } q; }` in a
  general register where clang's callee reads `xmm0`.
- **A transparent union's typedef** (`typedef union U T __attribute__((transparent_union))`) was given its first
  member's type. That is the union's convention only where every member is a pointer (glibc's `__SOCKADDR_ARG`,
  what #3800 learned the attribute for): the attribute makes the union itself transparent, under its tag too, and
  an argument of another member's type was converted to the first's where clang stores it as it is.
- **A record aligned past 16 bytes** (`struct { _Alignas(32) long a; int b; }`) took the next eight bytes among the
  stack's arguments, where clang aligns the stack for it and puts it at a multiple of its alignment.

The path leaves those shapes now (20 units of the corpus). `results/xcheck/harness-branch.txt` and
`product-branch.txt`: 152 objects and 76 units agree, and the two explained lines are what is left.

**The rule about alignment took the RAD Debugger's units at first.** A vector of 32 or 64 bytes is a record to the
path and as aligned as it is large; the rule refused it as an argument, and `immintrin.h`'s functions pass
`__m256i` and `__m512i`. `test-tape` passed: its vector program gave only 16-byte vectors to functions. The owner
asked for the RAD sources, the four units that compile without graphics headers were all refused
(`an argument of a type the path doesn't pass`), and the rule got its exception with a program that passes such
vectors (`programs/shapes/vectors-by-value.c`).

`results/rad/` (`scripts/xcheck/radunits.sh`, `fndiff.py`; EpicGamesExt/raddebugger at `5b0d5f6`, the product a
Develop build in the session's container, so its times are not measurements): all five units are written by the
tape path, by the branch as by `main` at `5e2ee4a1a`. `raddbg_server`'s and `metagen`'s objects are the same
bytes. In `radbin`'s and `raddbg`'s one function differs, `coff_reloc_list_push`, and in `radlink`'s five, that one
and `cv_make_const`, `cv_make_data32`, `cv_make_inline_site` and `cv_make_udt`: each takes a packed record by value
whose members are at their alignments (`COFF_Reloc`, CodeView's symbol records), which the path passes in
registers now, as clang does. Nothing in those units calls them (`linker/tests/linker_tests.c`, which does, is the
torture program's); the other differences in `radlink.o` are the displacements of code 16 bytes further on. The
programs were not linked or run here.

**The units on the 9700X** (`results/rad/radtime.log`, `scripts/xcheck/radtime.sh`: the pull request's head, a
Release build for znver5, whole processes on CPU 2, ten runs twice; a unit's bytes are the files it enters, each
once, by clang's `-M`; the library headers that machine has no packages for are copies beside the sources):

| unit | files | bytes entered | `--tape` | | user cycles | kernel cycles | instructions | mispredicted | clang `-O0` | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 409 | 8.37 MB | 13.1 to 14.6 ms | 0.64 GB/s | 58.2 to 58.6 M | 12.9 to 15.5 M | 174.8 M | 535 K | 156 ms | 12 times |
| `raddbg_server_main.c` | 463 | 8.91 MB | 14.4 to 14.7 ms | 0.62 GB/s | 65.1 to 65.5 M | 13.2 to 15.8 M | 193.6 M | 614 K | 183 ms | 13 times |
| `radbin_main.c` | 510 | 10.26 MB | 21.5 to 22.0 ms | 0.48 GB/s | 100.0 M | 19.6 to 21.6 M | 314.1 M | 882 K | 329 ms | 15 times |
| `lnk.c` | 551 | 11.16 MB | 24.2 to 24.8 ms | 0.46 GB/s | 116.5 to 116.6 M | 19.0 to 21.1 M | 343.5 M | 1,150 K | 536 ms | 22 times |
| `raddbg_main.c` | 762 | 35.51 MB | 94.0 to 94.2 ms | 0.38 GB/s | 464.1 to 464.7 M | 52.6 to 53.1 M | 1,875.1 M | 2,839 K | 1,825 ms | 19 times |

(The GB/s is the bytes over the better round's time; `sqlite3.c`'s 9.5 MB in 12.2 ms is 0.78 GB/s by the same
count. The kernel's share is a fifth of a small unit's cycles here: 2,500 to 3,100 page faults a unit, where
`sqlite3.c` takes 919.)

## Planted faults

`scripts/fault.py LIST` applies each fault of a list to a copy of the sources, builds `test-tape` and runs it.
On the pull request's code (`results/faults/`):

| | planted | caught |
| --- | ---: | ---: |
| `faults1.py`: `c_tape_f80.c` (opcodes, operand order, conditions, conversions, constants) | 40 | 40 |
| `faults2.py`: values, expressions, statements, the literal, the records' classes | 47 | 46 |
| `faults3.py`: packed records | 3 | 3 |
| `faults5.py`, `faults6.py`: transparent unions, records aligned past 16 bytes, the vectors' exception | 12 | 12 |

The one that isn't caught makes the constants' pool start at its first entry, which nothing can see.
(`faults1-merged.log` has one more line, `base`: the sources with no fault, which pass.) The first tests caught 62
of the first 77 (`results/faults*-first-tests.log`, on `ec87a4b3f`); what they missed: a `-0.0L` constant, an
unsigned 64-bit conversion whose two errors of 2^63 cancelled in the case's sum, `va_arg`'s alignment after an
8-byte stack argument, a `long double` for a parameter of another type, a compound assignment through registers, a
constant condition's `int` arm, the `l` builtins, a `double`'s folded NaN, and the record shapes the path doesn't
class. One of the cases added for those found a real fault: a union's `double` member hidden under an integer
member in the same bytes, where the ABI's merge depends on the members' order. Of the twelve, two were missed
first: the typedef rule looking at its first member alone (no case had a pointer first and something else
second), and `va_arg`'s refusal, whose case was refused for its initializer before it reached `va_arg`.

## What it costs a unit that has no `long double`

The first version cost `sqlite3.c`'s compile 1.26 M instructions (0.80%: 157.958 M at `main`, 159.222 M), found by
the product's run (`results/prod-*.log`). Where:

- **The generator**, by function and by line under callgrind (the generator alone on `sqlite3.c`'s tokens, a build
  for haswell), and by variants with one hook taken out (`scripts/var.py`): `tape_cc_convert`, inlined everywhere,
  had grown by a second slow call, and `tape_cc_arith_reg` was no longer inlined into the operators;
  `tape_cc_to_flags` had answered its quick cases without a frame, by the compiler's own splitting, and with one
  more case made its frame first; `x++` of a `long double` was a branch of `tape_cc_incdec`, which is inlined into
  the expression loop, and cost that loop 345 K instructions of register moves; a call's result was tested for
  three classes; and a record's members were each looked at twice. Each is behind the branch that was rare
  already: 215.225 M instructions at `main`, 215.849 M first, 215.201 M then.
- **The front.** With `main`'s front the harness read 66 K instructions under `main` a compile, and with the new one
  307 K over, whatever shape the number reader had (`scripts/ldvar/`, `results/ab*.log`: 31 compiles a run). The
  cause was not the reader's code: every unit's predefined macros spell the type's limits (`__LDBL_MAX__`,
  `__LDBL_MIN__`, `__LDBL_DENORM_MIN__`, `__LDBL_NORM_MAX__`), and `strtold` takes 90 to 190 K instructions for
  each. The front keeps the literal's spelling now and the generator converts it where it compiles it: 80 K
  instructions under `main` a compile of `sqlite3.c`.
- **The merge.** #3800's count on `sqlite3.c` was under its `main`'s and this change's under its own; merged, the
  product read 332 K over (158.002 M for 157.669 M). The generator alone: 430 K over, 398 K of it
  `tape_cc_expr`'s own (`results/variants-merged.log`, `scripts/var3.py` with `v3.py` to `v5.py`). Taking the `++`
  helper's call out gave all of it back; the conversion's and the condition's hooks, each taken out, none. The
  call is in the expression loop through `tape_cc_incdec`, with four arguments where `main` had a refusal's two.
  Marking the helper cold left 32 K (expecting the branch too, or keeping `tape_cc_incdec` out of line, left
  428 K): 157.604 M for `main`'s 157.669 M by the product.

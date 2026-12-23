# One reader for `-O0` and `buster-wf-opt`: what the design rests on

Counts and one timing for the design in [buster#6173](https://github.com/buster14a/buster/pull/6173)
(`docs/wavefront-one-front-end.md`), part of [buster#6089](https://github.com/buster14a/buster/issues/6089). Everything
is `main` at `9dd989d`, except the timing, which also has #5520's baseline `2f5b6515f`. The counts ran in a cloud
container (clang 23.1.8, gcc 13.3, drivers at `-O1`), the timing on the Ryzen 7 9700X under its lock.

**Not in it:** c-testsuite, which the session couldn't fetch. The RAD Debugger (`5b0d5f6`, the five units of
`wf_gate_rad`) was added after #6173 was merged, and so was section 7, which corrects what section 2 said about valid
files.

| Question | Answer |
| --- | --- |
| What does the first lowering cost on `sqlite3.c`? | 33.1 M user cycles of the baseline's 227.6 M (14.6%), 33.9 M on `main` |
| How many errors are lost without it? | 149 of the 495 that `buster-wf-cc` finds in 580 invalid units, less 5 that `buster-wf-opt` misses today as well |
| What else does B1 take from it? | the bracket masks, the prototypes, and functions that a body declares first |
| How many names change their type after a function that uses them? | 3 in `sqlite3.c`, 2 in Lua, 2 in musl, 8 in the RAD Debugger. By the log as it is today, 8,758 in `sqlite3.c` alone |
| Do the two readers disagree about types? | In 0.9% of the steps, nearly always only in how the same type is written |
| Which conversions at run time are wrong? | 436 of 43,474 cells in `buster-wf-cc`, by five rules, and 76 in `buster-wf-opt -O2`, all `_Atomic _Bool` |

## 1. The first lowering (`results/first-lowering.txt`)

`scripts/no-first-lowering.patch` leaves out the call. Both builds write the same object. 15 interleaved rounds at two
placements (`scripts/hold.sh`, `scripts/build-timed.sh`: 0 and 1,040 bytes of padding, in the hot sections too). B1's
code moved in its page between the two, but was at the same place in its cache line. The difference stands, because that
code is at one address in the two builds that are compared. 0, 1,056 and 1,584 give three places.

| | M cycles, user | M instructions | K mispredicts | IPC | M cycles, kernel |
| --- | ---: | ---: | ---: | ---: | ---: |
| `2f5b6515f` | 227.6 | 452.3 | 3,323 | 1.99 | 26.8 |
| the first lowering in it | 33.0 and 33.3 | 57.8 | 563 | 1.75 | 0.5 |
| `9dd989d` | 229.0 | 454.6 | 3,340 | 1.99 | 26.7 |
| the first lowering in it | 33.6 and 34.2 | 59.0 | 582 | 1.74 | 0.3 |

Samples by address gave 32.1 M ([#5520's baselines](../wavefront-opt-stage0-5520-2026-12-22/README.md)). One of those
functions also holds code of B1's, so I first took 3.8 M off. That was wrong: without the extra pass, the code after it
is faster too. Without it there are 21% fewer L1I misses and 20% fewer op-cache misses.

## 2. Lost errors (`results/errors.tsv`, `results/error-chains.tsv`, `results/errors-by-need.txt`)

**Units** (`units/`): the repository's `tokens-bad.txt` (288); `constraints.txt`, the 70 units of #5520's record written
again from their names and results; `extra.txt`, 100 more; `required.txt`, the units that `wf_gates` has refused (101);
and the 21 probes of David's review of #6089 (`review-probes/`). `constraints.txt` gives the recorded results, apart
from five units whose original text must have been another one. None of the five is a lost error in the record.

`error-chains.tsv` has the calls that lead to each lost error in `-O0`'s lowering, from `gdb` (`scripts/sites.py`).

| What brings the error back | Errors |
| --- | ---: |
| the shared checks on in B1 (`scripts/shared-checks-on.patch`) | 24 |
| the walks over statements and expressions | 96 |
| B1's reader for declarations in a body | 25 |
| `asm` without parentheses (1), and limits of `-O0`'s lowering that the optimizer doesn't have (3) | 4 |

- **Five of the 149 are accepted today as well:** `probe-late` and `probe-late_param_decl` use a name that is declared
  later ([buster#6172](https://github.com/buster14a/buster/issues/6172)). `attr-29`, `attr-31` and `pragma-11` are
  attributes and a pragma that `buster-wf-cc` doesn't support, and clang takes them. So 144 can be lost.
- **Valid files with the shared checks on:** B1 refuses 1 of 1,348, musl's `if_nameindex.c`, where it takes
  `sizeof(struct S[n + 1])` for a constant. The fixture `vla_types.c` has the same. This record first said 3 of 1,343
  and blamed the checks for `case offsetof(...)` too. That one is a stale mask (section 7).
  `results/shared-checks-valid-*.txt` are the runs from before that was known.
- **An endless loop:** with them on, `switch (a) { case b: ... }` never ends in B1's walk, which only asks for refusals.
- **Crashes of `buster-wf-opt` today,** on invalid code that `buster-wf-cc` accepts: a member of an `int` or of a
  pointer (`p.a`), and a cast to a struct. Two of the seven units always crash, and five in 64% to 86% of 100 runs
  (`results/crash-rates.txt`).

## 3. Names (`results/names.tsv`, `results/names-changed.tsv`)

`scripts/names-census.patch` notes what each identifier of each body means where the body is defined, and compares that
with the end of the file. It counts only functions that are read.

| | `sqlite3.c` | Lua, 33 files | musl, 1,309 files | RAD Debugger, 5 files |
| --- | ---: | ---: | ---: | ---: |
| functions read | 2,544 | 1,092 | 2,853 | 5,434 |
| body tokens | 547,629 | 197,678 | 296,090 | 2,393,474 |
| of those, identifiers | 141,634 | 39,289 | 69,573 | 656,616 |
| body tokens of definitions that nothing refers to, which aren't read | 834 | 6,824 | 1,072,021 | 1,751,268 |
| different names in a function, added up | 40,949 | 13,390 | 21,457 | 130,019 |
| names with a log entry after the function | 8,758 | 1,469 | 1,606 | 21,362 |
| names that mean something else at the end | 21 | 2 | 2 | 8 |
| of those, names that would be given back | 3 | 2 | 0 | 8 |

- **Most later entries are definitions after a prototype.** They mean the same.
- **What does change:** in `sqlite3.c` 16 are structs that are completed later, 3 are names that are new later (used as
  a member or a local variable), and 2 are `sqlite3_temp_directory`, a tentative definition that gets its place later.
  musl's 2 are such definitions too. The RAD Debugger's 8 are `cpuid` in `lnk.c`, which is a function's name later.
- **The log** gets 43,908 entries for `raddbg_main.c`, the most of any file. It holds 524,288.
- **A struct's body is stored and parsed only when it's needed.** `complete` stays 0 until then, so `has_lazy` counts
  too.

## 4. Types (`results/types.tsv`, `results/types-corpora.txt`, `results/types-fixtures.txt`)

`scripts/types-census.patch` logs the type after each operand, postfix operator and reduction, in `-O0`'s walk and in
B1's, and compares them by token.

| | `sqlite3.c` | Lua | musl | RAD Debugger | value fixtures |
| --- | ---: | ---: | ---: | ---: | ---: |
| the same type | 178,814 | 58,885 | 100,177 | 774,114 | 584,007 |
| the same struct of the function, numbered again | 61 | 0 | 856 | 12,027 | 639 |
| another | 787 | 283 | 485 | 8,389 | 3,412 |
| only in B1's walk | 33,069 | 8,596 | 9,723 | 76,445 | 34,066 |
| only in `-O0`'s walk | 144 | 9 | 144 | 209 | 159 |

- **A struct that a body declares** gets a new number each time the body is read. The script compares size, alignment,
  and the members' names, places and types.
- **Another type** is nearly always another way to write the same one: a string literal keeps its array type or not, a
  function is a pointer or its result, a bit-field or an `_Atomic` object keeps its mark on the value.
- **Three rules are wrong in `-O0`:** `va_start` has the type `int` instead of `void`, `c ? s : t` of two operands
  narrower than `int` isn't promoted (nor is a sum of two such, 2 times in `raddbg_main.c`), and `c ? x : (void)0` has
  the type of `x`. The first two changed no result in section 5's cells, nor in a program with 17 uses of such `?:`.
- **Only in B1's walk** are the operands that `-O0` reads in shortcuts: arguments, subscripts, `x = y;`, `return x;`.

## 5. Conversions at run time (`results/conversions-*.txt`, `results/conversions-wrong.tsv.xz`)

`scripts/conv.py` writes a function for every scalar type in up to 26 forms and for seven bit-fields, every destination
type and every place where C converts: 44,098 cells. The operands are objects of a unit that clang compiles, and so are
the functions that take arguments and results, so the calls cross compilers. Five sets of values run through clang, gcc
and both drivers. A cell counts where clang and gcc agree and clang's sanitizer finds nothing undefined, with a process
for each set of values, since it reports a place only once.

| `buster-wf-cc`, 436 wrong of 43,474 | Cells |
| --- | ---: |
| `-` on an `_Atomic` object ([#5853](https://github.com/buster14a/buster/issues/5853)) | 162 |
| a builtin's argument isn't converted to its parameter ([#5996](https://github.com/buster14a/buster/issues/5996)) | 92 |
| a compound assignment isn't done in the common type ([#6060](https://github.com/buster14a/buster/issues/6060)) | 88 |
| `-` and `~` on a `_Bool` ([#5839](https://github.com/buster14a/buster/issues/5839)) | 58 |
| the arms of `?:` aren't converted, with an `__int128` ([#6181](https://github.com/buster14a/buster/issues/6181)) | 36 |

**#6060 and #6181 are fixed since.** At `81b1118` the same matrix has 312 wrong cells, those of the other three rows.

`buster-wf-opt -O2` has 76 wrong cells, all with an `_Atomic _Bool`
([#6186](https://github.com/buster14a/buster/issues/6186)). Both drivers refuse 146 cells: `__builtin_ffs`,
`__builtin_parity`, and `op=` on an `_Atomic` object of 80 or 128 bits.

## 6. References (`results/references.tsv`, `units/references/`)

Which uses make each driver check a function that it holds back until something names it. The function has an error
inside, so a check shows as a refusal.

## 7. What B1 takes from the first lowering (`results/without-first-lowering-valid.txt`)

Without the first lowering, some functions that are valid go to `-O0`'s code. None is compiled wrong.

| B1 needs | Where it shows | Afterwards |
| --- | --- | --- |
| a function's bracket depths and masks (`wf_structure_tile`). It computes them only for some of its own readers, and shared functions such as `offsetof`'s read the tile's | `case offsetof(...)` in musl's `strptime.c`. With the shared checks on, errors in `sqlite3.c`, `strptime.c` and RAD's `lnk.c` | gone when B1 computes them for each function (the same patch) |
| the parameters of a prototype that is still stored as tokens. B1 finds numbers in a table of its own, but not vectors | 72 functions of the RAD Debugger's five programs, and `double_vector_caller.c`, `always_inline*.c` and `abi.c` of the fixtures | gone when B1 parses it at the call (`scripts/b1-own-state.patch`). A bound such as `a[n]` in it mustn't mark the caller's types as variable (`vm_types`) |
| a binding for a function that a body declares first | `type_quals.c` of the fixtures | open |

With the first two in place, SQLite, Lua, musl and the RAD Debugger (1,348 files) end as with the first lowering, and
with the same objects. So do the 235 files that `wf_gen` writes for 16,000 cases, and 385 of 387 fixtures. The other two
are the third row, and `unity_b.c`, a part of another file that lacks its declarations: its error is one of the lost
ones. The count of lost errors doesn't change either: 149, and 125 with the shared checks on.

## To run it again

`scripts/build1.sh TREE OUT SOURCE [-IDIR]` builds a driver for the counts, `build-libc.sh` one with a census patch,
whose code needs libc's start. The Python scripts read `WORK`, a directory with `checks/` (the files of `units/`),
`bin/` and `tools/`, and `BUSTER`, a checkout. `names.sh` and `types.sh` take the driver, the frozen corpus
(`fetch-pinned corpus`), Lua's directory and an output directory. `rad.sh` takes the RAD Debugger's checkout
(`fetch-pinned raddebugger`), a copy of clang's headers, an output directory and the driver. The copy has `float` where
`avx512fp16intrin.h` and `avx512vlfp16intrin.h` have three `_Float16 _Complex` parameters, which we refuse.

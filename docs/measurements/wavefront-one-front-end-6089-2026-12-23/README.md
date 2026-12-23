# One reader for `-O0` and `buster-wf-opt`: what the design rests on

Counts and one timing for the design in [buster#6173](https://github.com/buster14a/buster/pull/6173)
(`docs/wavefront-one-front-end.md`), part of [buster#6089](https://github.com/buster14a/buster/issues/6089). Everything
is `main` at `9dd989d`, except the timing, which also has #5520's baseline `2f5b6515f`. The counts ran in a cloud
container (clang 23.1.8, gcc 13.3, drivers at `-O1`), the timing on the Ryzen 7 9700X under its lock.

**Not in it:** the RAD Debugger and c-testsuite. The session couldn't fetch either.

| Question | Answer |
| --- | --- |
| What does the first lowering cost on `sqlite3.c`? | 33.1 M user cycles of the baseline's 227.6 M (14.6%), 33.9 M on `main` |
| How many errors are lost without it? | 149 of the 495 that `buster-wf-cc` finds in 580 invalid units |
| How many names change their type after a function that uses them? | 3 in `sqlite3.c`, 2 in Lua, 2 in musl. By the log as it is today, 8,758 in `sqlite3.c` alone |
| Do the two readers disagree about types? | In 0.7% of the steps, nearly always only in how the same type is written |
| Which conversions at run time are wrong? | 436 of 43,474 cells in `buster-wf-cc`, by five rules, and 76 in `buster-wf-opt -O2`, all `_Atomic _Bool` |

## 1. The first lowering (`results/first-lowering.txt`)

`scripts/no-first-lowering.patch` leaves out the call. Both builds write the same object. 15 interleaved rounds at two
placements (`scripts/hold.sh`, `scripts/build-timed.sh`: 0 and 1,040 bytes of padding, in the hot sections too).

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

- **With the shared checks on,** B1 refuses 3 of 1,343 valid files: `sqlite3.c`, musl's `strptime.c`
  (`case offsetof(...)`) and `if_nameindex.c` (`sizeof(struct S[n + 1])`). musl's other 1,307 objects stay the same.
- **An endless loop:** with them on, `switch (a) { case b: ... }` never ends in B1's walk, which only asks for refusals.
- **Crashes of `buster-wf-opt` today,** on invalid code that `buster-wf-cc` accepts: a member of an `int` or of a
  pointer (`p.a`), and a cast to a struct. The last one comes and goes between runs.

## 3. Names (`results/names.tsv`, `results/names-changed.tsv`)

`scripts/names-census.patch` notes what each identifier of each body means where the body is defined, and compares that
with the end of the file. It counts only functions that are read.

| | `sqlite3.c` | Lua, 33 files | musl, 1,309 files |
| --- | ---: | ---: | ---: |
| functions read | 2,544 | 1,092 | 2,853 |
| body tokens | 547,629 | 197,678 | 296,090 |
| body tokens of definitions that nothing refers to, which aren't read | 834 | 6,824 | 1,072,021 |
| of those, identifiers | 141,634 | 39,289 | 69,573 |
| different names in a function, added up | 40,949 | 13,390 | 21,457 |
| names with a log entry after the function | 8,758 | 1,469 | 1,606 |
| names that mean something else at the end | 21 | 2 | 2 |
| of those, names that would be given back | 3 | 2 | 0 |

- **Most later entries are definitions after a prototype.** They mean the same.
- **What does change:** in `sqlite3.c` 16 are structs that are completed later, 3 are names that are new later (used as
  a member or a local variable), and 2 are `sqlite3_temp_directory`, a tentative definition that gets its place later.
  musl's 2 are such definitions too.
- **A struct's body is stored and parsed only when it's needed.** `complete` stays 0 until then, so `has_lazy` counts
  too.

## 4. Types (`results/types.tsv`, `results/types-corpora.txt`, `results/types-fixtures.txt`)

`scripts/types-census.patch` logs the type after each operand, postfix operator and reduction, in `-O0`'s walk and in
B1's, and compares them by token.

| | `sqlite3.c` | Lua | musl | value fixtures |
| --- | ---: | ---: | ---: | ---: |
| the same type | 178,814 | 58,885 | 100,177 | 584,007 |
| another | 848 | 283 | 1,341 | 4,051 |
| only in B1's walk | 33,069 | 8,596 | 9,723 | 34,066 |
| only in `-O0`'s walk | 144 | 9 | 144 | 159 |

- **Another type** is nearly always another way to write the same one: a local struct gets a new number each time that
  the body is read, a string literal keeps its array type or not, a function is a pointer or its result, a bit-field or
  an `_Atomic` object keeps its mark on the value.
- **Two rules are wrong in `-O0`:** `va_start` has the type `int` instead of `void`, and `c ? s : t` of two operands
  narrower than `int` isn't promoted. Neither changed a result in section 5's cells.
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

`buster-wf-opt -O2` has 76 wrong cells, all with an `_Atomic _Bool`
([#6186](https://github.com/buster14a/buster/issues/6186)). Both drivers refuse 146 cells: `__builtin_ffs`,
`__builtin_parity`, and `op=` on an `_Atomic` object of 80 or 128 bits.

## 6. References (`results/references.tsv`, `units/references/`)

Which uses make each driver check a function that it holds back until something names it. The function has an error
inside, so a check shows as a refusal.

## To run it again

`scripts/build1.sh TREE OUT SOURCE [-IDIR]` builds a driver for the counts, `build-libc.sh` one with a census patch,
whose code needs libc's start. The Python scripts read `WORK`, a directory with `checks/` (the files of `units/`),
`bin/` and `tools/`, and `BUSTER`, a checkout. `names.sh` and `types.sh` take the driver, the frozen corpus
(`fetch-pinned corpus`), Lua's directory and an output directory.

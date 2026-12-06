# #3817 step 2's inventory: the units the tape path leaves, by reason (2026-12-05)

[buster#3817](https://github.com/buster14a/buster/issues/3817) designs the tape path as the only C path. Its step 1
([#3820](https://github.com/buster14a/buster/issues/3820)) landed with #4132 (main `4ac7e36c`): a plain `-c` of one C
file goes to the tape path, then to the full pipeline where the path leaves the unit. Step 2 takes every debug command:
"list 1 to zero and list 3 taken". This record recounts list 1 (every unit a replaced path writes, tape writes) on
current main, so that step 2's issue can give each family its count and be claimed a family at a time.

Everything is buster `main` at `3866c56df05054e3baeeaccda147d3391453923c` (`results/build/main.commit`), a Release
build on the 9700X (CI's staged clang 23.1.4), every compile under the lock (`exclusive.sh`), one hold a step.
Counts only: nothing here is timed. (As musl's hold was taken `exclusive.sh` listed one other busy process, a `git`
six seconds old: `results/census/musl.hold.log`. It changes no count.)

## How

- `scripts/setup.sh` makes two trees at the commit and builds each (a hold each): `main`, and `census`, which is main
  with `scripts/census.patch`. The patch only appends a line to the file `BUSTER_CENSUS_BAIL_TOKENS` names, from the
  path's two bail functions, at the first bail: for the front (`front_bail`), the file and line it was reading and the
  line's text; for the generator (`tape_cc_bail`), the window's tokens from four before its position to one after
  (the one at the position marked `@`, an identifier by its name). It changes nothing else.
- `scripts/gate.sh` runs step 0's gate itself, `tools/ci/correctness.tests`' two rows with `--list`
  (`results/gate/`).
- `scripts/one.sh CORPUS FILE` compiles one unit as the gate does, with `-c FILE -o OBJECT` and the corpus's options:
  `--no-tape -c` (the full pipeline alone), then the default `-c` with `BUSTER_TEST_TAPE_BAILS` (the tape path wrote
  the unit where the log is empty or absent, the exit status is 0 and the object's `.comment` says `buster tape`).
  For a unit of list 1 (the full pipeline compiles it silently, exit 0 and no output, and the tape path leaves it) the
  census build compiles it once more for the place of its first bail. `scripts/census.sh` runs it over a corpus's
  list, eight at a time, in one hold (`results/census/CORPUS.tsv`, a line a unit; `CORPUS.hold.log`).
- The corpora and their options:
  - `tests`: every `.c` file under buster's `tests/` (5,227), and `cts`: c-testsuite's 220 `single-exec` programs at
    `5c7275656d751de0e68b2d340a95b5681858ed07`, both with the gate's options: the frozen corpus's pinned predefines
    and headers (`preprocessor-391e729af658`), so that the counts are every host's.
  - `sqlite`, `lua`, `musl`: the inputs and options of #3820's switch record
    (`tape-switch-g1-3820-2026-12-05`): the frozen corpus's `sqlite3.c` and musl's 1,355 units, Lua 5.4.8's 33 units.
  - `self`: the compiler's own units, the self-host bootstrap's (`tools/ci/selfhost.c`): `build.sh print-sources`
    and `print-compile-flags --config Release` without debug information, less `-O3`, `-Wall` and `-Werror` as the
    bootstrap drops them, with `--lanes 1` as it adds (`scripts/self.sh`). The bootstrap also sets
    `SOURCE_DATE_EPOCH`, which alone sends a unit to the full pipeline; the census leaves it unset, to see what the
    path does with each unit.
- `scripts/families.awk` sorts the reasons into families (#3817's names, and groups of the rest);
  `scripts/tables.sh` makes `results/summary.txt`, `results/list1-by-unit.tsv` and `results/list1-by-family.tsv`.
  `scripts/types.sh` greps the types family's units for the type keywords they spell (`results/types.tsv`).
- `scripts/g.sh` (list 3's `-g`, run after the rest): every unit a corpus's census says the tape path writes, compiled
  once more with `-c -g --tape` and `BUSTER_TEST_TAPE_BAILS` (`scripts/g-one.sh`), a hold a corpus (`results/g/`).

## Step 0's gate on this commit

`results/gate/`: `tests/`, 5,227 files, the tape path writes 513, all with the full pipeline's silent output, 0
differ; c-testsuite, 220, 198 written, 0 differ. Both are the pins in `tools/ci/correctness.tests`.

## The units

| corpus | units | the full pipeline: silent | prints, exit 0 | exits nonzero | the tape path writes | list 1: silent, left |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `tests/` | 5,227 | 1,617 | 980 | 2,630 | 513 | **1,104** |
| c-testsuite | 220 | 205 | 15 | 0 | 198 | **7** |
| `sqlite3.c` | 1 | 1 | 0 | 0 | 1 | 0 |
| Lua 5.4.8 | 33 | 33 | 0 | 0 | 33 | 0 |
| musl | 1,355 | 1,103 | 252 | 0 | 1,064 | **39** |
| the compiler's own units (`self`) | 45 | 45 | 0 | 0 | 1 | **44** |

- In every corpus the tape path writes no unit the full pipeline prints for or rejects, and the default `-c` prints
  the same bytes and exits as `--no-tape -c` for every unit (step 1's detection).
- The census build gives the same first reason as main for every unit of list 1 but two (`tests/`'s
  `program-aliases/alias-functions.c` and `alias-objects.c`), which leave at the object's end, in `c_tape_elf.c`,
  whose reasons the patch does not hook.
- #3817's counts were taken before step 0 with the container's headers and no options (1,054 of `tests/`'s 1,545
  silent units, 7 of c-testsuite's, 164 of musl's 1,355). `tests/` has grown to 5,227 files, and the gate's options
  are the frozen corpus's, so its counts here are not those counts minus step 1's work. musl's are comparable: 164 then,
  39 now.
- musl's 252 printing units are list 2's (what a command prints), not list 1's: the full pipeline reports for them
  (236 of the tape path's leaves at #3820's switch were `-Wparentheses`' family).

## `-g` (list 3)

`results/g/`: the tape path writes with `-g --tape` every unit it writes without `-g`: `tests/` 513, c-testsuite 198,
`sqlite3.c` 1, Lua 33, musl 1,064, the compiler's own 1; 1,810 of 1,810, each exiting 0, printing nothing, its object
with a `.debug_info` section. Without `--tape`, the driver's gate sends every `-g` command to the full pipeline
(`(!source_rows || tape_asked)` in `tape_eligible`). Nothing here is timed: `-g`'s switch still needs G1.

## List 1 by family

`results/list1-by-family.tsv` has each family's reasons; `results/list1-by-unit.tsv` each unit.

| family | `tests/` | c-testsuite | musl | self | what it is |
| --- | ---: | ---: | ---: | ---: | --- |
| constants in types, VLAs | 182 | 3 | 8 | 0 | a local's name as an array's size (57 of `tests/`' 69 "a name that isn't a constant inside a type's constant", all 8 of musl's), a builtin, a subscript, `_Generic` or `sizeof` inside a type's constant, a compound literal in a constant, a static initializer naming a const object |
| attributes | 190 | 0 | 0 | 0 | unknown attributes (169): `cleanup` 37, `overloadable` 35, `musttail` 21, `naked` 10, `ext_vector_type` 9, `swiftcall` 9, `address_space` 6, `weakref` 5, `swiftasynccall` 4, a tail of ones; and `target("default")`, `section` on an object, a typedef's alignment, `alias` of what the unit doesn't define |
| builtins | 183 | 0 | 0 | 25 | a builtin's name the path has not bound (179 "a name that isn't declared"): 108 names at the bail, a long tail (`__builtin_longjmp` 10, `__builtin_verbose_trap` 6, `__builtin_align_up`, `__builtin_clear_padding`, `__builtin_memset`, `__builtin_sqrt` 5 each ...): other `__builtin_*` 93, library builtins 37, `__builtin_ia32_*` 17, atomics 11 |
| types | 98 | 1 | 3 | 0 | objects, parameters, results and values of a type the path doesn't lay out, pass or compute with: by the keywords their files spell, `_Atomic` 34, `__int128` 19, `_Complex` 18, `_BitInt` 18, `_Float16` 10, `__float128` 10, none of them 21 (`results/types.tsv`) |
| inline assembly | 80 | 0 | 19 | 19 | templates the path's table doesn't have (musl: x87 math, `sqrt`, `lrint`, `fabs`, `ioperm`, `iopl`, `__unmapself`), `asm` without `(`, operands it doesn't take, file-scope `asm` |
| pragmas | 72 | 0 | 5 | 0 | `weak` 26, `STDC FENV_ACCESS` 19 (musl's 5), `clang fp` 8, `clang loop` 6, one each of `GCC poison`, `GCC unroll`, `GCC visibility`, `redefine_extname`, `clang assume_nonnull`, ... |
| `typeof`, `__auto_type` | 72 | 0 | 0 | 0 | `typeof` of anything but a declared name 49, `__auto_type` 23 |
| `_Generic`, statement expressions | 45 | 1 | 0 | 0 | `_Generic` and a builtin's keyword where an expression is read 31, a statement expression with a loop, `switch`, jump or label 12 |
| the front | 37 | 1 | 3 | 0 | numbers and literals it doesn't take 18, wide strings (musl's 3), line markers and `#ident` 8, UCNs, raw strings, macros |
| transparent unions | 36 | 0 | 0 | 0 | `transparent_union` on a union's definition 30, a member that isn't a pointer 6 |
| identifier lists | 16 | 0 | 0 | 0 | a parameter without a type |
| checks wider than the full pipeline's | 13 | 1 | 1 | 0 | step 1's checks that fire where clang is silent (`-Wliteral-conversion`, `-Wparentheses` in musl's `glob.c`, ...) |
| vectors | 4 | 0 | 0 | 0 | vector parameters, element types and operators the path doesn't make |
| declarations and expressions, the rest | 76 | 0 | 0 | 0 | a long tail: specifiers that don't combine, records defined in a type name, case ranges, casts to non-scalars, ... |
| **all** | **1,104** | **7** | **39** | **44** | |

## The compiler's own units

`results/census/self.tsv`, with the bootstrap's flags as above (`results/lists/self.flags`): of the 45 units the tape
path writes one (`c_check_target_feature_emission_test.c`). The first reasons of the other 44:

- 25 a builtin it has not bound: the AVX-512 intrinsics' builtins of clang's `immintrin.h`
  (`__builtin_ia32_cmpb512_mask` in `main.c`, the ten `main_unit_*.c` and `c_files_benchmark.c`,
  `__builtin_ia32_pternlogd512_mask`, `__builtin_ia32_extract128i256` in `c_tape.c` and `c_tape_g.c`,
  `__builtin_ia32_alignd512`) and `__builtin_bit_cast`.
- 19 inline assembly it doesn't know, all in the `*_benchmark.c` units: by the census's tokens, an `__asm__` with an
  output operand at a block's start (`{ __asm__ ( <string> : <string>`), the shape of the compiler's own optimization
  barriers (`__asm__("" : "+v"(x))`, `"+r"`, `"+m"`).

These are first reasons only: what the units need past them is not counted here. The bootstrap itself also sets
`SOURCE_DATE_EPOCH`, which the driver's gate sends to the full pipeline before the path is tried.

## Files

- `scripts/`: `common.sh`, `setup.sh`, `gate.sh`, `one.sh`, `census.sh`, `self.sh`, `run.sh` (setup, gate, census of
  `tests cts sqlite lua musl`; `self.sh` after it), `census.patch`, `count.sh`, `families.awk`, `tables.sh`, `types.sh`,
  `g.sh` and `g-one.sh` (`-g`, after the census).
- `results/run.log`, `results/self.log`: the two runs' logs. `results/build/`: the commits, the builds' logs, the
  patch's diffstat. `results/lists/`: `self`'s sources and flags. `results/gate/`: the two rows' logs and lists.
  `results/census/`: a `.tsv` a corpus and its hold's log. `results/g/` the same for `-g` (a line: the file, written
  (1/0), reason, status, bytes printed, `.debug_info` (1/0)), `results/lists/g/` its lists, `results/g.log` its run's log. `results/summary.txt`, `results/list1-by-family.tsv`,
  `results/list1-by-unit.tsv`, `results/types.tsv`.
- A line of `results/census/CORPUS.tsv`: the file; the full pipeline's exit status, bytes printed, warning and error
  lines; whether the tape path wrote it (1/0), its first reason, the default run's status and bytes, whether the two
  runs printed the same bytes; for list 1, the census build's reason, which bail function (`front` or `cc`), and the
  place (`file:line|text`, or the tokens).

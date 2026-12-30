# GCC's torture suite on `main`, 2026-12-28 (buster#5637)

The 1,680 programs of GCC 13.2.0's `gcc.c-torture/execute` and `ieee`, with `gcc-torture run` of the repository
([its guide](https://github.com/buster14a/buster/blob/main/docs/commands/gcc-torture.md)), on buster `main` at `02fd8c2d1`. That's after
[buster#6661](https://github.com/buster14a/buster/pull/6661), which fixed the suite's wrong code in calls without a prototype, `va_arg` and
`typeof`. A cloud container ran it (clang 23.1.4, gcc 13.3.0). Every number is a count and nothing here is a timing.

| compiler | pass as written | pass once patched | fail | refused as written |
| --- | ---: | ---: | ---: | ---: |
| `buster-cc` | 900 | 1,561 | 13 | 766 |
| `buster-opt -O2` | 898 | 1,539 | 20 | 761 |
| clang `-O0` | 1,610 | 1,619 | 16 | 53 |
| gcc `-O0` | 1,679 | 1,679 | 0 | 0 |

On 2026-12-22, 546 passed as written and 75 failed. Most of what is refused as written needs a prototype or an `int` written out, which is no
C17.

## What still fails

| programs | drivers | why |
| --- | --- | --- |
| `scal-to-vec1`, `2`, `3` | both | wrong code: `vector_size` in front of the type of a block's variable is lost ([buster#5573](https://github.com/buster14a/buster/issues/5573)); with buster#6656 they are right |
| `bitfld-3`, `bitfld-5`, `pr32244-1`, `pr34971` | both | no defect: clang fails too. gcc computes with bit-fields of more than 32 bits in their own width, 40 bits for `:40` |
| `20031003-1` | both | no defect: clang fails too. It converts 2147483648.0f to `int`, which is undefined |
| `20230630-2`, `20230630-4` | both | gcc only: they reverse a structure's bytes with `scalar_storage_order`, which clang ignores as well |
| `20021127-1` | both | no defect: it defines `llabs` itself and wants calls of it folded. C17 7.1.3 reserves the name |
| `medce-1`, `pr34099-2` | `buster-cc` | no defect: `medce-1` calls a function that nothing defines where only an optimizer sees that it isn't reached, and clang `-O0` fails too. `pr34099-2` reads variables that have no value |
| `20020720-1`, `20041114-1`, `compare-3`, `pure-1`, `shiftopt-1` | `buster-opt` | missed optimizations: calls of `link_error` that have to disappear when `__OPTIMIZE__` is defined, as they do with clang and gcc at `-O2` |
| `printf-chk-1`, `fprintf-chk-1`, `vprintf-chk-1`, `vfprintf-chk-1` | `buster-opt` | no defect: they want `__printf_chk` replaced by `puts` and the like. clang `-O2` fails all four, gcc `-O2` the last |

So one defect of the suite's is left that compiles to wrong code, and it has an owner.

With the changes for [buster#5564](https://github.com/buster14a/buster/issues/5564) that wait for review (operands, calls and conversions, modifiable
lvalues, bounds, members and designators; `ef3d7f9f4`) every program but one ends the same. `20001111-1` stores an `int` in a pointer, which is
refused then, as clang does without `-Wno-error=int-conversion`.

## 2026-12-30

The same run with the merged changes of the two days and those that wait for review: conversions, calls and switches (buster#6712), modifiable lvalues (#6496), missing operands
and null pointer constants (#6907), at `e09f2cae7` on the branch `claude/exciting-noether-fb7z4k-wip`.

| compiler | pass as written | pass once patched | fail | refused as written |
| --- | ---: | ---: | ---: | ---: |
| `buster-cc` | 904 | 1,567 | 13 | 762 |
| `buster-opt -O2` | 900 | 1,544 | 20 | 759 |

The programs that fail when run are those of the table above, each for the reason given there. No program is worse than on 2026-12-28. Better are `20070614-1`, `alias-1`,
`builtin-types-compatible-p`, `pr19449`, `pr79043` and `20001111-1` in both drivers and `pr92904` in `buster-cc`: with `-Wno-error=int-conversion` and `-Wno-error=incompatible-pointer-types`,
which buster#6712 adds, the drivers compile what clang does with them.

113 programs pass in neither form with `buster-cc`: 29 need a builtin that isn't supported, 21 have nested functions, 15 an implicit `int` that the harness doesn't write out, 14 an unknown option,
7 a constant that is none in C17, 7 complex integers. None of them compiles to something else than a message.

## 2026-12-30, later: `main` at `ef7f31cd4`

With buster#6712 (conversions, switches), #6656 (vectors) and #6983 (the types' walk) on `main`.

| compiler | pass as written | pass once patched | fail | refused as written |
| --- | ---: | ---: | ---: | ---: |
| `buster-cc` | 907 | 1,570 | 10 | 762 |
| `buster-opt -O2` | 903 | 1,547 | 17 | 759 |

**No program compiles to wrong code any more.** `scal-to-vec1`, `2` and `3`, the last ones, are right since buster#6656. The ten and seventeen that fail when run are the others of the
table above: no defects, things that only gcc has, and missed optimizations.

With what waits for review or for its predecessor on top (buster#7000, #6998, the arguments of direct calls of #6492 and the associations of a `_Generic` of #6489, joined), each of the 1,680
programs has the same result in both drivers.

What is still refused in both forms by `buster-cc`: 15 programs with nested functions, 15 with an implicit `int` that the harness doesn't write out, 14 with an unknown option, 32 that need a
builtin that isn't supported, 7 with a constant that is none in C17, 7 with complex integers. Each has a message.

## Files

- `results-main.tsv.xz`: a row for each program and compiler, as the guide describes them, with the container's paths removed.
- `summary-main.md`: the harness's own summary.
- `results-2026-12-30.tsv.xz`, `summary-2026-12-30.md`: the same of the later run.
- `results-main-ef7f31cd4.tsv.xz`, `results-joined-2026-12-30.tsv.xz` and their summaries: the two last runs.

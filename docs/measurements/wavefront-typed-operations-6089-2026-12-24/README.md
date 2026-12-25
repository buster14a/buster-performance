# Typed operations, the first group: binary operators and conversions

For [buster#6089](https://github.com/buster14a/buster/issues/6089), part of [#5520](https://github.com/buster14a/buster/issues/5520):
[#6442](https://github.com/buster14a/buster/pull/6442) at `6878d612e` over `main` at `6699acfa1`. One rule in the shared text, `wf_arith`, says what an operator means for two C types, and
both drivers ask it. The optimizer's side is a new file with convert, binary, step and distance, which take no type of C.

## Compile time

`wf_bench --sweep` on the Ryzen 7 9700X, eight placements:

| `buster-wf-cc` | `sqlite3.c` | `shell.c` | Lua, 33 files | `raddbg_main.c` |
| --- | ---: | ---: | ---: | ---: |
| mean | 1.0014 | 1.0018 | 1.0013 | 1.0010 |
| slowest placement | 1.0076 | 1.0062 | 1.0059 | 1.0024 |

| `buster-wf-opt -O2` | `sqlite3.c` | Lua, 33 files | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: |
| mean | 0.9981 | 0.9951 | 0.9991 | 0.9990 |
| slowest placement | 0.9996 | 0.9988 | 1.0032 | 1.0037 |

`buster-wf-cc`'s head was `7bbdc0b8a`. Its object file is byte for byte the one of `6878d612e`, which changes B1 only. `cc/` and `opt/` have the tables, manifests and logs. The samples were
`raw.tar.xz`, see `ARCHIVED.tsv`. While the sweeps ran, `main` changed 185 functions of the wavefront compiler, and none of the 46 that #6442 changes (`scripts/fnsof.py`).

An earlier version of the change, user cycles and instructions of `buster-wf-opt -O2`, medians of 14 rounds at each of eight placements in one hold (`scripts/cnt8.sh`, `scripts/sum8.py`,
`counters.txt`, `counters-summary.txt`):

| | cycles | slowest placement | instructions | mispredicts |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 0.9986 | 1.0060 | 1.0013 | 0.9962 |
| Lua, 33 files | 0.9960 | 1.0027 | 0.9984 | 0.9951 |
| `radbin_main.c` | 0.9986 | 1.0067 | 1.0001 | 0.9967 |
| `lnk.c` | 0.9986 | 1.0028 | 1.0000 | 0.9969 |

## Wrong programs

`scripts/errmat.py` makes 53,449 units: 43 operands with each operator, in each place, and with each conversion. `scripts/drift.py` lets clang judge them and compares two drivers.
`scripts/why.py` sorts what is still accepted by the check it needs. `verdicts.txt` has both tables.

| | `main` at `79a35d3d8` | #6442 at `ca3a989ec` |
| --- | ---: | ---: |
| accepted by `buster-wf-cc` though clang refuses them | 18,540 | 7,133 |
| units on which the two drivers differ, in verdict or message | 4, before #6425 | 0 |

No unit is refused that clang takes and `main` accepts. The 134 that clang takes and both refuse are the same as on `main`: GNU's `?:` with a scalar and a vector, `asm` operands, atomics
wider than 64 bits, and forms that clang only warns about.

Earlier bases read 18,717 and 7,422, and then 18,519 and 7,112: `main` learned some of these errors in the meantime, and lost 21 with #6425, `0 && s` with a struct or a vector `s`.

## Values and planted faults

`wf_sema`'s matrices `into` and `convert` got 252 cells more, 23,080 in all. No cell is wrong that is right on `main`, and no wrong one has another answer, but for `x.a++` with
`unsigned a : 3`, which #6442 corrects in `buster-wf-opt`.

`scripts/plant.py` builds a driver for each of 14 planted faults, and `scripts/faults.sh` runs the 268 cells of the new places through them (`scripts/semacells.py`). `planted-faults.txt` has how
many catch each. All but one are caught there. The one that is left, a function's address in 32 bits, only shows above 4 GB. `function_name_sum.c` catches it, linked with `-pie`.

`scripts/verfuzz3.py` changes tokens in valid files: 4 runs of 40 to 60 seconds, 188,823 units. All that differs from `main` are new errors that clang has too, the words of errors, and one function
of `bool_conversion.c`, whose object #6442 lists.

## Together with T1

A trial merge with [#6409](https://github.com/buster14a/buster/pull/6409) at `08d775f3c` has three conflicts. After it, `wf_sema` has no new failure, and the objects of SQLite, Lua, 1,309 files of
musl, the RAD Debugger's five programs and 2,196 units through `buster-wf-cc` are T1's. One line has to change that git doesn't show: a pointer's step of 0 is an empty struct's in T1, and
`wf_b1_emit_step` makes it 1.

## Size

The compiler gets 261 lines shorter. B1's hot code shrinks from 25,176 to 23,368 bytes. Its limit is 24,576. In `wf_cc.o` only cold code grows, by 1,440 bytes.

`function-step/` is the test for [#6169](https://github.com/buster14a/buster/issues/6169) that #6409 took.

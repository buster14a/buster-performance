# #4248's third slice: the tape path's gates, G2 and G1

[buster#4248](https://github.com/buster14a/buster/issues/4248)'s third slice, in
[buster#4469](https://github.com/buster14a/buster/pull/4469): `#pragma pack(2|4|8|16)`, `clang fp eval_method`,
`__builtin_constant_p` under `FENV_ACCESS` or strict exceptions, `#pragma weak` aliases their clones declare and aliases
of an alias attribute's target. The slice's commits are `566c99a8`, `eff58f68`, `24631c98`, `8ab9e9d6` and `1fd4ce60`;
the branch merged main `6f306817` at `5e89edee`, and its head is `1fd4ce60`.

## Units (local, a 4-CPU container)

`scripts/gates.sh` ran step 0's rows (the differential and `-S`) with the frozen corpus's options by main's build
(`6f306817`) and the branch head's, both Develop builds; the logs are under `local/`.

| | `tests/` written | differ | `--tape-pipe` the same | c-testsuite | `-S` holds (tests / c-testsuite / `-g --tape` / musl `src/` / SQLite) |
|---|---|---|---|---|---|
| main `6f306817` | 627 | 0 | 627/627 | 198 | 626 / 198 / 198 / 1,141 / 1 |
| head `1fd4ce60` | 651 | 0 | 651/651 | 198 | 650 / 198 / 198 / 1,153 / 1 |

`local/census-77-units.tsv` is `scripts/one.sh` over the inventory's 77 pragma units (`local/census-units.txt`) by the
head's build: each unit, the full pipeline's exit status and output bytes, whether the tape path wrote it, and the
reason it left. 37 are written; the other 40 read every pragma and leave for reasons the PR lists by the family each
belongs to.

## G2: sqlite3.c's plain `-c`, instructions

On benchpress (Ryzen 7 9700X, kernel 6.18.50-2-lts, perf 7.2.9), each script builds its trees with `./build.sh --config
Release` (one lock hold a build), then measures them in one hold (`exclusive.sh`, `timeout -k 5` inside): a warm-up
compile by each build, then 21 rounds of `taskset -c 2 perf stat -x, -e instructions:u,cycles:u,cycles:k,task-clock --
COMPILER -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE
$SQLITE/sqlite3.c`, the builds' order rotated each round. Every compile exited 0, every build wrote the same object
(`objects.txt`, `buster tape`), and `SOURCE_DATE_EPOCH` was unset. `scripts/stats.py`, run from this directory, prints
the medians and the round-by-round (paired) differences below.

| hold | against | its median | the branch | its median | paired median |
|---|---|---:|---|---:|---:|
| `g2-eval` (`scripts/g2-eval.sh`) | `a38327ad` (the second slice, merged with main `f66a3e91`) | 165,997,896 | `eff58f68` (pack, `eval_method`) | 165,988,610 | −9,286 |
| `g2-cw` (`scripts/g2-cw.sh`) | `eff58f68` | 165,989,090 | `8ab9e9d6` (`__builtin_constant_p`, the weak clones) | 165,988,972 | −129 |
| `g2-cw` | main `6f306817` | 166,063,193 | `b98572cc` (the branch merged with it, pins) | 165,989,156 | −74,039 |
| `g2-final` (`scripts/g2-final.sh`) | `b98572cc` | 165,989,087 | `1fd4ce60` (alias attribute targets) | 165,990,172 | +1,089 |
| **`g2-final`** | **main `6f306817`** | 166,063,139 | **`1fd4ce60`, the head** | 165,990,172 | **−72,970** |

The holds also measured main `f66a3e91` (`base`): against it `a38327ad` read −64,599 (the first record's −64,578) and
`eff58f68` −73,870 and −73,856. A build's 21 readings lie within 1,100 instructions of their median but for one round of
the merged build in each of its holds (3,164 and 3,320 above it); the paired ranges are in `stats.py`'s output.
Cycles:u, paired medians: the head against main −0.23%, task-clock −0.07%.

Where no such pragma is, the third slice adds a test of the evaluation method at each binary operator and of a record's
packing cap at each member (`eff58f68`), and the count fell all the same. `24631c98`'s and `8ab9e9d6`'s code runs
behind tests the path already made (the floating-point environment's state, a `#pragma weak`). `1fd4ce60` changes only
`tape_cc_weak_end`, which runs for a unit with a `#pragma weak`: the two binaries' functions differ in size only there
(+72 bytes in each of its three copies) and in the test runner, and `tape_cc_expr`'s code is the same instruction for
instruction (3,043, 47 of them `nop`s), 224 to 384 bytes further on.

Where the +1,089 comes from. `scripts/g2-shift.sh` linked the merged branch's own objects again with padding before
`c_tape.c`'s code (`build.sh shifts`): 16, 64, 144, 224 and 304 bytes in one hold (`g2-shift`), 384 and 768 in another
(`g2-shift-2`), with merged and final in both (`bins.txt` has each build's `tape_cc_expr` addresses). Shift 224 puts
`c_tape.c`'s `tape_cc_expr` where final has it, and shift 384 moves everything after `.text` (`.tdata`, `.data`, `.got`)
by final's 384 bytes. Round by round against merged:

| hold | final | shift 16 | 64 | 144 | 224 | 304 | 384 | 768 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `g2-shift` | +1,064 | +4 | +17 | +26 | +27 | +27 | | |
| `g2-shift-2` | +1,077 | | | | | | +15 | +6 |

So neither the placement of the unit's code as a whole nor that of the data after `.text` moves the count.

`scripts/g2-parts.sh` built the commit's two source files as variants in final's tree (one lock hold a build;
`c_tape.c`'s unit compiles both) and measured them in one hold (`g2-parts`), against merged, round by round:

| build | what differs from merged | paired median | range |
|---|---|---:|---:|
| `testonly`: final with merged's `c_tape_cc.c` | `c_tape_test.c`'s new test | +1,122 | +301..+1,164 |
| `cconly`: final with merged's `c_tape_test.c` | `tape_cc_weak_end` | +5 | −36..+32 |
| final | both | +1,061 | +1,026..+1,155 |
| `rebuilt`: final's tree restored and built again | both (final's sha256, `1f598159…`) | +1,116 | +1,082..+1,153 |

The test file accounts for it. Its code never runs in a plain `-c` and no function of the path changed size, but it
lives in `c_tape.c`'s unit and changes the unit's layout: its `.rodata` (among the tape path's tables that sqlite3.c's
compile reads, `tape_binary_rules` moved 192 bytes; `tape_cc_expr.operator_nexts`, `front_normal_table`,
`front_directive_names` and the token tables stayed where they were), and its code after the test runner (at `0x4b8a960`
in both, before the path's functions), which grew 144 bytes, against its code before it. Final and `rebuilt`, the same
bytes in two copies, read 55 apart in one hold: that is the resolution of these comparisons.

## G1's code half

`scripts/g1-cw.sh` compiled, in one hold on benchpress (identity, not a timing), every unit of the musl workload's list
(compiler-comparison-2026-11-30's 1,355 units and mallocng's, 1,361 objects), Lua 5.4.8's 34 `src/*.c` (`-std=gnu99
-O2 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`) and SQLite's `sqlite3.c` and `shell.c` by main `6f306817` and the head
`1fd4ce60`, and compared the objects byte for byte (`g1/summary.txt`):

| | objects | the same bytes | differ |
|---|---:|---:|---|
| musl | 1,361 | 1,356 | 5: `math/fmaf.c`, `math/x86_64/fmaf.c`, `nearbyint.c`, `nearbyintf.c`, `nearbyintl.c` |
| Lua | 34 | 34 | |
| SQLite | 2 | 2 | |

The 5 are the `#pragma STDC FENV_ACCESS ON` units the path now takes. Each is the same bytes, main's and the head's, as
the first record's (`tape-pragmas-g2-4248-2026-12-08/musl-g1`, sha256 `a511562f…`, `b3ee57b2…`, `9e2b7843…`,
`2515cf19…`, `4f98b65f…` for the head), so its result holds: the musl workload links none of them, and its executables
by both builds are the same bytes. There is no code change to time.

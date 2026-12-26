# Conditions that branch at once

For [buster#6075](https://github.com/buster14a/buster/issues/6075), 26 December 2026. A `?:`, `&&` or `||` in parentheses made a number, 1 or 0, that the branch behind it
tested again. Now each side branches where it is. This replaces step 2 of [buster#5620](https://github.com/buster14a/buster/issues/5620).

Compared: `T` is `main` at `9ef886cfb`. `P` adds [the finished change of `codex/wf-pred-20261226`](../wavefront-opt-6075-predicate-values-2026-12-26), which uses a
comparison directly that was made into an `int` and is tested right away (`91af11429`). `Q` also takes such joins back.

**Two commits stand for `Q`.** The programs that were timed come from `27a937057`. The compile time, the gates, the faults and the last random programs are of the final code, `c716debfa`.
It writes the same objects bit for bit for all timed programs and for SQLite's shell and `raddbg`, 40 in all. The commits behind it change documents only.

## Run time

Ryzen 7 9700X, CPU 2, under the lock, in four holds ([hold-v.sh](scripts/hold-v.sh)). Twelve builds of each kind, four runs each, arms in rotating order. All
2,304 runs ended with 0. The outputs of the scripts and of speedtest1 are the same in all arms, and so are the files that `radlink` and `radbin` write ([runs.py](scripts/runs.py)).

"Seeded" builds differ in placement and in the number of stores ([vary.py](scripts/vary.py)), as described in
[the design](https://github.com/buster14a/buster/blob/main/docs/wavefront-registers.md#timing-generated-code-on-zen-5). [Samples](raw/seeded.txt).

| User cycles, 12 seeds | Today, M | `P`: comparisons used directly | `Q`: also joins taken back |
| --- | ---: | ---: | ---: |
| arithmetic | 215 | -3.0 ±0.4 | -7.8 ±0.4 |
| calls | 125 | -1.5 ±0.9 | -1.5 ±1.1 |
| closures | 382 | -3.3 ±0.8 | -3.3 ±0.4 |
| strings | 252 | +0.2 ±0.5 | -1.0 ±0.5 |
| tables | 298 | -1.7 ±0.4 | -2.6 ±0.3 |
| **Lua, all five** | 1272 | -2.0 ±0.3 | -3.3 ±0.2 |
| **speedtest1** | 1498 | +0.2 ±0.2 | -0.4 ±0.1 |
| `radbin` | 225 | +0.0 ±0.3 | -0.7 ±0.2 |
| `radlink` | 2348 | -0.3 ±0.3 | -0.3 ±0.2 |

"Plain" builds differ only in placement. [Samples](raw/plain.txt).

| User cycles, 12 seeds | Today, M | `P`: comparisons used directly | `Q`: also joins taken back |
| --- | ---: | ---: | ---: |
| arithmetic | 216 | -3.4 ±0.6 | -9.3 ±0.4 |
| calls | 127 | -6.0 ±1.2 | -6.9 ±1.1 |
| closures | 376 | -1.7 ±1.1 | -3.4 ±0.6 |
| strings | 250 | +0.2 ±1.0 | +0.3 ±0.9 |
| tables | 294 | -1.4 ±0.2 | -2.8 ±0.2 |
| **Lua, all five** | 1262 | -2.0 ±0.4 | -3.9 ±0.3 |
| **speedtest1** | 1497 | +0.0 ±0.4 | -0.6 ±0.3 |
| `radbin` | 220 | +0.8 ±0.5 | +0.1 ±0.2 |
| `radlink` | 2350 | -0.9 ±0.3 | -1.0 ±0.3 |

Taking joins back, over `P` alone: Lua -1.3% ±0.3 and -1.9% ±0.4, speedtest1 -0.5% ±0.2 and -0.6% ±0.3, `radbin` -0.7% ±0.3 and -0.7% ±0.6, `radlink` +0.1% ±0.3 and 0.0% ±0.3.

Instructions: Lua -2.4% with `P` and -3.8% with `Q`, speedtest1 -0.4% and -0.8%, `radbin` -0.7% and -1.7%, `radlink` -1.0% and -1.6%.

[raw/first](raw/first) has the same comparison of an earlier version on `2949fc9c4`: Lua -4.2% ±0.5 and -4.0% ±0.3 with both changes.

## What changes in the code

| | `T` | `P` | `Q` |
| --- | ---: | ---: | ---: |
| `lvm.c`: instructions | 9,264 | 9,125 | 8,711 |
| `lvm.c`: places that test a constant they have just made ([jj.py](scripts/jj.py)) | 93 | 95 | 8 |
| `luaV_execute`: variables that something may read before any write, of 67 ([early.py](scripts/early.py)) | | 29 | 0 |
| `sqlite3.c`: instructions | 246,724 | 246,046 | 244,664 |

In `sqlite3.c` `Q` leaves 351 such places, `P` 330. The nine of `sqlite3FixTriggerStep` are results of inlined functions: `sqlite3WalkExpr` returns 0 or a call's value,
and its caller tests that. This change doesn't reach them, since the inliner writes such a result to a variable.

[tn.c](scripts/tn.c) is the shape of Lua's number macro in a loop with a call. With `P` both numbers live in memory, `-0x50(%rbp)` and `-0x40(%rbp)`, since they look alive
over the call. With `Q` they're in `xmm0` and `xmm1`.

## Compile time

`wf_bench --sweep` with `buster-wf-opt -O2`, `c716debfa` over its base `9ef886cfb`, in three parts, eight placements, four fresh copies a build, 25 rounds:

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | Mean | Slowest | `main` again | Copies of `main` apart |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 0.9993 | 1.0067 | 0.9988 | 0.9979 | 0.9998 | 0.9992 | 0.9981 | 1.0010 | **1.0001** | 1.0067 | 1.0002 | 0.49% |
| ctest220 | 0.9993 | 1.0118 (first 1.0136) | 0.9908 | 0.9955 | 1.0128 (first 1.0116) | 1.0069 | 1.0002 | 0.9956 | **1.0016** | 1.0128 | 1.0018 | 1.20% |
| musl1336 | 1.0008 | 1.0043 | 0.9972 | 0.9978 | 0.9928 | 0.9991 | 1.0056 | 1.0085 | **1.0008** | 1.0085 | 1.0014 | 1.78% |
| sqlite3 | 0.9952 | 1.0009 | 0.9973 | 0.9931 | 0.9970 | 1.0006 | 0.9977 | 1.0028 | **0.9981** | 1.0028 | 1.0008 | 0.69% |
| shell | 0.9976 | 1.0010 | 0.9955 | 0.9953 | 0.9896 | 0.9978 | 0.9959 | 0.9970 | **0.9962** | 1.0010 | 1.0021 | 1.92% |
| radbin | 0.9950 | 0.9951 | 0.9986 | 0.9942 | 0.9995 | 0.9964 | 1.0027 | 1.0046 | **0.9983** | 1.0046 | 0.9985 | 0.74% |
| raddbg | 1.0017 | 1.0020 | 0.9986 | 0.9996 | 0.9993 | 0.9994 | 0.9995 | 1.0038 | **1.0005** | 1.0038 | 0.9995 | 0.47% |
| lnk | 0.9924 | 1.0000 | 0.9971 | 0.9964 | 0.9993 | 0.9979 | 0.9992 | 1.0035 | **0.9982** | 1.0035 | 1.0000 | 0.58% |

**Two readings of the c-testsuite are over 1.01,** 1.0118 and 1.0128, each timed twice. The other seven corpora are within the limit at every placement.
[Samples, manifests and reports](sweep).

### The c-testsuite

- **Its mean is `main`'s,** 1.0016 against 1.0018 for `main` over itself.
- **Work:** 0.02% and 0.03% more instructions, counted by single steps over 25 of its 220 files in two halves ([many.sh](scripts/many.sh), [sum.py](scripts/sum.py)), against `opt-X`, which differs
  from the final code by one inlined comparison.
- **Placement:** in one hold with four fresh copies ([ps8.sh](scripts/ps8.sh)) `main` alone varies by 1.1% to 1.5% between four placements. The misses of the micro-op cache against `main`
  read -0.7%, +7.7%, -4.5% and +7.3% at these placements, and the cycles -0.8%, +1.5%, -0.2% and +0.7% ([table](raw/compile/f1.table.txt)). The branch misses are the same.

### What the first versions cost, and why

| `sqlite3.c`, over the finished branch alone | Cycles |
| --- | ---: |
| `e5cff2b64`, the first version | +0.70% |
| With one comparison instead of a search | +0.38% |
| With nothing new on the common paths | +0.01% |

([c1](raw/compile/c1.table.txt) and [c2](raw/compile/c2.table.txt), four placements each.) The first version's sweep read 1.0053 for `sqlite3.c` on average and 1.0150 at the slowest placement of the
c-testsuite. The second's, `27a937057`, had `sqlite3.c` at 1.0006 but the c-testsuite at 1.0062 and 1.0237 ([report](sweep/missed/27a937057-part1.txt)). It ran hardly more instructions, but the start of an `if`
had grown by 262 bytes, the end of a block by 101, and 3.5 KB of rare functions lay between B1's warm ones. In the final code these are +88 and -155 bytes, and the rare ones lie with the other cold code.

## Checks

- **`wf_gates` in full** on `c716debfa`: `build`, `opt`, `san`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `skip`, `objcheck`, `cxx`, `calls`, `msan`, `equiv`, `tsan`, `csmith`, `number` and `gen`.
- **The family `tested_joins`** in `wf_opt_b1_test`: 23 functions with the order of their side effects from clang and gcc, the joins and branches that may be left, worked out by hand, no variable alive
  before a write, and no block that nothing leads to but that leads somewhere. Without the change it fails.
- **Random conditions** ([conds.py](scripts/conds.py)): nested ones with side effects, assignments to locals, to a global, a volatile, a bit-field and array elements and through a pointer, statement expressions, jumps out, calls
  that don't return and long chains. 24,600 functions at `-O2` and 3,600 at `-O0` give clang's answers with the final code, and as many with an earlier version. The first version of the generator only assigned to local variables and missed two mistakes that lost a store.
- **Planted faults** ([faults.py](scripts/faults.py), [result](raw/faults.txt)): 26 of 29 are caught, 22 of them by the family. The other three can't change what a program does: a counter that is too high costs a later step time, a join of two
  equal constants comes out right, and the low half of a value with open edges never equals a join's, since rows always stand between them.
- **Random programs,** at `-O0` to `-O3` against clang: with the final code Csmith's seeds 26001 to 26600, 513 right, and YARPGen's 5601 to 6300, 540 right and 16 refused at known limits. None is wrong. With `27a937057` Csmith's 24801 to 26000, 1,051 right, and YARPGen's 4201 to 5600, 1,089 right and 18 refused at known
  limits. YARPGen's seed 5367 ran out of time at two levels while that run was paused; the same binaries give clang's answer.

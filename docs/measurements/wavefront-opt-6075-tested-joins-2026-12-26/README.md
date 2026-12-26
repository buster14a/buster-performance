# Conditions that branch at once

For [buster#6075](https://github.com/buster14a/buster/issues/6075), 26 December 2026. A `?:`, `&&` or `||` in parentheses made a number, 1 or 0, that the branch behind it
tested again. Now each side branches where it is. This replaces step 2 of [buster#5620](https://github.com/buster14a/buster/issues/5620).

Compared: `T` is `main` at `2949fc9c4`. `P` adds [the finished change of `codex/wf-pred-20261226`](../wavefront-opt-6075-predicate-values-2026-12-26), which uses a
comparison directly that was made into an `int` and is tested right away. `Q` also takes such joins back: `e5cff2b64`.

## Run time

Ryzen 7 9700X, CPU 2, under the lock, in four holds ([hold-v.sh](scripts/hold-v.sh)). Twelve builds of each kind, four runs each, arms in rotating order. All
runs ended with 0. The outputs of the scripts and of speedtest1 are the same in all arms, and so are the files that `radlink` and `radbin` write. The programs were compiled with the version before the last
two fixes, whose 39 objects are bit for bit those of `e5cff2b64`.

"Seeded" builds differ in placement and in the number of stores ([vary.py](scripts/vary.py)), as described in
[the design](https://github.com/buster14a/buster/blob/main/docs/wavefront-registers.md#timing-generated-code-on-zen-5). [Samples](raw/seeded.txt).

| User cycles, 12 seeds | Today, M | `P`: comparisons used directly | `Q`: also joins taken back |
| --- | ---: | ---: | ---: |
| arithmetic | 216 | -3.1 ±0.3 | -8.6 ±0.3 |
| calls | 125 | -1.4 ±0.9 | -1.5 ±0.9 |
| closures | 382 | -3.1 ±0.8 | -3.8 ±0.6 |
| strings | 260 | -2.5 ±2.0 | -3.7 ±1.9 |
| tables | 299 | -1.8 ±0.3 | -2.8 ±0.3 |
| **Lua, all five** | 1281 | -2.6 ±0.6 | -4.2 ±0.5 |
| **speedtest1** | 1498 | +0.3 ±0.1 | -0.5 ±0.2 |
| `radbin` | 225 | -0.3 ±0.3 | -0.3 ±0.2 |
| `radlink` | 2352 | -0.2 ±0.3 | -0.4 ±0.3 |

"Plain" builds differ only in placement. [Samples](raw/plain.txt).

| User cycles, 12 seeds | Today, M | `P`: comparisons used directly | `Q`: also joins taken back |
| --- | ---: | ---: | ---: |
| arithmetic | 217 | -4.1 ±0.7 | -9.5 ±0.7 |
| calls | 127 | -6.5 ±1.1 | -5.8 ±1.5 |
| closures | 375 | -2.2 ±0.9 | -3.9 ±0.6 |
| strings | 250 | +0.1 ±1.0 | +0.4 ±0.9 |
| tables | 293 | -1.3 ±0.3 | -2.8 ±0.2 |
| **Lua, all five** | 1263 | -2.3 ±0.3 | -4.0 ±0.3 |
| **speedtest1** | 1497 | -0.3 ±0.2 | -0.6 ±0.2 |
| `radbin` | 220 | +0.8 ±0.6 | +0.1 ±0.3 |
| `radlink` | 2338 | +0.0 ±0.3 | -1.0 ±0.2 |

Instructions: Lua -2.4% with `P` and -3.8% with `Q`, speedtest1 -0.4% and -0.8%, `radbin` -0.7% and -1.7%, `radlink` -1.0% and -1.6%.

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

Still running: `wf_bench --sweep` with `buster-wf-opt -O2`, `e5cff2b64` over `2949fc9c4`, all eight corpora.

## Checks

Still running: the other gates, planted faults ([faults.py](scripts/faults.py)) and random programs. So far `wf_gates` has passed `build`, `opt`, `san` and `msan`, and 197 programs
of random conditions ([conds.py](scripts/conds.py)), 11,820 functions, give the same as clang.

# Integer remainder by one (buster#5520, step 6)

`buster-opt` folds `x / 1` and leaves `x % 1` as a divide, also after inlining has made the divisor known. radbin's byte reader executes
such a divide 10.8 million times. The change folds both remainders to 0.

**Qualified on December 28 for the exact head `64bedf7b9` of [buster#6611](https://github.com/buster14a/buster/pull/6611).** It passes the 1% cold-compile gate, and radbin runs
1.6% faster at the median of eight placements.

## The exact head

Base `703deb72c`, head `64bedf7b9`, Ryzen 7 9700X. The [plan](exact-head/PLAN.md) was written before timing.

**Cold compile** (`wf_bench --sweep`, `buster-opt`, manifest `7125a261fbb1da3a`): the slowest of 64 cells is **1.0075** (ctest220 at p3696, over all 25 rounds), and the eight corpora average 0.9991 to 1.0006
([report](exact-head/sweep/report.md)). `buster-cc` is byte-identical, so it has no sweep.

**Runtime.** Only `rad.o` and `link.o` change, so SQLite's and Lua's limits hold without a run. radbin's limit is 1.01 at 0, 3 and 6. 25 interleaved pairs, wall-time ratio of the medians, change over base:

| | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | Median |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **radbin** | 0.9712 | 0.9859 | 0.9847 | 0.9831 | 0.9866 | 0.9274 | 0.9867 | 0.9828 | **0.9839** |
| Pairs it lost, of 25 | 0 | 2 | 1 | 0 | 2 | 0 | 2 | 1 | |
| radlink, the control | 0.9750 | | | 0.9949 | | | 0.9880 | | 0.9880 |

radbin executes 1.8% fewer instructions and is faster at every placement. The geometric mean, 0.9759, is flattered by placement 5, where main itself is slow (152.6 ms, not about 143).
radlink executes the same number of instructions with and without the change and still reads 0.5% to 2.5% faster, so code placement alone can move these programs that much,
and part of radbin's gain may be that. The instruction count and the agreement of all eight placements are what the change can claim.

`cd exact-head && python3 read.py` prints this and the cycles from [the samples](exact-head/data). RAD puts its build date into its outputs. A first try stopped there, before any sample: these programs were built a day
after clang's reference. The date in the four objects' data was then set to the reference's, and every timed output matches clang's byte for byte.

## Where this comes from

As for [the computed gotos](../wavefront-computed-goto-6534-2026-12-27/README.md): Codex session `6b30f295-bf1c-83ed-933f-88100ec9d062` wrote and checked it
and lost its machine. The [plan](PLAN.md), [edge cases](code/edges.c) and [reproducer](code/example.c) are from its transcript. The
[patch](code/change.patch) was **written again** from its description. The worker's fixture `integer_one.c` (git blob `7db4a9a2`) is lost.

## Checked again on December 28

- All 284 functions of `rad.o` and all 835 of `link.o` have the same bytes as in the lost session's `unit.rad.0` and `unit.link.0`, relocated fields aside. Of the 61 objects only these two change.
- Divide instructions: radbin 427 to 403, radlink 712 to 710.
- [`edges.c`](code/edges.c) passes with clang, clang's ASan and UBSan, `buster-cc`, and `buster-opt -O2` before and after. Its divides go from 22 to 10.
- `wf_gates` passes in full, with `san`, `msan` and `equiv`, on main at `703deb72c`. Csmith and YARPGen haven't run.
- The new B1 test fails on main at a signed and an unsigned row and passes with the change.

## Reported by the lost session, not checked again

Callgrind on radbin at layout 0: 17,894,435 divides executed became 6,532,265 (-11,362,170), and 2,948,519,062 instructions in the executable became 2,892,228,058
(-56,291,004, 1.91%). `str8_deserial_read_uleb128` went from 787,043,856 to 733,070,856. radlink's two divides never ran on this input.
All 16 changed RAD executables gave clang's outputs.

## What is left

YARPGen hasn't run. Csmith's 160 seeds, `tsan`, `number` and `gen` pass on this head as well.

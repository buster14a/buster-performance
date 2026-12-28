# Computed gotos at their incoming jumps (buster#6534)

`buster-opt` sends every `goto *` of a function to one indirect jump. The change makes each unconditional edge that leads to
a block holding only that jump end in the jump itself. Timed on the Ryzen 7 9700X on December 27, against `5fa706482`.

**Qualified on December 28 for the exact head `f226b1e70` of [buster#6609](https://github.com/buster14a/buster/pull/6609): [the numbers](#the-exact-head).**
It passes the 1% cold-compile gate and every runtime limit, and makes Lua's five scripts 1.05% ± 0.12% faster over 48 random placements. The losses
at single placements below are chance: main has as many. The sections after that one are the recovered December 27 measurements.

## The exact head

Base `703deb72c`, head `f226b1e70`, Ryzen 7 9700X. The [plan](exact-head/PLAN.md) was written before timing.

**Cold compile** (`wf_bench --sweep`, `buster-opt`, manifest `42b53d3f25fa3588`): the slowest of 64 cells is **1.0048**, and the eight corpora average 1.0001 to 1.0013
([report](exact-head/sweep/report.md)). `buster-cc` is byte-identical, so it has no sweep.

**Runtime**, 25 interleaved pairs, wall-time ratio of the medians. Only `lua_lvm.o` changes of the six programs' code. The limit is 1.02 for each script at 0, 3 and 6.

| Lua | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 0.9573 | 0.9540 | 0.9624 | 0.9528 | 0.9538 | 0.9557 | 0.9421 | 0.9567 |
| calls | 0.9778 | 0.9729 | 0.9677 | 0.9648 | 1.0075 | 0.9680 | 1.0130 | 0.9858 |
| closures | 0.9927 | 0.9960 | 1.0165 | **1.0175** | 0.9830 | 0.9927 | 0.9961 | 0.9959 |
| strings | 0.9850 | 1.0122 | 0.9766 | 1.0173 | 1.0304 | 1.0147 | 1.0102 | 0.9762 |
| tables | 1.0021 | 0.9729 | 0.9956 | 0.9718 | 1.0098 | 0.9974 | 0.9972 | 0.9897 |
| **Sum of the five** | 0.9857 | 0.9847 | 0.9893 | 0.9908 | 0.9963 | 0.9897 | 0.9917 | 0.9827 |

**48 random placements** (link order and offset, the same for both sides, 7 pairs each). The sum's ratio is 0.9895 with a standard error of 0.0012, from 0.9750 to 1.0065, and
head is slower at 6 of 48. A placement is slow when it is over 1.03 times its side's own median:

| Lua | Mean ratio | Slow, main | Slow, head | Worst over median, main | head |
| --- | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 0.9582 ± 0.0024 | 3 | 0 | 1.113 | 1.014 |
| calls | 0.9841 ± 0.0025 | 1 | 0 | 1.079 | 1.026 |
| closures | 0.9979 ± 0.0024 | 1 | 4 | 1.041 | 1.062 |
| strings | 0.9955 ± 0.0028 | 3 | 4 | 1.094 | 1.038 |
| tables | 0.9992 ± 0.0019 | 0 | 2 | 1.027 | 1.036 |

8 placements are slow in main and 10 in head, none in both (sign test, p = 0.82), so by the plan's rule they are chance. The gain is in `arithmetic` and `calls`; the other
three don't differ measurably. The five scripts of one placement share it, so the test's 18 cases aren't fully independent.

`cd exact-head && python3 read.py` prints all of this from [the samples](exact-head/data).

> **Correction, December 28:** [`tools/independent.py`](tools/independent.py) read the counter's enabled time as its cycles. It now reads the cycles, and they agree with wall time as
> `pairs.c`, which was right, already showed.

## Where this comes from

Another session (Codex, `6b30f295-bf1c-83ed-933f-88100ec9d062`) planned, wrote and timed the change, and lost its machine before
pushing it. This record was put together on December 28 from that session's exported transcript and from what was still on benchpress.

| Part | State |
| --- | --- |
| [Plan](PLAN.md), [static and dynamic counts](DISPATCH.md), [reader](tools/pairs.c), [control's checker](tools/audit.c), [IR probes](code) | copied from the transcript |
| [Samples](data) and [logs](logs) of the six 9700X turns | copied from benchpress, all six complete; the logs without other sessions' names |
| [Patch](code/change.patch) | **written again** from the transcript's description; the original diff is lost |
| The independent C fixture `dispatch_fixture.c` (git blob `00457f0a`) | lost |

The patch written again stands for the one that was timed: its `buster-opt -O2` gives the same bytes for all 23 functions of `lua_lvm.o`
as the timed `head.lua.0`, relocated fields aside ([same-functions.py](tools/same-functions.py)), and of the six programs' 61 objects it
changes only that one. The base compiler's `wf_opt.o` built here has the lost session's hash, `1699def8…`. The B2 test also ran
the same 27,586 functions over the same 307,217 inputs, with no difference.

## Runtime

25 interleaved pairs for each program and placement, one core, each output compared with clang's. Wall-time ratio of the medians,
head over base. [`pairs.c`](tools/pairs.c) and [`independent.py`](tools/independent.py) agree, and user cycles give the same picture.

The plan's limits apply at placements 0, 3 and 6: 1.01 for SQLite and radbin, 1.02 for each script.

| Program | 0 | 3 | 6 |
| --- | ---: | ---: | ---: |
| SQLite speedtest1 | 1.0011 | 0.9939 | 0.9960 |
| radbin | 0.9956 | 0.9997 | 1.0080 |
| radlink | 1.0083 | 1.0005 | 1.0051 |
| bzip2 | 0.9996 | 0.9979 | 0.9971 |
| zlib | 0.9991 | 1.0003 | 1.0003 |

Only Lua's executables changed. The other rows show the noise.

| Lua, **the compiler's change** | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 0.9778 | 0.9510 | 0.9596 | 0.9476 | 0.9477 | 0.9227 | 0.9524 | 0.9659 |
| calls | 1.0002 | 0.9692 | 0.9870 | 1.0077 | 0.9933 | **1.1060** | 0.9906 | 0.9936 |
| closures | 1.0115 | 0.9908 | **1.0483** | 1.0062 | 0.9666 | 0.9963 | 1.0019 | **1.0570** |
| strings | 0.9858 | **1.0210** | 0.9899 | 0.9872 | 0.9922 | 1.0148 | 1.0057 | **1.0304** |
| tables | 0.9884 | 1.0024 | 0.9738 | 1.0008 | 0.9756 | 0.9797 | 0.9955 | 0.9866 |
| **Sum of the five** | 0.9940 | 0.9908 | 0.9980 | 0.9910 | 0.9734 | 0.9948 | 0.9917 | **1.0139** |

| Lua, **the control**: same jumps, no address moves | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 0.9821 | 0.9693 | 0.9802 | 0.9588 | 0.9565 | 0.9416 | 0.9552 | 0.9772 |
| calls | 0.9901 | 0.9764 | 0.9867 | 0.9972 | 0.9947 | 0.9841 | 0.9878 | 0.9934 |
| closures | 1.0005 | 0.9871 | 1.0058 | 0.9986 | 1.0078 | 0.9870 | 1.0019 | 1.0017 |
| strings | 0.9809 | 1.0122 | 0.9883 | 1.0005 | **1.0234** | 1.0111 | 0.9965 | 0.9913 |
| tables | 0.9884 | **1.0217** | 0.9850 | 1.0018 | 0.9805 | 0.9869 | 1.0001 | 0.9833 |
| **Sum of the five** | 0.9894 | 0.9959 | 0.9912 | 0.9927 | 0.9950 | 0.9839 | 0.9909 | 0.9904 |

- **Dispatch itself saves time.** The control is faster at all eight placements, 0.88% in the geometric mean, and no script loses more than 2.4%.
- **The large losses need the moved code.** The compiler's shorter jumps take 228 bytes out of `luaV_execute`. `calls` at 5 lost all 25 pairs,
  as `closures` did at 2 and 7 and `strings` at 1, 5 and 7. The control has the same jumps and keeps `calls` at 5 at 0.9841 and `closures` at 7 at 1.0017.
- **They are chance,** as the 48 placements above show. Eight couldn't tell.

## Afterwards

- **YARPGen's** seeds 1 to 1,400 found no wrong code on `2e287ab2c`, which has this change and buster#6611.
- **The second step,** reading the address in the jump itself, [brought nothing](jump-through-memory/README.md).

## Reproduce

```sh
clang -O2 tools/pairs.c -o pairs -lm
cat data/goto-A-{0,3,6,more}.tsv | ./pairs head | cmp - data/head.pairs.tsv
cat data/goto-ctrl-{0,4}.tsv | ./pairs ctrl | cmp - data/ctrl.pairs.tsv
cat data/goto-A-{0,3,6,more}.tsv > head.tsv; cat data/goto-ctrl-{0,4}.tsv > ctrl.tsv; python3 tools/independent.py
```

[`checks/goto-A`](checks/goto-A) and [`checks/goto-common`](checks/goto-common) have the hashes of the timed files. The programs' build and the timing harness are those of
[the whole-program comparison](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md). [`layout/jumps.tsv`](layout/jumps.tsv) was counted again from the timed executables.

# Computed gotos at their incoming jumps (buster#6534)

`buster-opt` sends every `goto *` of a function to one indirect jump. The change makes each unconditional edge that leads to
a block holding only that jump end in the jump itself. Timed on the Ryzen 7 9700X on December 27, against `5fa706482`.

**It passes every runtime limit fixed beforehand, and makes Lua's five scripts 0.66% faster over eight placements. At one of the
eight it makes them 1.39% slower, and single scripts lose up to 10.6%. The cold-compile sweep has not run, so the change isn't qualified.**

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
- **Whether that is a cost of the change or chance isn't known.** Eight placements of one layout can't tell. Any change to this function's size may do the same.

## What is left

1. **The 1% cold-compile gate:** `wf_bench --sweep` over eight corpora and eight pads with `BUSTER_SWEEP_DRIVER=buster-opt`. It was built and never sent.
2. **The placement question:** time main and head over a dozen or so shuffled layouts of `lvm.o`, and compare the two spreads. If main moves as much, the change can go in on its mean.
3. **Random programs:** the patch written again passes `wf_gates` in full, with `san`, `msan` and `equiv`, on main at `703deb72c` ([buster#6609](https://github.com/buster14a/buster/pull/6609)).
   Csmith and YARPGen haven't run on it. The lost session passed 160 Csmith seeds and seeds 161 to 1,000 but for 803, which crashes main too (fixed by buster#6602). YARPGen seeds 1 to 1,400 were started and have no recorded result.

## Reproduce

```sh
clang -O2 tools/pairs.c -o pairs -lm
cat data/goto-A-{0,3,6,more}.tsv | ./pairs head | cmp - data/head.pairs.tsv
cat data/goto-ctrl-{0,4}.tsv | ./pairs ctrl | cmp - data/ctrl.pairs.tsv
cat data/goto-A-{0,3,6,more}.tsv > head.tsv; cat data/goto-ctrl-{0,4}.tsv > ctrl.tsv; python3 tools/independent.py
```

[`checks/goto-A`](checks/goto-A) and [`checks/goto-common`](checks/goto-common) have the hashes of the timed files. The programs' build and the timing harness are those of
[the whole-program comparison](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md). [`layout/jumps.tsv`](layout/jumps.tsv) was counted again from the timed executables.

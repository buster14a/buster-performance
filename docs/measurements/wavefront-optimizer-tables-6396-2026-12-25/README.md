# The optimizer's tables that grow (buster#6396, buster#6441), 2026-12-25

`buster-wf-opt` sizes a unit's tables by an estimate. In buster#6441 a full one moves to a larger one, where the function used to get
`-O0`'s code. Units whose tables were large enough keep their objects, so this times what the checks for room cost. All timing is
`wf_bench --sweep` on the Ryzen 7 9700X under its lock. `buster-wf-cc` is the same file in both arms and wasn't timed.

## `final/`: the result

`buster-wf-opt -O2`, head `490ea07e9` over its base `fc66d6516` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1aaf5fe69eac8db9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0024 | 0.9962 | 1.0023 | 0.9994 | 1.0032 | 1.0014 | 0.9980 | 0.9967 | **0.9999** | 1.0032 | 0.9993 | 0.64% |
| shell | 1.0028 | 1.0003 | 1.0046 | 1.0004 | 1.0014 | 1.0032 | 0.9981 | 0.9971 | **1.0010** | 1.0046 | 1.0010 | 0.64% |
| lua33 | 0.9980 | 0.9980 | 1.0029 | 1.0016 | 0.9974 | 0.9964 | 1.0003 | 0.9984 | **0.9991** | 1.0029 | 1.0012 | 0.67% |
| musl1336 | 0.9916 | 0.9921 | 0.9970 | 1.0063 (first 1.0108) | 1.0019 | 0.9958 | 0.9973 | 0.9932 | **0.9969** | 1.0063 | 0.9985 | 1.46% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p1584 | 1.0063 | 1.0061 | 1.13% |

Within the 1% gate: the slowest placement reads 1.0063.

The head's driver is the same file as at buster's `a7f8133d1`. After that, main's buster#6442 was merged into the PR, which left the PR's
own lines in `src` as they were. The sweep wasn't repeated for it.

## `first/` and `second/`: two sweeps that stopped early

Each has the six corpora that it got through at the first placement (pad 0) before the head changed and it was stopped. They are no
verdict: the gate reads eight placements. Ratios to main are of head, head again and main again.

| corpus | `first/`: `5eb756b6a` over `f930b2157` | `second/`: `6e08851c6` over `79a35d3d8` |
| --- | --- | --- |
| sqlite3 | 1.0006, 1.0012, 1.0030 | 1.0161, 1.0165, 1.0017 |
| shell | 1.0015, 1.0039, 1.0007 | 1.0076, 1.0086, 1.0006 |
| lua33 | 1.0009, 1.0065, 0.9987 | 1.0083, 1.0056, 1.0002 |
| musl1336 | 1.0047, 1.0082, 1.0015 | 0.9928, 1.0029, 0.9993 |
| ctest220 | 1.0057, 1.0051, 0.9996 | 0.9970, 1.0019, 0.9964 |
| raddbg | 0.9997, 1.0010, 1.0010 | 1.0033, 1.0041, 0.9983 |

After the first one, the fields that the PR adds to `WfB1ModuleCtx` moved from its front to its end, since at the front they had shifted
the ones that are used most. The second one's 1.0161 for `sqlite3.c` didn't come back: `final/` has 1.0024 at that pad and 1.0032 at
its slowest. Between the two only merges of main changed the driver.

## Memory and objects

In a 4-CPU container with transparent huge pages on `madvise`, `memory.py MAIN HEAD CORPORA` compiled each corpus at `-O2` with the
drivers of main at `9fceb5bb0` and of the PR with it merged in. Every object is the same, byte for byte.

| corpus | units | main, KB | head, KB | page faults |
| --- | ---: | ---: | ---: | --- |
| sqlite3 | 1 | 49,420 | 49,404 | 1,194, 1,195 |
| shell | 1 | 30,716 | 30,636 | 707, 709 |
| Lua's `lapi.c` | 1 | 10,744 | 10,744 | 652, 654 |
| lua33 | 33 | 27,572 | 27,556 | 1,389, 1,395 |
| musl1336 | 1,336 | 23,676 | 23,680 | 1,536, 1,538 |
| ctest220 | 220 | 24,404 | 24,396 | 1,120, 1,123 |
| raddbg | 1 | 156,672 | 156,644 | 4,321, 4,322 |
| radbin | 1 | 58,420 | 58,388 | 1,850, 1,851 |
| lnk | 1 | 58,900 | 58,884 | 2,373, 2,373 |

KB is `ru_maxrss` of one run. The script has the container's paths; it reads RAD's flags from `radflags.sh`.

## Files

`manifest` is each sweep's own: corpora, revisions and the hashes of the drivers and inputs. `ARCHIVED.tsv` says how to get the samples
and logs (`samples.tar.xz`).

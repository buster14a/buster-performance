# `wf_bench --sweep`: its qualification, 2026-12-23

Four sweeps of `wf_bench --sweep` (buster `tools/wavefront/wf_bench_sweep.c`, buster#6238) on the Ryzen 7 9700X under its lock, for the
review that asked for both drivers and corpora of many units. The first three time the merge of buster#6214 over its base. Each directory
has its sweep's `manifest`; `ARCHIVED.tsv` says how to get the samples and logs (`samples.tar.xz`). `final/` ran with the tool of
buster's `7885c7d29`, the others with `a074eddea`'s, whose timing is the same code; every table is `7885c7d29`'s reading of the samples.

## `final/`: `buster-wf-cc`, the default corpora

`buster-wf-cc`, head `62267dc39` over its base `010fbb96b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dfd8c42dbc82e8e6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0032 | 0.9975 | 1.0003 | 1.0019 | 1.0026 | 0.9972 | 1.0005 | 0.9972 | **1.0001** | 1.0032 | 0.9998 | 0.36% |
| shell | 1.0021 | 1.0014 | 0.9957 | 0.9968 | 1.0034 | 1.0000 | 0.9959 | 1.0003 | **0.9994** | 1.0034 | 1.0019 | 0.57% |

Within the 1% gate: the slowest placement reads 1.0034.

Exit 0. One hold of 41.85 s: 41.71 s timing 16 cells, 0.13 s checking the files against the manifest, 0.00 s reading samples.

## `wide/`: `buster-wf-cc`, all eight corpora

`buster-wf-cc`, head `62267dc39` over its base `010fbb96b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `49f19a502b9c8645`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0043 | 0.9971 | 0.9993 | 1.0007 | 1.0014 | 1.0073 | 1.0017 | 0.9923 | **1.0005** | 1.0073 | 1.0007 | 2.11% |
| shell | 1.0011 | 0.9949 | 0.9972 | 0.9997 | 1.0018 | 0.9999 | 0.9984 | 0.9999 | **0.9991** | 1.0018 | 1.0036 | 1.16% |
| lua33 | 1.0069 | 1.0020 | 1.0045 | 0.9996 | 0.9985 | 0.9969 | 0.9970 | 1.0000 | **1.0007** | 1.0069 | 1.0000 | 0.85% |
| musl1336 | 0.9968 | 0.9942 | 0.9990 | 1.0022 | 0.9969 | 0.9995 | 0.9934 | 1.0017 | **0.9980** | 1.0022 | 0.9989 | 0.66% |
| ctest220 | 1.0060 | 0.9986 | 1.0009 | 0.9977 | 1.0005 | 0.9993 | 0.9994 | 0.9989 | **1.0002** | 1.0060 | 1.0059 | 1.03% |
| raddbg | 1.0015 | 0.9945 | 1.0024 | 0.9993 | 1.0014 | 0.9992 | 1.0019 | 0.9981 | **0.9998** | 1.0024 | 0.9994 | 0.73% |
| radbin | 1.0010 | 0.9990 | 1.0007 | 0.9980 | 1.0040 | 1.0010 | 0.9989 | 1.0008 | **1.0004** | 1.0040 | 0.9992 | 1.01% |
| lnk | 1.0039 | 1.0016 | 1.0004 | 0.9982 | 0.9991 | 0.9994 | 1.0002 | 0.9998 | **1.0003** | 1.0039 | 1.0006 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0073.

Exit 0, in four holds of about 88 s; the timed runs are 349 s of it. A hold there with nothing left to time took 0.16 s: 0.15 s to check
the files against the manifest and 0.01 s to read all 64 cells' samples.

## `opt/`: `buster-wf-opt -O2`

`buster-wf-opt -O2`, head `62267dc39` over its base `010fbb96b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a3b43ec1913211e7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9950 | 1.0056 | 1.0057 | 0.9994 | 0.9955 | 1.0052 | 1.0073 | 0.9984 | **1.0015** | 1.0073 | 0.9997 | 1.04% |
| shell | 0.9965 | 1.0053 | 1.0013 | 0.9982 | 0.9982 | 1.0029 | 1.0057 | 0.9976 | **1.0007** | 1.0057 | 0.9992 | 0.63% |
| lua33 | 0.9979 | 1.0018 | 0.9994 | 0.9981 | 0.9987 | 1.0050 | 1.0051 | 0.9997 | **1.0007** | 1.0051 | 0.9994 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0073.

Exit 0. The timed runs are 434 s: 19.5 s a pad for `sqlite3.c`, 6.6 s for `shell.c` and 28.2 s for Lua.

## Against buster#6214's own measurement

That session timed the same change before its merge, in the same order of arms, with its own scripts and eight fresh copies an arm
([record](../wavefront-5980-blank-splices-2026-12-23/README.md)):

| corpus | sweep: mean, slowest | #6214's session: mean, slowest |
| --- | --- | --- |
| c-testsuite, `buster-wf-cc` | 1.0002, 1.0060 | 1.0009, 1.0038 |
| Lua, `buster-wf-cc` | 1.0007, 1.0069 | 1.0007, 1.0076 |
| Lua, `buster-wf-opt -O2` | 1.0007, 1.0051 | 1.0004, 1.0025 |
| `sqlite3.c`, `buster-wf-opt -O2` | 1.0015, 1.0073 | 0.9997, 1.0044 |

c-testsuite's `main again` reads 1.0059 here: what the last place in the round adds to main's own bytes, and what the order cancels.

## `plant/`: the control, which must fail

buster#6211's merge with an empty loop of 200,000 turns at the start of every compile (commit not published), over that merge.

`buster-wf-cc`, head `5e20f459d` over its base `071a94f04` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cf970ba8dab242c6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0039 | 1.0049 | 1.0079 | 1.0039 | 1.0029 | 1.0077 | 1.0049 | 1.0048 | **1.0051** | 1.0079 | 0.9993 | 0.50% |
| shell | 1.0110 (first 1.0113) | 1.0117 (first 1.0113) | 1.0107 (first 1.0128) | 1.0092 (first 1.0108) | 1.0071 | 1.0172 (first 1.0135) | 1.0097 (first 1.0107) | 1.0128 (first 1.0101) | **1.0112** | 1.0172 | 1.0023 | 1.46% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p0 | 1.0110 | 1.0015 | 0.65% |
| shell at p528 | 1.0117 | 0.9979 | 0.50% |
| shell at p1056 | 1.0107 | 0.9983 | 0.48% |
| shell at p1584 | 1.0092 | 0.9960 | 1.18% |
| shell at p2640 | 1.0172 | 1.0029 | 0.64% |
| shell at p3168 | 1.0097 | 1.0012 | 0.61% |
| shell at p3696 | 1.0128 | 1.0000 | 0.24% |

**Over the 1% gate**: the slowest placement reads 1.0172.

Exit 1. The tool's first version read the same two commits' `shell.c` at a mean of 1.0117, slowest 1.0189, that afternoon.

## `checks/`

- `order.awk`: all samples of the four sweeps come in the order that the reader demands.
- `planted-faults.py` puts 18 faults into the tool, one at a time, and `planted-faults.txt` has the self-test's answer to each.
- `stand-in-*.sh`: `send`, `run`, `hold` and `report` against a local directory in place of the 9700X, with a `--corpora` that writes its
  samples at once. Samples that never come out whole, a run that fails, a driver changed after the build and a pin that fails each end the
  sweep after three holds without a table, and a stopped sweep goes on from where it was.

The first version's two sweeps are in this file as of `59129c1c94`, and their samples in `ARCHIVED.tsv`.

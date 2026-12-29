# Six fixes of the Wavefront compiler, timed (buster#6976)

[buster#6976](https://github.com/buster14a/buster/pull/6976) fixes a hang, a lost string prefix and a missing refusal in batches, a crash on splices in a large header, two faults
in macros, and a write to a mapped text without memory for it. The changes are in cold functions, but for one comparison for each `__LINE__` that has to be searched.

Ryzen 7 9700X, `wf_bench --sweep` at eight placements, times after the build itself, below 1 is faster. The limit is 1.01 in every cell. Head `41cd6fc2f` over its base `e0ea14e56`.

**`buster-cc`**:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9939 (15 rounds) | 1.0007 (15 rounds) | 0.9995 (17 rounds) | 1.0000 (17 rounds) | 1.0058 (21 rounds) | 0.9990 (17 rounds) | 0.9977 (17 rounds) | 1.0013 (15 rounds) | **0.9997** | 1.0058 | 1.0001 | 2.65% |
| shell | 1.0049 (21 rounds) | 1.0010 (19 rounds) | 1.0002 (19 rounds) | 0.9972 (17 rounds) | 0.9986 (17 rounds) | 0.9978 (19 rounds) | 0.9980 (17 rounds) | 1.0006 (17 rounds) | **0.9998** | 1.0049 | 0.9996 | 1.07% |
| lua33 | 1.0034 (17 rounds) | 0.9977 (17 rounds) | 1.0033 (17 rounds) | 1.0009 (17 rounds) | 1.0025 (17 rounds) | 1.0015 (17 rounds) | 1.0004 (15 rounds) | 1.0035 (19 rounds) | **1.0017** | 1.0035 | 0.9999 | 0.73% |
| musl1336 | 1.0015 (17 rounds) | 0.9972 (17 rounds) | 1.0034 (19 rounds) | 0.9994 (17 rounds) | 0.9996 (19 rounds) | 0.9999 (17 rounds) | 1.0022 (19 rounds) | 1.0063 (21 rounds) | **1.0012** | 1.0063 | 1.0018 | 0.67% |
| ctest220 | 1.0000 (17 rounds) | 0.9971 (19 rounds) | 0.9974 (17 rounds) | 1.0011 (19 rounds) | 0.9979 (19 rounds) | 0.9997 (19 rounds) | 0.9953 (19 rounds) | 1.0036 (19 rounds) | **0.9990** | 1.0036 | 1.0045 | 1.10% |

**`buster-opt`** (`-O2`):

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9990 (23 rounds) | 1.0006 (15 rounds) | 0.9988 (17 rounds) | 1.0025 (15 rounds) | 1.0061 (19 rounds) | 0.9986 (15 rounds) | 0.9996 (17 rounds) | 1.0007 (17 rounds) | **1.0008** | 1.0061 | 1.0005 | 0.90% |
| shell | 1.0027 (15 rounds) | 1.0030 (15 rounds) | 0.9937 (15 rounds) | 0.9988 (15 rounds) | 1.0012 (15 rounds) | 0.9996 (17 rounds) | 0.9953 (17 rounds) | 1.0006 (17 rounds) | **0.9994** | 1.0030 | 0.9998 | 0.92% |
| lua33 | 1.0020 (15 rounds) | 1.0022 (17 rounds) | 0.9946 (15 rounds) | 1.0014 (15 rounds) | 1.0019 (15 rounds) | 0.9978 (17 rounds) | 0.9974 (15 rounds) | 0.9986 (17 rounds) | **0.9995** | 1.0022 | 1.0012 | 0.76% |
| musl1336 | 0.9999 (23 rounds) | 1.0037 (19 rounds) | 0.9891 (17 rounds) | 0.9994 (17 rounds) | 1.0027 (17 rounds) | 1.0014 (15 rounds) | 1.0031 (17 rounds) | 1.0086 | **1.0010** | 1.0086 | 0.9979 | 1.99% |
| ctest220 | 1.0020 (21 rounds) | 1.0009 (19 rounds) | 0.9962 (19 rounds) | 0.9972 (21 rounds) | 0.9977 (19 rounds) | 1.0002 (23 rounds) | 1.0037 (21 rounds) | 0.9982 (19 rounds) | **0.9995** | 1.0037 | 1.0006 | 0.73% |

Both are within the limit: the slowest cell reads 1.0063 with `buster-cc` and 1.0086 with `buster-opt` (musl's batch in both, where main's own copies differ by up to 2%).

`buster-cc/` and `buster-opt/` have the command's report with its evidence lines, its log with the controls, the manifest with the hashes of the inputs and programs, and the raw samples (`raw.tar.xz`).

## What `buster-opt` generates

The programs of the `runtime` profile (buster#5520) are the same with both builds, so there is nothing to time: each object of speedtest1 (`speedtest1.c`, sha256 b5eaf4bbcbb3, and `sqlite3.c` 3.53.2),
of radbin and of Lua (33 files) is byte for byte what `buster-opt` at `e0ea14e56` makes, at `-O2` and `-O1`, and at `-O2 -march=x86-64-v3` for speedtest1 and Lua.
`runtime-same-objects/same.tsv` has the counts and hashes, `same.py` made it.

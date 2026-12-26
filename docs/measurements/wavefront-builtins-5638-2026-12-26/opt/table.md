`buster-wf-opt -O2`, head `f298b6fef` over its base `64f3782a4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b34343084c3d2f49`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 | 0.9996 | 1.0044 | 0.9969 | 1.0012 | 1.0022 | 1.0025 | 0.9963 | **1.0005** | 1.0044 | 1.0019 | 1.42% |
| shell | 0.9998 | 1.0015 | 1.0043 | 0.9943 | 1.0030 | 0.9998 | 1.0053 | 1.0002 | **1.0010** | 1.0053 | 0.9995 | 0.72% |

Within the 1% gate: the slowest placement reads 1.0053.

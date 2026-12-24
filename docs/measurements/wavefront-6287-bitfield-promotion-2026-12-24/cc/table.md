`buster-wf-cc`, head `bd7d8a9ec` over its base `a1ce77f75` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `274e91533751d255`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9933 | 0.9996 | 1.0080 | 1.0044 | 1.0028 | 1.0016 | 0.9963 | 1.0006 | **1.0008** | 1.0080 | 1.0032 | 4.58% |
| shell | 1.0050 | 1.0018 | 0.9993 | 0.9951 | 1.0008 (first 1.0120) | 1.0019 | 1.0006 | 1.0020 | **1.0008** | 1.0050 | 0.9995 | 2.72% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p2112 | 1.0008 | 1.0015 | 0.33% |

Within the 1% gate: the slowest placement reads 1.0080.

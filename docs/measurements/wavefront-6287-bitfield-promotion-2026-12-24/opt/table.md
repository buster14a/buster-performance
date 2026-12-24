`buster-wf-opt -O2`, head `bd7d8a9ec` over its base `a1ce77f75` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d7120ac4de689cc2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9982 | 0.9958 | 1.0041 | 1.0005 | 0.9958 | 1.0049 | 1.0037 | 1.0017 | **1.0006** | 1.0049 | 1.0001 | 1.28% |
| shell | 1.0020 | 0.9994 | 1.0024 | 1.0036 | 0.9981 | 1.0046 | 1.0021 | 1.0031 | **1.0019** | 1.0046 | 1.0006 | 0.44% |

Within the 1% gate: the slowest placement reads 1.0049.

`buster-wf-opt -O2`, head `ed402a62a` over its base `c5011f338` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `92351343ed27db45`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0015 | 1.0001 | 0.9947 | 1.0038 | 0.9989 | 0.9974 | 0.9976 | 1.0025 | **0.9996** | 1.0038 | 1.0008 | 0.46% |
| shell | 1.0020 | 1.0025 | 0.9986 | 0.9976 | 1.0000 | 1.0009 | 1.0001 | 0.9997 | **1.0002** | 1.0025 | 1.0001 | 0.67% |
| lua33 | 1.0049 | 1.0028 | 0.9940 | 0.9973 | 1.0011 | 1.0032 | 0.9976 | 1.0006 | **1.0002** | 1.0049 | 0.9990 | 1.27% |

Within the 1% gate: the slowest placement reads 1.0049.

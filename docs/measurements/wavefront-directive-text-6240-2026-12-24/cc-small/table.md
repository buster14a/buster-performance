`buster-wf-cc`, head `ecf0a1e11` over its base `c43eb09ba` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `14490cb18c99d2b2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| lua33 | 1.0071 | 1.0035 | 0.9975 | 0.9998 | 0.9995 | 0.9994 | 0.9915 | 0.9997 | **0.9997** | 1.0071 | 1.0005 | 1.07% |
| musl1336 | 0.9996 | 1.0015 | 1.0003 | 1.0009 | 1.0053 | 1.0003 | 0.9985 | 1.0020 | **1.0010** | 1.0053 | 1.0007 | 0.95% |
| ctest220 | 0.9981 | 0.9991 | 0.9945 | 1.0031 | 0.9989 | 0.9959 | 0.9956 | 0.9980 | **0.9979** | 1.0031 | 1.0061 | 1.19% |

Within the 1% gate: the slowest placement reads 1.0071.

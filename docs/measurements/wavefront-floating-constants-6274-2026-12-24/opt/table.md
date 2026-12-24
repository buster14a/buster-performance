`buster-wf-opt -O2`, head `b8892ecfb` over its base `9c22dcb85` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `aaad009171ec1bec`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 | 1.0007 | 0.9949 | 0.9992 | 1.0036 | 0.9998 | 0.9932 | 1.0027 | **0.9993** | 1.0036 | 0.9995 | 0.86% |
| lua33 | 0.9943 | 0.9937 | 1.0000 | 0.9936 | 1.0021 | 0.9997 | 0.9997 | 1.0003 | **0.9979** | 1.0021 | 1.0000 | 0.65% |
| radbin | 0.9958 | 0.9981 | 0.9959 | 1.0021 | 0.9990 | 1.0015 | 0.9951 | 1.0035 | **0.9989** | 1.0035 | 1.0006 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0036.

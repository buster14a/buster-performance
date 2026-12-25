`buster-wf-opt -O2`, head `0595ba93b` over its base `9e7c82402` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b8097e9a56e6c238`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0028 | 1.0034 | 0.9999 | 0.9999 | 1.0002 | 1.0025 | 0.9972 | 0.9994 | **1.0007** | 1.0034 | 0.9995 | 0.89% |
| lua33 | 0.9967 | 1.0034 | 1.0008 | 0.9989 | 1.0019 | 0.9987 | 0.9980 | 0.9982 | **0.9996** | 1.0034 | 0.9998 | 0.65% |
| radbin | 1.0040 | 1.0001 | 0.9965 | 0.9952 | 0.9982 | 1.0010 | 0.9987 | 0.9992 | **0.9991** | 1.0040 | 1.0007 | 0.83% |
| lnk | 1.0028 | 1.0003 | 0.9973 | 0.9973 | 0.9980 | 1.0023 | 0.9969 | 1.0012 | **0.9995** | 1.0028 | 1.0004 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0040.

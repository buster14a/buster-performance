`buster-wf-opt -O2`, head `00ca5d412` over its base `4f511a752` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6c91eec9e2d23592`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 | 0.9993 | 0.9987 | 0.9983 | 1.0006 | 1.0068 | 1.0000 | 1.0022 | **1.0009** | 1.0068 | 0.9996 | 1.20% |
| lua33 | 1.0059 | 1.0066 | 1.0037 | 1.0013 | 1.0059 | 1.0083 | 1.0035 | 1.0082 | **1.0054** | 1.0083 | 0.9999 | 0.59% |
| radbin | 1.0023 | 1.0057 | 1.0029 | 1.0035 | 1.0046 | 1.0024 | 1.0009 | 1.0060 | **1.0035** | 1.0060 | 1.0004 | 0.51% |
| lnk | 1.0009 | 1.0041 | 0.9992 | 1.0004 | 1.0025 | 1.0037 | 0.9998 | 1.0027 | **1.0016** | 1.0041 | 0.9995 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0083.

`buster-wf-opt -O2`, head `03fb700ab` over its base `91f4af9aa` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `99ff7209f85e2f12`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 | 1.0015 | 1.0015 | 1.0007 | 0.9976 | 0.9995 | 1.0011 | 0.9994 | **1.0001** | 1.0015 | 1.0002 | 0.71% |
| lua33 | 1.0006 | 0.9998 | 1.0025 | 0.9997 | 1.0003 | 1.0004 | 1.0016 | 0.9995 | **1.0005** | 1.0025 | 1.0001 | 0.43% |
| radbin | 1.0018 | 0.9985 | 1.0005 | 1.0003 | 0.9996 | 0.9989 | 0.9992 | 1.0029 | **1.0002** | 1.0029 | 1.0002 | 0.45% |
| lnk | 1.0035 | 0.9992 | 1.0009 | 1.0005 | 0.9982 | 0.9999 | 0.9995 | 0.9987 | **1.0001** | 1.0035 | 0.9995 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0035.

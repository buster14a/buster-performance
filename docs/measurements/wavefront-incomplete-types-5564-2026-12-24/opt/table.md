`buster-wf-opt -O2`, head `53dc0dcf4` over its base `6b009f654` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `44669d570f307606`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9994 | 0.9993 | 0.9980 | 1.0016 | 0.9960 | 1.0011 | 0.9999 | 0.9950 | **0.9988** | 1.0016 | 1.0001 | 0.67% |
| lua33 | 0.9985 | 0.9972 | 0.9993 | 1.0041 | 0.9990 | 1.0010 | 0.9997 | 1.0023 | **1.0001** | 1.0041 | 1.0005 | 0.97% |
| radbin | 1.0043 | 0.9993 | 1.0007 | 1.0027 | 0.9979 | 0.9957 | 1.0035 | 0.9984 | **1.0003** | 1.0043 | 0.9996 | 0.45% |
| lnk | 0.9994 | 1.0005 | 0.9998 | 1.0009 | 0.9989 | 0.9959 | 1.0004 | 0.9978 | **0.9992** | 1.0009 | 0.9996 | 0.44% |

Within the 1% gate: the slowest placement reads 1.0043.

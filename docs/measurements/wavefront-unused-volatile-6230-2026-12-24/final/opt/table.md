`buster-wf-opt -O2`, head `32393ce2d` over its base `a66fc54d3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c51ac8e41939a288`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 | 0.9984 | 0.9996 | 0.9975 | 1.0007 | 1.0050 | 0.9995 | 1.0011 | **1.0001** | 1.0050 | 0.9997 | 0.47% |
| shell | 0.9990 | 0.9975 | 0.9996 | 0.9972 | 1.0030 | 0.9999 | 1.0003 | 0.9993 | **0.9995** | 1.0030 | 1.0021 | 0.64% |
| lua33 | 1.0010 | 1.0008 | 1.0022 | 1.0025 | 1.0020 | 0.9991 | 1.0003 | 1.0001 | **1.0010** | 1.0025 | 0.9997 | 0.65% |
| raddbg | 1.0024 | 0.9984 | 1.0013 | 0.9985 | 1.0029 | 1.0027 | 1.0028 | 1.0009 | **1.0012** | 1.0029 | 1.0005 | 0.70% |

Within the 1% gate: the slowest placement reads 1.0050.

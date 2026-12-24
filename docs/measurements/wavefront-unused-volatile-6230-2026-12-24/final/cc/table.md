`buster-wf-cc`, head `32393ce2d` over its base `a66fc54d3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c079b9e1f61c20b9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 | 1.0026 | 1.0055 | 0.9963 | 1.0041 | 0.9980 | 1.0009 | 1.0004 | **1.0012** | 1.0055 | 1.0013 | 1.60% |
| shell | 0.9990 | 1.0059 | 1.0036 | 1.0008 | 1.0003 | 0.9958 | 0.9985 | 1.0009 | **1.0006** | 1.0059 | 1.0012 | 1.41% |
| lua33 | 1.0092 | 1.0077 | 1.0040 | 0.9946 | 0.9967 | 0.9931 | 0.9958 | 1.0024 | **1.0004** | 1.0092 | 1.0007 | 0.74% |
| raddbg | 1.0051 | 1.0026 | 1.0039 | 1.0031 | 1.0064 | 1.0036 | 1.0006 | 0.9981 | **1.0029** | 1.0064 | 1.0000 | 0.39% |

Within the 1% gate: the slowest placement reads 1.0092.

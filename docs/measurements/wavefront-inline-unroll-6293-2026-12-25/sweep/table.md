`buster-wf-opt -O2`, head `c6c2631f0` over its base `a254a9287` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f5a21bc4ee9e8a4d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0017 | 0.9987 | 1.0002 | 1.0043 | 0.9963 | 1.0038 | 1.0039 | 0.9983 | **1.0009** | 1.0043 | 0.9990 | 0.76% |
| shell | 1.0005 | 1.0015 | 1.0013 | 1.0012 | 0.9976 | 1.0026 | 0.9994 | 1.0006 | **1.0006** | 1.0026 | 0.9999 | 0.61% |
| lua33 | 1.0015 | 0.9949 | 0.9971 | 0.9976 | 0.9935 | 0.9999 | 0.9981 | 0.9957 | **0.9973** | 1.0015 | 0.9996 | 0.67% |
| raddbg | 1.0048 | 1.0007 | 0.9987 | 1.0039 | 0.9997 | 1.0021 | 0.9997 | 1.0033 | **1.0016** | 1.0048 | 1.0006 | 0.67% |
| radbin | 1.0065 | 1.0047 | 0.9972 | 1.0070 | 1.0026 | 1.0038 | 0.9991 | 1.0044 | **1.0032** | 1.0070 | 1.0004 | 0.58% |
| lnk | 1.0089 | 1.0058 | 1.0031 | 1.0092 | 1.0036 | 1.0093 (first 1.0102) | 1.0031 | 1.0057 | **1.0061** | 1.0093 | 1.0002 | 0.68% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lnk at p2640 | 1.0093 | 1.0005 | 0.28% |

Within the 1% gate: the slowest placement reads 1.0093.

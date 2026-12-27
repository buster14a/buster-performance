`buster-wf-opt -O2`, head `1e8cc6386` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f568c630c5729a60`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0021 (15 rounds) | 1.0030 (15 rounds) | 1.0042 (15 rounds) | 0.9955 (15 rounds) | 1.0027 (15 rounds) | 1.0006 (15 rounds) | 0.9977 (13 rounds) | 0.9994 (15 rounds) | **1.0007** | 1.0042 | 0.9992 | 0.54% |
| shell | 1.0018 (15 rounds) | 0.9990 (15 rounds) | 0.9996 (17 rounds) | 0.9970 (15 rounds) | 0.9993 (17 rounds) | 0.9999 (17 rounds) | 0.9989 (15 rounds) | 0.9948 (15 rounds) | **0.9988** | 1.0018 | 1.0005 | 2.15% |
| lua33 | 1.0001 (15 rounds) | 1.0036 (15 rounds) | 0.9935 (15 rounds) | 0.9936 (15 rounds) | 1.0024 (15 rounds) | 1.0026 (15 rounds) | 0.9994 (15 rounds) | 1.0009 (15 rounds) | **0.9995** | 1.0036 | 1.0008 | 0.89% |
| musl1336 | 0.9982 (15 rounds) | 1.0017 (15 rounds) | 1.0041 (first 1.0109) | 0.9946 (15 rounds) | 1.0044 (19 rounds) | 1.0017 (15 rounds) | 0.9975 (15 rounds) | 0.9994 (17 rounds) | **1.0002** | 1.0044 | 1.0002 | 1.85% |
| ctest220 | 1.0016 (19 rounds) | 1.0098 | 0.9923 (19 rounds) | 0.9873 (17 rounds) | 1.0008 (17 rounds) | 1.0023 (21 rounds) | 1.0056 (21 rounds) | 1.0087 | **1.0011** | 1.0098 | 1.0003 | 1.83% |
| raddbg | 1.0008 (15 rounds) | 1.0020 (15 rounds) | 1.0010 (15 rounds) | 0.9957 (15 rounds) | 0.9936 (15 rounds) | 0.9979 (15 rounds) | 0.9993 (15 rounds) | 0.9988 (15 rounds) | **0.9986** | 1.0020 | 1.0006 | 0.53% |
| radbin | 0.9980 (15 rounds) | 1.0038 (17 rounds) | 0.9980 (19 rounds) | 0.9938 (21 rounds) | 0.9954 (19 rounds) | 0.9993 (17 rounds) | 0.9957 (17 rounds) | 0.9987 (19 rounds) | **0.9978** | 1.0038 | 1.0007 | 0.58% |
| lnk | 0.9987 (15 rounds) | 1.0012 (15 rounds) | 1.0002 (15 rounds) | 0.9959 (15 rounds) | 0.9931 (15 rounds) | 1.0004 (15 rounds) | 0.9977 (15 rounds) | 0.9974 (15 rounds) | **0.9981** | 1.0012 | 1.0005 | 0.95% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p1056 | 1.0041 | 1.0013 | 1.05% |

Within the 1% gate: the slowest placement reads 1.0098.

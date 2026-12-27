`buster-wf-cc`, head `df497fd37` over its base `399af41b0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a6738382d6ebd2bb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0032 (17 rounds) | 1.0003 (15 rounds) | 1.0061 (19 rounds) | 1.0020 (15 rounds) | 0.9928 (17 rounds) | 1.0001 (15 rounds) | 0.9990 (15 rounds) | 0.9998 (15 rounds) | **1.0004** | 1.0061 | 0.9992 | 2.80% |
| shell | 1.0042 (19 rounds) | 1.0002 (17 rounds) | 1.0017 (15 rounds) | 1.0003 (17 rounds) | 1.0002 (17 rounds) | 0.9984 (15 rounds) | 0.9993 (15 rounds) | 1.0004 (17 rounds) | **1.0006** | 1.0042 | 1.0013 | 0.65% |
| lua33 | 0.9986 (15 rounds) | 1.0045 (19 rounds) | 1.0057 (19 rounds) | 1.0020 (15 rounds) | 0.9965 (15 rounds) | 0.9999 (15 rounds) | 1.0026 (15 rounds) | 1.0009 (15 rounds) | **1.0013** | 1.0057 | 1.0005 | 0.88% |
| musl1336 | 1.0044 (17 rounds) | 1.0050 (19 rounds) | 1.0003 (15 rounds) | 1.0024 (15 rounds) | 1.0081 | 1.0042 (17 rounds) | 1.0082 | 1.0048 (17 rounds) | **1.0047** | 1.0082 | 0.9994 | 0.90% |
| ctest220 | 1.0039 (23 rounds) | 1.0042 (21 rounds) | 1.0061 (first 1.0112) | 1.0033 (17 rounds) | 1.0018 (21 rounds) | 1.0031 (21 rounds) | 1.0019 (21 rounds) | 1.0007 (19 rounds) | **1.0031** | 1.0061 | 1.0048 | 1.31% |
| raddbg | 1.0022 (15 rounds) | 1.0014 (15 rounds) | 1.0009 (15 rounds) | 1.0042 (19 rounds) | 1.0028 (17 rounds) | 1.0021 (15 rounds) | 1.0020 (17 rounds) | 0.9993 (17 rounds) | **1.0019** | 1.0042 | 0.9992 | 0.84% |
| radbin | 0.9974 (23 rounds) | 0.9945 (23 rounds) | 1.0055 (23 rounds) | 0.9973 (21 rounds) | 1.0000 (21 rounds) | 0.9966 (21 rounds) | 0.9995 (21 rounds) | 1.0006 (21 rounds) | **0.9989** | 1.0055 | 0.9995 | 2.49% |
| lnk | 0.9984 (19 rounds) | 1.0002 (21 rounds) | 1.0029 (21 rounds) | 1.0003 (21 rounds) | 1.0013 (21 rounds) | 0.9979 (21 rounds) | 0.9997 (19 rounds) | 0.9939 (19 rounds) | **0.9993** | 1.0029 | 1.0012 | 1.83% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p1056 | 1.0061 | 1.0074 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0082.

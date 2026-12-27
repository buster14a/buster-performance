`buster-wf-cc`, head `332d4d833` over its base `399af41b0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5323a39a7ec54cfe`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0089 | 1.0006 (15 rounds) | 0.9996 (15 rounds) | 0.9998 (15 rounds) | 0.9942 (15 rounds) | 1.0001 (15 rounds) | 1.0002 (19 rounds) | 0.9981 (15 rounds) | **1.0002** | 1.0089 | 1.0009 | 0.71% |
| shell | 0.9967 (21 rounds) | 1.0000 (17 rounds) | 0.9965 (17 rounds) | 0.9980 (17 rounds) | 0.9982 (17 rounds) | 1.0015 (17 rounds) | 1.0086 | 0.9993 (17 rounds) | **0.9999** | 1.0086 | 1.0005 | 1.32% |
| lua33 | 0.9998 (21 rounds) | 1.0020 (15 rounds) | 1.0000 (15 rounds) | 0.9995 (15 rounds) | 0.9964 (15 rounds) | 1.0012 (15 rounds) | 1.0020 (15 rounds) | 0.9998 (15 rounds) | **1.0001** | 1.0020 | 1.0023 | 2.07% |
| musl1336 | 0.9999 (19 rounds) | 1.0044 (17 rounds) | 1.0044 (15 rounds) | 0.9998 (15 rounds) | 1.0026 (17 rounds) | 1.0033 (15 rounds) | 1.0042 (17 rounds) | 1.0015 (15 rounds) | **1.0025** | 1.0044 | 0.9997 | 0.67% |
| ctest220 | 1.0022 (21 rounds) | 1.0014 (21 rounds) | 1.0010 (19 rounds) | 0.9983 (17 rounds) | 0.9985 (15 rounds) | 0.9963 (21 rounds) | 1.0020 (21 rounds) | 0.9987 (19 rounds) | **0.9998** | 1.0022 | 1.0039 | 0.89% |
| raddbg | 0.9998 (17 rounds) | 1.0025 (17 rounds) | 0.9999 (15 rounds) | 0.9972 (15 rounds) | 1.0008 (15 rounds) | 1.0004 (15 rounds) | 1.0000 (15 rounds) | 1.0010 (15 rounds) | **1.0002** | 1.0025 | 0.9993 | 1.08% |
| radbin | 1.0000 (21 rounds) | 1.0003 (21 rounds) | 0.9964 (19 rounds) | 0.9970 (21 rounds) | 0.9948 (21 rounds) | 0.9969 (21 rounds) | 0.9990 (21 rounds) | 1.0004 (21 rounds) | **0.9981** | 1.0004 | 0.9987 | 1.54% |
| lnk | 1.0020 (19 rounds) | 1.0002 (21 rounds) | 1.0006 (19 rounds) | 0.9969 (19 rounds) | 0.9997 (19 rounds) | 1.0066 | 1.0035 (21 rounds) | 0.9974 (21 rounds) | **1.0009** | 1.0066 | 0.9998 | 0.82% |

Within the 1% gate: the slowest placement reads 1.0089.

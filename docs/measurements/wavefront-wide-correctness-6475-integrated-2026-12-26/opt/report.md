`buster-wf-opt -O2`, head `73451f8b2` over its base `8f5394519` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2956bf27be3a54ec`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 (13 rounds) | 0.9963 (15 rounds) | 1.0025 (15 rounds) | 1.0016 (15 rounds) | 1.0011 (15 rounds) | 0.9959 (15 rounds) | 0.9991 (13 rounds) | 1.0004 (17 rounds) | **0.9998** | 1.0025 | 1.0006 | 1.26% |
| shell | 1.0016 (15 rounds) | 1.0005 (15 rounds) | 1.0031 (15 rounds) | 0.9992 (15 rounds) | 1.0003 (15 rounds) | 0.9981 (19 rounds) | 1.0009 (15 rounds) | 0.9982 (19 rounds) | **1.0002** | 1.0031 | 1.0004 | 0.86% |
| lua33 | 1.0041 (15 rounds) | 1.0042 (15 rounds) | 0.9992 (13 rounds) | 1.0036 (15 rounds) | 1.0009 (15 rounds) | 1.0037 (15 rounds) | 1.0002 (15 rounds) | 1.0032 (19 rounds) | **1.0024** | 1.0042 | 0.9999 | 0.94% |
| musl1336 | 1.0036 (17 rounds) | 1.0033 (17 rounds) | 1.0036 (17 rounds) | 1.0044 (19 rounds) | 1.0003 (19 rounds) | 1.0034 (17 rounds) | 1.0016 (17 rounds) | 1.0009 (17 rounds) | **1.0026** | 1.0044 | 1.0001 | 1.25% |
| ctest220 | 1.0033 (19 rounds) | 1.0066 | 1.0002 (19 rounds) | 0.9981 (17 rounds) | 0.9994 (17 rounds) | 1.0038 (17 rounds) | 0.9920 (17 rounds) | 0.9914 (19 rounds) | **0.9993** | 1.0066 | 0.9999 | 3.01% |
| raddbg | 1.0012 (13 rounds) | 0.9992 (15 rounds) | 1.0009 (15 rounds) | 1.0018 (15 rounds) | 0.9993 (13 rounds) | 1.0037 (15 rounds) | 0.9999 (15 rounds) | 1.0033 (15 rounds) | **1.0011** | 1.0037 | 1.0004 | 0.85% |
| radbin | 0.9999 (17 rounds) | 1.0003 (15 rounds) | 1.0021 (15 rounds) | 1.0029 (17 rounds) | 0.9961 (15 rounds) | 1.0036 (15 rounds) | 0.9972 (19 rounds) | 1.0028 (17 rounds) | **1.0006** | 1.0036 | 0.9998 | 0.67% |
| lnk | 0.9999 (15 rounds) | 0.9995 (21 rounds) | 1.0024 (23 rounds) | 1.0036 (17 rounds) | 0.9980 (15 rounds) | 1.0011 (15 rounds) | 0.9971 (15 rounds) | 1.0028 (17 rounds) | **1.0005** | 1.0036 | 1.0001 | 0.63% |

Within the 1% gate: the slowest placement reads 1.0066.

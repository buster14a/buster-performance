`buster-wf-opt -O2`, head `3550f7940` over its base `1f9e8559c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `94b4712d06700d24`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9976 (15 rounds) | 1.0023 (15 rounds) | 0.9992 (15 rounds) | 1.0019 (15 rounds) | 0.9994 (13 rounds) | 1.0011 (15 rounds) | 1.0011 (15 rounds) | 1.0025 (15 rounds) | **1.0006** | 1.0025 | 1.0013 | 0.92% |
| shell | 0.9977 (15 rounds) | 1.0037 (15 rounds) | 0.9962 (15 rounds) | 0.9982 (15 rounds) | 0.9994 (15 rounds) | 1.0039 (15 rounds) | 0.9994 (15 rounds) | 1.0017 (17 rounds) | **1.0000** | 1.0039 | 1.0003 | 0.88% |
| lua33 | 0.9987 (15 rounds) | 1.0016 (15 rounds) | 0.9985 (15 rounds) | 0.9995 (15 rounds) | 0.9961 (15 rounds) | 1.0010 (13 rounds) | 0.9979 (15 rounds) | 1.0008 (15 rounds) | **0.9993** | 1.0016 | 0.9994 | 0.50% |
| musl1336 | 0.9977 (17 rounds) | 0.9979 (17 rounds) | 0.9974 (15 rounds) | 0.9990 (15 rounds) | 0.9886 (15 rounds) | 1.0000 (15 rounds) | 1.0039 (17 rounds) | 0.9952 (15 rounds) | **0.9975** | 1.0039 | 1.0004 | 2.08% |
| ctest220 | 0.9988 (19 rounds) | 0.9995 (21 rounds) | 0.9903 (19 rounds) | 0.9954 (17 rounds) | 0.9947 (19 rounds) | 1.0022 (17 rounds) | 0.9982 (19 rounds) | 0.9928 (21 rounds) | **0.9965** | 1.0022 | 0.9973 | 2.29% |

Within the 1% gate: the slowest placement reads 1.0039.

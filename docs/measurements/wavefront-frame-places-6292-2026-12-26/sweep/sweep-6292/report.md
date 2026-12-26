`buster-wf-opt -O2`, head `1d9555d61` over its base `f7c7ae062` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `50e0f40b464fffb9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9985 (23 rounds) | 0.9987 (15 rounds) | 1.0025 (15 rounds) | 0.9983 (19 rounds) | 1.0010 (17 rounds) | 1.0032 (15 rounds) | 1.0011 (15 rounds) | 0.9955 (15 rounds) | **0.9998** | 1.0032 | 1.0004 | 1.58% |
| shell | 1.0000 (17 rounds) | 1.0011 (17 rounds) | 0.9982 (15 rounds) | 0.9952 (17 rounds) | 0.9989 (15 rounds) | 0.9996 (15 rounds) | 0.9990 (15 rounds) | 0.9937 (15 rounds) | **0.9982** | 1.0011 | 1.0000 | 0.39% |
| lua33 | 0.9976 (15 rounds) | 0.9985 (15 rounds) | 1.0071 | 0.9999 (15 rounds) | 1.0015 (17 rounds) | 0.9991 (15 rounds) | 1.0011 (15 rounds) | 0.9983 (15 rounds) | **1.0004** | 1.0071 | 0.9999 | 0.58% |
| musl1336 | 0.9919 (17 rounds) | 1.0055 (21 rounds) | 1.0080 | 1.0067 | 0.9901 (15 rounds) | 1.0007 (17 rounds) | 1.0098 | 1.0031 (17 rounds) | **1.0020** | 1.0098 | 1.0000 | 1.53% |
| ctest220 | 1.0034 (17 rounds) | 1.0006 (17 rounds) | 1.0014 (17 rounds) | 0.9936 (17 rounds) | 1.0084 (first 1.0102) | 1.0034 (17 rounds) | 0.9978 (17 rounds) | 0.9973 (17 rounds) | **1.0007** | 1.0084 | 0.9991 | 2.21% |
| raddbg | 0.9945 (19 rounds) | 0.9972 (17 rounds) | 0.9903 (13 rounds) | 0.9924 (17 rounds) | 0.9939 (15 rounds) | 1.0019 (15 rounds) | 0.9944 (15 rounds) | 0.9923 (15 rounds) | **0.9946** | 1.0019 | 1.0001 | 0.61% |
| radbin | 0.9958 (17 rounds) | 0.9957 (19 rounds) | 0.9944 (15 rounds) | 0.9957 (15 rounds) | 0.9948 (19 rounds) | 0.9943 (17 rounds) | 0.9997 (15 rounds) | 0.9922 (21 rounds) | **0.9953** | 0.9997 | 1.0002 | 0.84% |
| lnk | 0.9928 (15 rounds) | 0.9942 (17 rounds) | 0.9908 (19 rounds) | 0.9883 (21 rounds) | 0.9932 (17 rounds) | 0.9954 (13 rounds) | 0.9921 (23 rounds) | 0.9906 (15 rounds) | **0.9922** | 0.9954 | 0.9988 | 1.57% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p2112 | 1.0084 | 0.9996 | 0.40% |

Within the 1% gate: the slowest placement reads 1.0098.

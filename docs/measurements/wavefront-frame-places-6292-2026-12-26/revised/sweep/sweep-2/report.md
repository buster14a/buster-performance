`buster-wf-opt -O2`, head `a96b69af5` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `26a10a0aa2ff6049`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9981 (19 rounds) | 1.0005 (15 rounds) | 0.9958 (15 rounds) | 0.9952 (15 rounds) | 1.0001 (15 rounds) | 1.0000 (15 rounds) | 1.0004 (15 rounds) | 0.9971 (21 rounds) | **0.9984** | 1.0005 | 1.0021 | 1.78% |
| shell | 0.9965 (19 rounds) | 1.0000 (15 rounds) | 0.9984 (15 rounds) | 0.9981 (15 rounds) | 0.9976 (17 rounds) | 0.9977 (15 rounds) | 1.0004 (15 rounds) | 0.9998 (23 rounds) | **0.9986** | 1.0004 | 1.0005 | 0.97% |
| lua33 | 0.9972 (17 rounds) | 1.0000 (13 rounds) | 1.0038 (15 rounds) | 1.0015 (15 rounds) | 1.0027 (15 rounds) | 0.9987 (15 rounds) | 1.0014 (15 rounds) | 0.9980 (15 rounds) | **1.0004** | 1.0038 | 0.9996 | 1.09% |
| musl1336 | 0.9973 (19 rounds) | 1.0032 (17 rounds) | 1.0045 (19 rounds) | 1.0023 (17 rounds) | 1.0059 (21 rounds) | 1.0028 (17 rounds) | 1.0071 | 0.9998 (15 rounds) | **1.0029** | 1.0071 | 0.9990 | 1.24% |
| ctest220 | 0.9983 (19 rounds) | 0.9982 (17 rounds) | 0.9986 (19 rounds) | 1.0003 (17 rounds) | 1.0026 (19 rounds) | 0.9987 (19 rounds) | 0.9920 (19 rounds) | 1.0045 (21 rounds) | **0.9991** | 1.0045 | 0.9970 | 4.53% |
| raddbg | 0.9943 (15 rounds) | 0.9964 (17 rounds) | 0.9963 (15 rounds) | 0.9938 (17 rounds) | 0.9901 (17 rounds) | 0.9943 (15 rounds) | 0.9960 (15 rounds) | 0.9951 (15 rounds) | **0.9945** | 0.9964 | 0.9999 | 0.98% |
| radbin | 0.9950 (17 rounds) | 0.9969 (19 rounds) | 0.9970 (21 rounds) | 0.9922 (15 rounds) | 0.9916 (17 rounds) | 0.9953 (15 rounds) | 0.9964 (15 rounds) | 0.9909 (15 rounds) | **0.9944** | 0.9970 | 0.9990 | 0.57% |
| lnk | 0.9918 (15 rounds) | 0.9938 (15 rounds) | 0.9968 (15 rounds) | 0.9951 (15 rounds) | 0.9897 (23 rounds) | 0.9933 (15 rounds) | 0.9963 (19 rounds) | 0.9922 (15 rounds) | **0.9936** | 0.9968 | 0.9992 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0071.

`buster-wf-cc`, head `53efd9404` over its base `1f9e8559c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a762e86862717686`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0022 (15 rounds) | 0.9989 (15 rounds) | 0.9958 (15 rounds) | 0.9991 (15 rounds) | 1.0002 (19 rounds) | 0.9963 (15 rounds) | 0.9999 (15 rounds) | 0.9997 (15 rounds) | **0.9990** | 1.0022 | 1.0007 | 0.83% |
| shell | 0.9937 (17 rounds) | 0.9987 (17 rounds) | 0.9927 (17 rounds) | 0.9964 (17 rounds) | 0.9985 (17 rounds) | 1.0036 (17 rounds) | 0.9909 (17 rounds) | 0.9983 (17 rounds) | **0.9966** | 1.0036 | 0.9997 | 2.13% |
| lua33 | 0.9949 (15 rounds) | 0.9959 (15 rounds) | 0.9972 (17 rounds) | 0.9981 (15 rounds) | 1.0001 (15 rounds) | 1.0032 (15 rounds) | 0.9939 (17 rounds) | 0.9968 (15 rounds) | **0.9975** | 1.0032 | 0.9992 | 1.00% |
| musl1336 | 0.9971 (17 rounds) | 0.9937 (17 rounds) | 0.9964 (15 rounds) | 0.9968 (15 rounds) | 0.9961 (15 rounds) | 0.9982 (15 rounds) | 0.9942 (15 rounds) | 0.9977 (15 rounds) | **0.9963** | 0.9982 | 1.0007 | 1.16% |
| ctest220 | 0.9876 (15 rounds) | 0.9905 (23 rounds) | 0.9995 (17 rounds) | 0.9990 (19 rounds) | 1.0040 | 0.9886 (17 rounds) | 0.9970 (21 rounds) | 1.0003 (17 rounds) | **0.9958** | 1.0040 | 1.0018 | 2.98% |
| raddbg | 1.0012 (17 rounds) | 0.9959 (15 rounds) | 0.9944 (15 rounds) | 1.0000 (19 rounds) | 0.9997 (15 rounds) | 0.9993 (15 rounds) | 0.9955 (17 rounds) | 1.0041 (17 rounds) | **0.9988** | 1.0041 | 1.0016 | 1.41% |
| radbin | 0.9984 (23 rounds) | 0.9967 (21 rounds) | 0.9947 (21 rounds) | 0.9938 (21 rounds) | 0.9967 (21 rounds) | 0.9976 (19 rounds) | 0.9943 (23 rounds) | 1.0002 (21 rounds) | **0.9965** | 1.0002 | 1.0000 | 0.66% |
| lnk | 1.0015 (21 rounds) | 0.9979 (19 rounds) | 0.9971 (21 rounds) | 0.9934 (21 rounds) | 0.9985 (21 rounds) | 1.0014 (19 rounds) | 0.9955 (21 rounds) | 0.9970 (19 rounds) | **0.9978** | 1.0015 | 1.0011 | 1.22% |

Within the 1% gate: the slowest placement reads 1.0041.

`buster-wf-opt -O2`, head `7813a33e6` over its base `7b7c81d0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `361bb3aa72dbfbae`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9988 | 1.0003 | 1.0006 | 1.0009 | 0.9991 | 0.9979 | 0.9995 | 1.0000 | **0.9997** | 1.0009 | 1.0004 | 0.44% |
| shell | 0.9975 | 0.9993 | 0.9998 | 0.9972 | 1.0013 | 0.9974 | 0.9978 | 0.9979 | **0.9985** | 1.0013 | 1.0001 | 0.80% |
| lua33 | 1.0010 | 1.0038 | 1.0028 | 0.9971 | 1.0010 | 1.0020 | 1.0002 | 0.9973 | **1.0006** | 1.0038 | 1.0001 | 0.46% |
| musl1336 | 0.9931 | 0.9993 | 1.0090 | 0.9923 | 0.9981 | 1.0045 | 1.0010 | 1.0091 | **1.0008** | 1.0091 | 1.0002 | 2.82% |
| ctest220 | 1.0023 | 1.0040 | 1.0037 | 0.9984 | 1.0009 | 0.9997 | 1.0028 | 0.9979 | **1.0012** | 1.0040 | 1.0012 | 0.62% |
| raddbg | 0.9973 | 0.9939 | 0.9957 | 0.9941 | 0.9962 | 0.9966 | 0.9958 | 0.9985 | **0.9960** | 0.9985 | 0.9993 | 0.75% |
| radbin | 0.9965 | 0.9970 | 0.9962 | 0.9980 | 0.9954 | 0.9997 | 0.9961 | 0.9986 | **0.9972** | 0.9997 | 1.0010 | 0.72% |
| lnk | 0.9978 | 0.9956 | 0.9973 | 0.9928 | 0.9978 | 0.9972 | 0.9969 | 0.9984 | **0.9967** | 0.9984 | 0.9996 | 0.42% |

Within the 1% gate: the slowest placement reads 1.0091.

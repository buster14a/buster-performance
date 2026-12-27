`buster-wf-cc`, head `797a6a0cd` over its base `399af41b0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2d6c8099896e8c05`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9996 (19 rounds) | 0.9991 (15 rounds) | 1.0048 (17 rounds) | 1.0000 (15 rounds) | 0.9974 (15 rounds) | 0.9998 (15 rounds) | 1.0007 (15 rounds) | 0.9975 (15 rounds) | **0.9999** | 1.0048 | 0.9999 | 0.41% |
| shell | 1.0034 (19 rounds) | 0.9994 (17 rounds) | 0.9993 (15 rounds) | 0.9881 (17 rounds) | 1.0003 (17 rounds) | 0.9982 (19 rounds) | 0.9993 (17 rounds) | 0.9955 (19 rounds) | **0.9979** | 1.0034 | 1.0049 | 3.87% |
| lua33 | 1.0061 (23 rounds) | 0.9978 (15 rounds) | 1.0025 (15 rounds) | 1.0017 (15 rounds) | 0.9949 (15 rounds) | 0.9997 (15 rounds) | 1.0031 (17 rounds) | 0.9972 (15 rounds) | **1.0004** | 1.0061 | 1.0005 | 0.73% |
| musl1336 | 1.0076 | 1.0039 (17 rounds) | 1.0061 (21 rounds) | 1.0027 (15 rounds) | 1.0002 (15 rounds) | 1.0046 (17 rounds) | 1.0074 | 1.0020 (15 rounds) | **1.0043** | 1.0076 | 0.9999 | 0.69% |
| ctest220 | 0.9985 (21 rounds) | 1.0015 (19 rounds) | 0.9991 (23 rounds) | 0.9993 (17 rounds) | 1.0004 (23 rounds) | 0.9983 (19 rounds) | 0.9963 (23 rounds) | 0.9963 (19 rounds) | **0.9987** | 1.0015 | 1.0060 | 2.00% |
| raddbg | 0.9990 (15 rounds) | 0.9991 (15 rounds) | 0.9996 (15 rounds) | 0.9995 (15 rounds) | 0.9973 (17 rounds) | 1.0019 (15 rounds) | 0.9984 (17 rounds) | 1.0014 (17 rounds) | **0.9995** | 1.0019 | 1.0013 | 1.07% |
| radbin | 0.9978 (21 rounds) | 0.9971 (21 rounds) | 1.0028 (21 rounds) | 0.9964 (21 rounds) | 0.9999 (21 rounds) | 0.9960 (21 rounds) | 0.9984 (21 rounds) | 0.9993 (21 rounds) | **0.9985** | 1.0028 | 1.0008 | 0.93% |
| lnk | 0.9996 (19 rounds) | 0.9981 (19 rounds) | 1.0027 (21 rounds) | 0.9994 (19 rounds) | 1.0012 (21 rounds) | 0.9994 (21 rounds) | 1.0024 (21 rounds) | 0.9979 (19 rounds) | **1.0001** | 1.0027 | 1.0015 | 0.65% |

Within the 1% gate: the slowest placement reads 1.0076.

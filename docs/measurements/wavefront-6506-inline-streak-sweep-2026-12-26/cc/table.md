`buster-wf-cc`, head `f59c356ad` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cef22aa1f9fd8142`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0034 (15 rounds) | 1.0004 (15 rounds) | 0.9993 (15 rounds) | 1.0070 | 1.0008 (15 rounds) | 0.9992 (15 rounds) | 1.0016 (15 rounds) | 1.0018 (15 rounds) | **1.0017** | 1.0070 | 1.0005 | 0.44% |
| shell | 1.0002 (17 rounds) | 0.9979 (17 rounds) | 1.0010 (17 rounds) | 1.0014 (15 rounds) | 0.9987 (17 rounds) | 0.9992 (17 rounds) | 1.0018 (19 rounds) | 1.0004 (17 rounds) | **1.0001** | 1.0018 | 1.0023 | 0.52% |
| lua33 | 0.9984 (15 rounds) | 0.9954 (17 rounds) | 0.9898 (15 rounds) | 0.9917 (15 rounds) | 0.9987 (15 rounds) | 0.9934 (17 rounds) | 0.9893 (15 rounds) | 0.9967 (15 rounds) | **0.9942** | 0.9987 | 0.9992 | 0.94% |
| musl1336 | 0.9881 (15 rounds) | 0.9914 (15 rounds) | 0.9932 (15 rounds) | 0.9947 (15 rounds) | 0.9949 (15 rounds) | 0.9922 (15 rounds) | 0.9945 (15 rounds) | 0.9936 (15 rounds) | **0.9928** | 0.9949 | 1.0000 | 0.91% |
| ctest220 | 0.9913 (17 rounds) | 1.0079 | 0.9958 (17 rounds) | 0.9982 (19 rounds) | 0.9997 (21 rounds) | 0.9984 (19 rounds) | 1.0005 (15 rounds) | 0.9903 (23 rounds) | **0.9978** | 1.0079 | 1.0061 | 2.85% |
| raddbg | 0.9901 (15 rounds) | 0.9921 (15 rounds) | 0.9947 (15 rounds) | 0.9940 (15 rounds) | 0.9961 (17 rounds) | 0.9970 (17 rounds) | 0.9963 (15 rounds) | 0.9951 (15 rounds) | **0.9944** | 0.9970 | 1.0005 | 1.11% |
| radbin | 0.9914 (21 rounds) | 0.9891 (23 rounds) | 0.9908 (21 rounds) | 0.9971 (23 rounds) | 0.9931 (21 rounds) | 0.9892 (21 rounds) | 0.9946 (23 rounds) | 0.9942 (21 rounds) | **0.9925** | 0.9971 | 0.9993 | 0.70% |
| lnk | 0.9890 (21 rounds) | 0.9928 (19 rounds) | 0.9903 (19 rounds) | 0.9959 (21 rounds) | 0.9966 (21 rounds) | 0.9936 (21 rounds) | 0.9875 (21 rounds) | 0.9966 (21 rounds) | **0.9928** | 0.9966 | 0.9999 | 2.32% |

Within the 1% gate: the slowest placement reads 1.0079.

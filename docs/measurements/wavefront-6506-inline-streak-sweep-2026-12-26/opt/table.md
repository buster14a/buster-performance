`buster-wf-opt -O2`, head `f59c356ad` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e363237277d9faaf`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0013 (15 rounds) | 1.0040 (17 rounds) | 1.0002 (15 rounds) | 0.9989 (15 rounds) | 1.0013 (17 rounds) | 0.9982 (15 rounds) | 0.9964 (15 rounds) | 0.9985 (15 rounds) | **0.9999** | 1.0040 | 1.0014 | 0.98% |
| shell | 0.9998 (17 rounds) | 1.0006 (15 rounds) | 0.9978 (15 rounds) | 0.9989 (15 rounds) | 1.0007 (19 rounds) | 0.9981 (15 rounds) | 0.9985 (17 rounds) | 0.9973 (15 rounds) | **0.9990** | 1.0007 | 1.0010 | 0.80% |
| lua33 | 0.9986 (15 rounds) | 0.9986 (15 rounds) | 1.0010 (13 rounds) | 1.0027 (15 rounds) | 0.9988 (17 rounds) | 0.9929 (15 rounds) | 0.9968 (15 rounds) | 1.0018 (15 rounds) | **0.9989** | 1.0027 | 1.0024 | 1.73% |
| musl1336 | 0.9989 (17 rounds) | 1.0007 (15 rounds) | 1.0009 (15 rounds) | 1.0083 | 1.0021 (19 rounds) | 1.0017 (first 1.0101) | 0.9968 (17 rounds) | 1.0069 (23 rounds) | **1.0020** | 1.0083 | 0.9997 | 1.16% |
| ctest220 | 0.9946 (17 rounds) | 1.0016 (17 rounds) | 0.9976 (19 rounds) | 1.0044 (21 rounds) | 0.9923 (19 rounds) | 0.9830 (19 rounds) | 1.0015 (19 rounds) | 1.0033 (17 rounds) | **0.9973** | 1.0044 | 0.9990 | 0.90% |
| raddbg | 1.0010 (17 rounds) | 1.0004 (15 rounds) | 0.9983 (13 rounds) | 0.9988 (17 rounds) | 0.9955 (15 rounds) | 0.9991 (17 rounds) | 1.0018 (15 rounds) | 0.9987 (13 rounds) | **0.9992** | 1.0018 | 1.0010 | 0.58% |
| radbin | 0.9981 (15 rounds) | 1.0017 (15 rounds) | 0.9989 (17 rounds) | 0.9981 (19 rounds) | 0.9990 (15 rounds) | 0.9998 (19 rounds) | 0.9964 (19 rounds) | 0.9988 (17 rounds) | **0.9988** | 1.0017 | 0.9995 | 0.65% |
| lnk | 1.0005 (15 rounds) | 1.0008 (15 rounds) | 1.0030 (15 rounds) | 0.9954 (15 rounds) | 0.9975 (15 rounds) | 1.0011 (15 rounds) | 0.9977 (15 rounds) | 0.9956 (15 rounds) | **0.9990** | 1.0030 | 0.9998 | 0.49% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p2640 | 1.0017 | 1.0024 | 1.08% |

Within the 1% gate: the slowest placement reads 1.0083.

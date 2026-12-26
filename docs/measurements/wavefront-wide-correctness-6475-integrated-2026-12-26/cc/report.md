`buster-wf-cc`, head `73451f8b2` over its base `8f5394519` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dfd9a878e9fbb728`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9936 (15 rounds) | 0.9994 (17 rounds) | 0.9979 (15 rounds) | 0.9955 (15 rounds) | 1.0002 (15 rounds) | 0.9988 (15 rounds) | 1.0025 (15 rounds) | 0.9998 (15 rounds) | **0.9985** | 1.0025 | 0.9996 | 2.14% |
| shell | 0.9987 (17 rounds) | 0.9968 (17 rounds) | 0.9952 (17 rounds) | 1.0027 (17 rounds) | 1.0039 (17 rounds) | 1.0005 (17 rounds) | 0.9987 (17 rounds) | 0.9961 (17 rounds) | **0.9991** | 1.0039 | 1.0023 | 0.55% |
| lua33 | 0.9977 (17 rounds) | 1.0010 (15 rounds) | 0.9957 (15 rounds) | 0.9977 (15 rounds) | 1.0043 (17 rounds) | 0.9970 (17 rounds) | 0.9993 (15 rounds) | 1.0021 (15 rounds) | **0.9994** | 1.0043 | 1.0008 | 0.63% |
| musl1336 | 1.0043 (17 rounds) | 0.9957 (15 rounds) | 0.9984 (15 rounds) | 1.0021 (17 rounds) | 1.0052 (17 rounds) | 0.9982 (15 rounds) | 0.9959 (15 rounds) | 1.0055 (19 rounds) | **1.0007** | 1.0055 | 1.0008 | 0.98% |
| ctest220 | 1.0023 (17 rounds) | 0.9965 (15 rounds) | 0.9946 (15 rounds) | 1.0006 (17 rounds) | 1.0051 (21 rounds) | 0.9970 (17 rounds) | 0.9955 (19 rounds) | 1.0001 (17 rounds) | **0.9989** | 1.0051 | 1.0062 | 1.40% |
| raddbg | 1.0029 (15 rounds) | 0.9973 (15 rounds) | 0.9994 (15 rounds) | 1.0035 (15 rounds) | 1.0013 (15 rounds) | 0.9981 (15 rounds) | 1.0012 (17 rounds) | 1.0002 (15 rounds) | **1.0005** | 1.0035 | 1.0005 | 0.49% |
| radbin | 1.0017 (23 rounds) | 0.9994 (21 rounds) | 1.0006 (21 rounds) | 1.0005 (21 rounds) | 0.9998 (21 rounds) | 1.0031 (21 rounds) | 1.0046 (23 rounds) | 1.0014 (19 rounds) | **1.0014** | 1.0046 | 0.9997 | 0.69% |
| lnk | 0.9993 (21 rounds) | 1.0055 (23 rounds) | 0.9979 (21 rounds) | 0.9972 (21 rounds) | 1.0008 (21 rounds) | 1.0034 (21 rounds) | 1.0021 (21 rounds) | 0.9980 (21 rounds) | **1.0005** | 1.0055 | 1.0013 | 1.06% |

Within the 1% gate: the slowest placement reads 1.0055.

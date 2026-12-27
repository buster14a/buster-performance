`buster-wf-opt -O2`, head `332d4d833` over its base `399af41b0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ec6cb6b18299ff0f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (21 rounds) | 0.9983 (15 rounds) | 0.9958 (15 rounds) | 0.9982 (15 rounds) | 0.9993 (17 rounds) | 0.9930 (15 rounds) | 0.9985 (17 rounds) | 0.9976 (19 rounds) | **0.9976** | 1.0006 | 0.9980 | 0.77% |
| shell | 1.0034 (17 rounds) | 0.9960 (17 rounds) | 0.9990 (17 rounds) | 1.0001 (15 rounds) | 0.9970 (17 rounds) | 0.9927 (15 rounds) | 0.9976 (15 rounds) | 0.9970 (15 rounds) | **0.9978** | 1.0034 | 1.0017 | 1.73% |
| ctest220 | 1.0000 (19 rounds) | 0.9954 (19 rounds) | 1.0027 (19 rounds) | 0.9991 (19 rounds) | 0.9997 (17 rounds) | 0.9983 (19 rounds) | 0.9991 (19 rounds) | 0.9961 (19 rounds) | **0.9988** | 1.0027 | 1.0006 | 1.95% |

Within the 1% gate: the slowest placement reads 1.0034.

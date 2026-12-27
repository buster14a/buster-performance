`buster-wf-opt -O2`, head `df497fd37` over its base `399af41b0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5683125b4b9f9054`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0032 (15 rounds) | 1.0005 (15 rounds) | 1.0030 (15 rounds) | 0.9999 (15 rounds) | 0.9975 (15 rounds) | 0.9946 (15 rounds) | 1.0017 (15 rounds) | 0.9985 (15 rounds) | **0.9999** | 1.0032 | 0.9994 | 0.67% |
| shell | 1.0025 (17 rounds) | 1.0040 (17 rounds) | 1.0006 (15 rounds) | 1.0014 (17 rounds) | 0.9966 (15 rounds) | 0.9957 (15 rounds) | 1.0012 (17 rounds) | 0.9983 (15 rounds) | **1.0000** | 1.0040 | 0.9990 | 0.80% |
| ctest220 | 1.0145 (first 1.0129) | 1.0147 (first 1.0136) | 0.9988 (19 rounds) | 0.9983 (17 rounds) | 0.9874 (17 rounds) | 0.9997 (19 rounds) | 0.9965 (19 rounds) | 0.9991 (19 rounds) | **1.0011** | 1.0147 | 1.0011 | 0.91% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p0 | 1.0145 | 1.0005 | 0.45% |
| ctest220 at p528 | 1.0147 | 1.0021 | 0.81% |

**Over the 1% gate**: the slowest placement reads 1.0147.

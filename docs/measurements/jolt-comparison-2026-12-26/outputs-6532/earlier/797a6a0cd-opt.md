`buster-wf-opt -O2`, head `797a6a0cd` over its base `399af41b0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `11dfb7f014176ac0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0039 (15 rounds) | 0.9977 (15 rounds) | 1.0009 (15 rounds) | 1.0008 (15 rounds) | 0.9934 (15 rounds) | 0.9949 (17 rounds) | 1.0006 (21 rounds) | 0.9990 (15 rounds) | **0.9989** | 1.0039 | 1.0000 | 0.98% |
| shell | 1.0055 (19 rounds) | 1.0022 (15 rounds) | 1.0009 (15 rounds) | 1.0005 (15 rounds) | 0.9932 (19 rounds) | 0.9959 (15 rounds) | 0.9980 (15 rounds) | 0.9983 (15 rounds) | **0.9993** | 1.0055 | 1.0005 | 0.83% |
| ctest220 | 1.0107 (first 1.0117) | 1.0028 (17 rounds) | 0.9932 (17 rounds) | 0.9961 (17 rounds) | 0.9872 (21 rounds) | 0.9997 (19 rounds) | 1.0008 (19 rounds) | 1.0088 | **0.9999** | 1.0107 | 1.0013 | 0.94% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p0 | 1.0107 | 1.0004 | 0.42% |

**Over the 1% gate**: the slowest placement reads 1.0107.

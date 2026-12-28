`buster-cc`, head `c41950907` over its base `62e879409` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2c641af0a5120ea8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0063 (23 rounds) | 0.9997 (19 rounds) | 0.9937 (17 rounds) | 0.9996 (17 rounds) | 0.9994 (19 rounds) | 0.9991 (17 rounds) | 1.0037 (19 rounds) | 1.0007 (first 1.0128) | **1.0003** | 1.0063 | 1.0009 | 1.88% |
| shell | 0.9987 (17 rounds) | 0.9997 (17 rounds) | 1.0007 (17 rounds) | 0.9988 (19 rounds) | 0.9993 (19 rounds) | 1.0004 (19 rounds) | 0.9984 (17 rounds) | 1.0017 (17 rounds) | **0.9997** | 1.0017 | 1.0018 | 0.55% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p3696 | 1.0007 | 0.9996 | 0.34% |

Within the 1% gate: the slowest placement reads 1.0063.

Compared: base `62e8794096f57ee5b0791f801287604328fbca0b` with the tree `60cc51e638b51543706e53c9bb3c71152702a1a9`, head `c41950907e0b383a47ddff120f4dccf158685022` with the tree `42ff4a7b758efcc4705b8a8fccdee3ce55eaebd5`. The manifest `2c641af0a5120ea8` has the hashes of what was compared.

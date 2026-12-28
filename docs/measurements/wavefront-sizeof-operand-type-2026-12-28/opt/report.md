`buster-opt -O2`, head `c41950907` over its base `62e879409` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `91f44093821f348a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0035 (15 rounds) | 1.0018 (15 rounds) | 1.0010 (15 rounds) | 1.0010 (19 rounds) | 0.9986 (15 rounds) | 1.0007 (15 rounds) | 1.0011 (15 rounds) | 1.0013 (15 rounds) | **1.0011** | 1.0035 | 1.0004 | 0.55% |
| shell | 1.0020 (17 rounds) | 0.9981 (15 rounds) | 1.0002 (15 rounds) | 1.0001 (15 rounds) | 0.9985 (15 rounds) | 1.0022 (15 rounds) | 0.9982 (17 rounds) | 1.0000 (17 rounds) | **0.9999** | 1.0022 | 1.0010 | 0.98% |

Within the 1% gate: the slowest placement reads 1.0035.

Compared: base `62e8794096f57ee5b0791f801287604328fbca0b` with the tree `60cc51e638b51543706e53c9bb3c71152702a1a9`, head `c41950907e0b383a47ddff120f4dccf158685022` with the tree `42ff4a7b758efcc4705b8a8fccdee3ce55eaebd5`. The manifest `91f44093821f348a` has the hashes of what was compared.

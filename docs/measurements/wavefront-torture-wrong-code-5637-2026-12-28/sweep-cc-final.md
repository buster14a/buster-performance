`buster-cc`, head `8c31a30a8` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `77c356a19d42d665`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9997 (15 rounds) | 1.0009 (17 rounds) | 1.0007 (15 rounds) | 0.9997 (15 rounds) | 0.9982 (15 rounds) | 1.0000 (15 rounds) | 0.9981 (15 rounds) | 0.9980 (15 rounds) | **0.9994** | 1.0009 | 0.9986 | 1.23% |
| shell | 1.0003 (17 rounds) | 0.9987 (17 rounds) | 1.0011 (17 rounds) | 1.0006 (15 rounds) | 0.9997 (17 rounds) | 1.0005 (17 rounds) | 1.0009 (17 rounds) | 0.9993 (17 rounds) | **1.0001** | 1.0011 | 1.0016 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0011.

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `8c31a30a8afd34bb3e2342f46ac8e5c557bef917` with the tree `8efffdf857f30fc40dcacfabd1be08565ee0cb27`. The manifest `77c356a19d42d665` has the hashes of what was compared.

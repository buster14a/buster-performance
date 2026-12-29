`buster-cc`, head `bff1619c5` over its base `02fd8c2d1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a1f5f8166d055299`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0043 (17 rounds) | 1.0072 | 1.0077 (first 1.0169) | 1.0106 (first 1.0106) | 1.0019 (15 rounds) | 1.0055 (19 rounds) | 1.0049 (17 rounds) | 1.0035 (15 rounds) | **1.0057** | 1.0106 | 0.9996 | 1.21% |
| shell | 1.0029 (17 rounds) | 1.0048 (first 1.0157) | 1.0053 (19 rounds) | 1.0017 (17 rounds) | 1.0023 (17 rounds) | 1.0055 (21 rounds) | 1.0012 (17 rounds) | 0.9986 (17 rounds) | **1.0028** | 1.0055 | 1.0020 | 1.14% |
| lua33 | 0.9984 (15 rounds) | 1.0075 | 1.0025 (15 rounds) | 1.0034 (15 rounds) | 1.0066 (23 rounds) | 1.0097 | 1.0037 (15 rounds) | 0.9971 (15 rounds) | **1.0036** | 1.0097 | 1.0020 | 0.88% |
| musl1336 | 1.0029 (15 rounds) | 1.0036 (17 rounds) | 1.0085 | 1.0079 | 1.0075 | 1.0070 (23 rounds) | 1.0065 (21 rounds) | 1.0034 (15 rounds) | **1.0059** | 1.0085 | 0.9991 | 0.72% |
| ctest220 | 1.0043 (23 rounds) | 1.0061 (21 rounds) | 1.0038 (23 rounds) | 1.0064 (first 1.0125) | 1.0038 (first 1.0125) | 0.9999 (23 rounds) | 1.0092 | 1.0040 (19 rounds) | **1.0047** | 1.0092 | 1.0044 | 1.45% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1056 | 1.0077 | 1.0012 | 1.15% |
| sqlite3 at p1584 | 1.0106 | 0.9990 | 0.26% |
| shell at p528 | 1.0048 | 0.9994 | 0.80% |
| ctest220 at p1584 | 1.0064 | 1.0039 | 0.79% |
| ctest220 at p2112 | 1.0038 | 1.0068 | 1.08% |

**Over the 1% gate**: the slowest placement reads 1.0106.

Compared: base `02fd8c2d154d92bb54c266b34091fea46ef7d20b` with the tree `9d8da12edb4e76f56cc63659482a2cd0fdb00d96`, head `bff1619c556234fbfedc49fcfa6642a1e399d4d0` with the tree `76c568cf9eef595c5250beef5cbebcc6b161c254`. The manifest `a1f5f8166d055299` has the hashes of what was compared.

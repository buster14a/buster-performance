`buster-opt -O2`, head `940e5be71` over its base `ae2a72ab9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e33d4b8225b5ec30`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0003 (15 rounds) | 1.0002 (15 rounds) | 1.0038 (15 rounds) | 1.0039 (17 rounds) | 1.0029 (15 rounds) | 1.0004 (15 rounds) | 1.0005 (17 rounds) | 1.0009 (15 rounds) | **1.0016** | 1.0039 | 1.0001 | 0.78% |
| shell | 0.9961 (15 rounds) | 1.0010 (15 rounds) | 1.0004 (15 rounds) | 0.9997 (17 rounds) | 1.0030 (15 rounds) | 1.0025 (15 rounds) | 0.9990 (15 rounds) | 1.0028 (17 rounds) | **1.0006** | 1.0030 | 1.0016 | 1.28% |
| lua33 | 0.9993 (15 rounds) | 1.0020 (15 rounds) | 0.9972 (13 rounds) | 0.9982 (15 rounds) | 1.0015 (15 rounds) | 0.9975 (13 rounds) | 0.9991 (15 rounds) | 1.0028 (15 rounds) | **0.9997** | 1.0028 | 1.0015 | 0.70% |
| musl1336 | 1.0058 (21 rounds) | 1.0060 (23 rounds) | 1.0044 (21 rounds) | 0.9935 (15 rounds) | 1.0007 (17 rounds) | 0.9916 (17 rounds) | 0.9917 (17 rounds) | 1.0044 (19 rounds) | **0.9998** | 1.0060 | 0.9993 | 1.25% |
| ctest220 | 1.0075 | 1.0016 (17 rounds) | 0.9977 (19 rounds) | 0.9981 (19 rounds) | 0.9950 (19 rounds) | 0.9926 (17 rounds) | 0.9925 (19 rounds) | 1.0066 | **0.9990** | 1.0075 | 1.0024 | 3.23% |

Within the 1% gate: the slowest placement reads 1.0075.

Compared: base `ae2a72ab943770af56b7a17021971683152c487e` with the tree `16454a8a1d665004e1109f3be2cf9da11e021ea8`, head `940e5be71745512aa53ed668a969084fb1d5bbf8` with the tree `ffa82313b7e9dde7a5a0f5c6cf0d60f88efefb28`. The manifest `e33d4b8225b5ec30` has the hashes of what was compared.

`buster-opt -O2`, head `d3f1ffd62` over its base `f76995792` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4cdda97cdd34b86e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0011 (15 rounds) | 0.9969 (15 rounds) | 1.0025 (15 rounds) | 1.0007 (15 rounds) | 0.9983 (15 rounds) | 0.9985 (15 rounds) | 0.9982 (15 rounds) | 1.0023 (15 rounds) | **0.9998** | 1.0025 | 0.9992 | 0.56% |
| shell | 1.0003 (15 rounds) | 0.9995 (15 rounds) | 0.9998 (15 rounds) | 1.0030 (15 rounds) | 0.9986 (15 rounds) | 1.0032 (15 rounds) | 0.9973 (15 rounds) | 1.0013 (15 rounds) | **1.0004** | 1.0032 | 1.0000 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0032.
evidence result speed buster-opt sqlite3 within 1.0025
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0032
evidence input shell 3c93cce10b411fd2

Compared: base `f76995792952c7bd3fd0cc9cb8de23e4b2696b4f` with the tree `8e811fec6081b02467a15d47551ef4e7b330094e`, head `d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c` with the tree `638c2d3d7b196649e391be1ed5d76b14e36eb2af`. The manifest `4cdda97cdd34b86e` has the hashes of what was compared.
evidence base f76995792952c7bd3fd0cc9cb8de23e4b2696b4f 8e811fec6081b02467a15d47551ef4e7b330094e
evidence head d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c 638c2d3d7b196649e391be1ed5d76b14e36eb2af
evidence program base buster-opt+0 b93d7e23163009af
evidence program base buster-opt+1056 42323eb7bda13b10
evidence program base buster-opt+1584 0b4d5253a51de94e
evidence program base buster-opt+2112 ac87e8cc49e9e28b
evidence program base buster-opt+2640 53fd1a90c74bd896
evidence program base buster-opt+3168 234a79780ebb379d
evidence program base buster-opt+3696 d3966c4426dfaa20
evidence program base buster-opt+528 e93250ce49c33567
evidence program head buster-opt+0 b31e010f9d44cfb3
evidence program head buster-opt+1056 ad5b3d0e728d3c04
evidence program head buster-opt+1584 710c1d4cee41b3dd
evidence program head buster-opt+2112 abb2b24c0d62fd89
evidence program head buster-opt+2640 d99725bd25069eca
evidence program head buster-opt+3168 9e9f2d65b03d6ee1
evidence program head buster-opt+3696 bef83b4d0b3c336c
evidence program head buster-opt+528 c991c88d0304a8d4
evidence end

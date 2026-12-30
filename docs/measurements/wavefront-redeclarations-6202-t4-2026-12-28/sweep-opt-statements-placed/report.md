`buster-opt -O2`, head `faa3403d3` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6d3dd93f3806e3c1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0055 (19 rounds) | 1.0020 (15 rounds) | 1.0011 (15 rounds) | 1.0050 (19 rounds) | 1.0040 (17 rounds) | 1.0041 (15 rounds) | 0.9978 (15 rounds) | 1.0051 (15 rounds) | **1.0031** | 1.0055 | 1.0017 | 1.34% |
| shell | 1.0023 (17 rounds) | 1.0052 (21 rounds) | 1.0015 (15 rounds) | 0.9989 (15 rounds) | 1.0043 (17 rounds) | 1.0064 (23 rounds) | 1.0002 (15 rounds) | 1.0024 (15 rounds) | **1.0026** | 1.0064 | 0.9995 | 0.59% |

Within the 1% gate: the slowest placement reads 1.0064.
evidence result speed buster-opt sqlite3 within 1.0055
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0064
evidence input shell 3c93cce10b411fd2

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `faa3403d3ac9ec8988ed5eb2ab43d55d2a0b9074` with the tree `7743da13de3ff886eb8e17565152b64407224626`. The manifest `6d3dd93f3806e3c1` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head faa3403d3ac9ec8988ed5eb2ab43d55d2a0b9074 7743da13de3ff886eb8e17565152b64407224626
evidence program base buster-opt+0 bdcca1f309f4d284
evidence program base buster-opt+1056 75bfd944147b376f
evidence program base buster-opt+1584 d96ffd0ddf496141
evidence program base buster-opt+2112 20f50e3ff2f56cfa
evidence program base buster-opt+2640 09bda7770024386c
evidence program base buster-opt+3168 62ab19a6739d2543
evidence program base buster-opt+3696 39e809d0bcd1ec69
evidence program base buster-opt+528 4bc3860e5f671a41
evidence program head buster-opt+0 ebb334ec07528e56
evidence program head buster-opt+1056 c00a883feb9933bd
evidence program head buster-opt+1584 d806f19282b9073d
evidence program head buster-opt+2112 7ad0bfef7bd5fbfd
evidence program head buster-opt+2640 27a72bc33b6f0ae2
evidence program head buster-opt+3168 80327bad13419d24
evidence program head buster-opt+3696 de53262df0eb5065
evidence program head buster-opt+528 3c3fed60b58a912c
evidence end

`buster-opt -O2`, head `7ee6e5e27` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8ca38d6a84b44f23`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0011 (15 rounds) | 1.0008 (15 rounds) | 0.9993 (17 rounds) | 0.9983 (15 rounds) | 1.0016 (15 rounds) | 1.0007 (17 rounds) | 0.9998 (15 rounds) | 0.9989 (17 rounds) | **1.0001** | 1.0016 | 0.9998 | 0.59% |
| shell | 0.9985 (17 rounds) | 1.0030 (15 rounds) | 0.9978 | 0.9998 (19 rounds) | 1.0017 (17 rounds) | 1.0015 (19 rounds) | 0.9962 (17 rounds) | 1.0005 (17 rounds) | **0.9999** | 1.0030 | 1.0012 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0030.
evidence result speed buster-opt sqlite3 within 1.0016
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0030
evidence input shell 3c93cce10b411fd2

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `7ee6e5e2700b22ef01a0155941f4ee5790d8a3e4` with the tree `20969b8158efaaf332a445a8c400c391c80e9345`. The manifest `8ca38d6a84b44f23` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head 7ee6e5e2700b22ef01a0155941f4ee5790d8a3e4 20969b8158efaaf332a445a8c400c391c80e9345
evidence program base buster-opt+0 bdcca1f309f4d284
evidence program base buster-opt+1056 75bfd944147b376f
evidence program base buster-opt+1584 d96ffd0ddf496141
evidence program base buster-opt+2112 20f50e3ff2f56cfa
evidence program base buster-opt+2640 09bda7770024386c
evidence program base buster-opt+3168 62ab19a6739d2543
evidence program base buster-opt+3696 39e809d0bcd1ec69
evidence program base buster-opt+528 4bc3860e5f671a41
evidence program head buster-opt+0 1628fb7a93b452a9
evidence program head buster-opt+1056 2b9064036d383908
evidence program head buster-opt+1584 6f67e5dfee099035
evidence program head buster-opt+2112 f1d21ebb0dfa5b8f
evidence program head buster-opt+2640 96cb55c64c4514d5
evidence program head buster-opt+3168 61f9639ced3e056d
evidence program head buster-opt+3696 027879327d5449bb
evidence program head buster-opt+528 673c72b66404304f
evidence end

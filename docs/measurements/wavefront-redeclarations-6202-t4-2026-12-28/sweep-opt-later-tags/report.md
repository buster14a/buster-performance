`buster-opt -O2`, head `097e13554` over its base `b697bdf1d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1e5436b77a4183da`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0027 (17 rounds) | 1.0003 (15 rounds) | 0.9989 (15 rounds) | 1.0040 (17 rounds) | 1.0041 (15 rounds) | 1.0016 (15 rounds) | 0.9986 (15 rounds) | 1.0013 (15 rounds) | **1.0014** | 1.0041 | 0.9993 | 0.61% |
| shell | 1.0044 (17 rounds) | 0.9997 (15 rounds) | 0.9994 (15 rounds) | 0.9993 (19 rounds) | 1.0027 (17 rounds) | 1.0014 (17 rounds) | 1.0005 (17 rounds) | 0.9998 (15 rounds) | **1.0009** | 1.0044 | 0.9999 | 1.17% |

Within the 1% gate: the slowest placement reads 1.0044.
evidence result speed buster-opt sqlite3 within 1.0041
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0044
evidence input shell 3c93cce10b411fd2

Compared: base `b697bdf1d6cd04f865f5edf4ebee26f49ac8a800` with the tree `f2e1141c64a55702d33182dac0402e3c1351b231`, head `097e13554ebeebbb0b2abf34159db3792bd2e3b8` with the tree `73f958184c530c183d0ce771522e82298ff4235d`. The manifest `1e5436b77a4183da` has the hashes of what was compared.
evidence base b697bdf1d6cd04f865f5edf4ebee26f49ac8a800 f2e1141c64a55702d33182dac0402e3c1351b231
evidence head 097e13554ebeebbb0b2abf34159db3792bd2e3b8 73f958184c530c183d0ce771522e82298ff4235d
evidence program base buster-opt+0 44cc827274d46963
evidence program base buster-opt+1056 f394a86f00fd315c
evidence program base buster-opt+1584 b9292318e70c647c
evidence program base buster-opt+2112 c847bb89e31c051f
evidence program base buster-opt+2640 f85b6fa4d342c5f7
evidence program base buster-opt+3168 2e1d4323c30db87d
evidence program base buster-opt+3696 3f1dc0d1541de358
evidence program base buster-opt+528 cab83c285fc22d04
evidence program head buster-opt+0 f8568653efaccd5a
evidence program head buster-opt+1056 c8793ffdaa6182ef
evidence program head buster-opt+1584 118f7ee10b65854e
evidence program head buster-opt+2112 507823d9acde21ee
evidence program head buster-opt+2640 02e1f955bdb4ef95
evidence program head buster-opt+3168 11877fd86ff8b22f
evidence program head buster-opt+3696 e8f5b961928f7c3e
evidence program head buster-opt+528 682d1460ff946609
evidence end

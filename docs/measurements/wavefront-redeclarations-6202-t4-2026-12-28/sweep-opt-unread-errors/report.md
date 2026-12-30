`buster-opt -O2`, head `c944b513e` over its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ab585c9ad5af84e4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9970 (15 rounds) | 0.9977 (13 rounds) | 0.9936 (15 rounds) | 1.0000 (15 rounds) | 1.0027 (15 rounds) | 0.9976 (15 rounds) | 0.9944 (15 rounds) | 0.9997 (21 rounds) | **0.9978** | 1.0027 | 0.9992 | 0.81% |
| shell | 0.9999 (15 rounds) | 1.0041 (15 rounds) | 0.9891 (15 rounds) | 1.0037 (15 rounds) | 0.9997 (19 rounds) | 0.9990 (19 rounds) | 0.9956 (21 rounds) | 1.0034 (19 rounds) | **0.9993** | 1.0041 | 1.0008 | 0.86% |

Within the 1% gate: the slowest placement reads 1.0041.
evidence result speed buster-opt sqlite3 within 1.0027
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0041
evidence input shell 3c93cce10b411fd2

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `c944b513e8f0b8d801bfd9d68612b54b4352b175` with the tree `c2e51e0b49eb6fc55371eee9b058f917eb8a1a38`. The manifest `ab585c9ad5af84e4` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head c944b513e8f0b8d801bfd9d68612b54b4352b175 c2e51e0b49eb6fc55371eee9b058f917eb8a1a38
evidence program base buster-opt+0 9d3679642c6ebe7d
evidence program base buster-opt+1056 b7a4545b41a0b48b
evidence program base buster-opt+1584 02e47ba1cdbcb17f
evidence program base buster-opt+2112 3457298537fab172
evidence program base buster-opt+2640 0bd8a2ab47175e3e
evidence program base buster-opt+3168 2edad8c9e8dc2c64
evidence program base buster-opt+3696 90551ba9143512e4
evidence program base buster-opt+528 ddffe56c1d81f4f8
evidence program head buster-opt+0 342a9aedc25384a1
evidence program head buster-opt+1056 432139aa2f9bb08e
evidence program head buster-opt+1584 1aa459e589c2cc44
evidence program head buster-opt+2112 cbe057afc1780fe1
evidence program head buster-opt+2640 f6619db83f6c31da
evidence program head buster-opt+3168 4408b1d0b0bf6696
evidence program head buster-opt+3696 2fd2ac66f436d5d0
evidence program head buster-opt+528 13535736ee7e98f6
evidence end

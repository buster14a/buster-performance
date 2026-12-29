`buster-opt -O2`, head `f91b2af45` over its base `622abbfeb` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d48e1f1a7cdcf48f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (17 rounds) | 1.0026 (19 rounds) | 0.9962 (15 rounds) | 0.9980 (15 rounds) | 1.0027 (15 rounds) | 0.9998 (15 rounds) | 1.0009 (15 rounds) | 0.9987 (15 rounds) | **0.9998** | 1.0027 | 1.0003 | 0.72% |
| shell | 0.9981 (19 rounds) | 1.0006 (17 rounds) | 0.9982 (17 rounds) | 1.0020 (17 rounds) | 1.0020 (17 rounds) | 0.9979 (15 rounds) | 0.9968 (17 rounds) | 1.0023 (15 rounds) | **0.9998** | 1.0023 | 0.9998 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0027.
evidence result speed buster-opt sqlite3 within 1.0027
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0023
evidence input shell 3c93cce10b411fd2

Compared: base `622abbfeb5128eabb0e54570dde13e2820357db4` with the tree `f82882aef775144ae83d296bf012e737fcfd15c6`, head `f91b2af45211a635b5c5b1077adf0950a5e10495` with the tree `2a9a7071049c0bb108f750d4cc799183cd1abfcb`. The manifest `d48e1f1a7cdcf48f` has the hashes of what was compared.
evidence base 622abbfeb5128eabb0e54570dde13e2820357db4 f82882aef775144ae83d296bf012e737fcfd15c6
evidence head f91b2af45211a635b5c5b1077adf0950a5e10495 2a9a7071049c0bb108f750d4cc799183cd1abfcb
evidence program base buster-opt+0 83f615924cd3ffca
evidence program base buster-opt+1056 1a31774f739e7e85
evidence program base buster-opt+1584 13d9b43d0cc05ca2
evidence program base buster-opt+2112 e2fb9ba2dbbd2d23
evidence program base buster-opt+2640 1063dfa6d9f7731d
evidence program base buster-opt+3168 e00655f1c675061e
evidence program base buster-opt+3696 d44b37d0aaed0edb
evidence program base buster-opt+528 00fdd192c4051fa9
evidence program head buster-opt+0 3f0e80737eccb2a7
evidence program head buster-opt+1056 13632ae80cdbe996
evidence program head buster-opt+1584 6601f40b07ec9156
evidence program head buster-opt+2112 b1f8b899e7208471
evidence program head buster-opt+2640 24455d3b9655e01d
evidence program head buster-opt+3168 749c6f7b40d66f4b
evidence program head buster-opt+3696 a59360704c9377cd
evidence program head buster-opt+528 0959f4cf7f45dd38
evidence end

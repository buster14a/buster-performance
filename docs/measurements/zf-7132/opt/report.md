`buster-opt -O2`, head `e93c1818d` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `385870e8803a330f`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (15 rounds) | 1.0041 (15 rounds) | 1.0066 (21 rounds) | 1.0025 (15 rounds) | 1.0071 (first 1.0120) | 1.0084 | 1.0066 (21 rounds) | 1.0049 (17 rounds) | **1.0050** | 1.0084 | 0.9984 | 1.04% |
| shell | 1.0007 (15 rounds) | 1.0024 (15 rounds) | 1.0036 (15 rounds) | 1.0034 (15 rounds) | 1.0076 | 1.0089 | 1.0064 (21 rounds) | 1.0064 (21 rounds) | **1.0049** | 1.0089 | 0.9987 | 1.56% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p2112 | 1.0071 | 1.0005 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0089.
evidence result speed buster-opt sqlite3 within 1.0084
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0089
evidence input shell 3c93cce10b411fd2

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `e93c1818d72d962875b7aa48611120075242838c` with the tree `3a56904c78b033857509eff90a3ce4f549974eab`. The manifest `385870e8803a330f` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head e93c1818d72d962875b7aa48611120075242838c 3a56904c78b033857509eff90a3ce4f549974eab
evidence program base buster-opt+0 124437a3a7723a4b
evidence program base buster-opt+1056 d697c279e3635809
evidence program base buster-opt+1584 53d18711cf9a9a30
evidence program base buster-opt+2112 26cfba5a1fc72159
evidence program base buster-opt+2640 227414645d7795bd
evidence program base buster-opt+3168 562f5d8ea3717d8b
evidence program base buster-opt+3696 0f1941d9f14b228b
evidence program base buster-opt+528 dad610ac0aa7f492
evidence program head buster-opt+0 121af5afeaa05461
evidence program head buster-opt+1056 4f2fc42c0a3968fa
evidence program head buster-opt+1584 f099815dac054dfa
evidence program head buster-opt+2112 5672b6e6f79876c9
evidence program head buster-opt+2640 47628a05f0e7e415
evidence program head buster-opt+3168 0919a3ab3b1aa5de
evidence program head buster-opt+3696 c2f19ff77d00116d
evidence program head buster-opt+528 ef9c0fab660e0ad3
evidence end

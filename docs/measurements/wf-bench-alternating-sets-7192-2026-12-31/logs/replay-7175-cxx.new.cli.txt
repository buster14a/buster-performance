`buster-cxx`, head `ac52e07e3` over its base `c9adeb9f2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f30f6dbd192e80f6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9960 (17 rounds) | 1.0064 (21 rounds) | 1.0026 (17 rounds) | 1.0004 (17 rounds) | 0.9995 (17 rounds) | 1.0040 (17 rounds) | 0.9996 (15 rounds) | 0.9966 (17 rounds) | **1.0006** | 1.0064 | 1.0013 | 0.85% |

Within the 1% gate: the slowest placement reads 1.0064.
evidence result speed buster-cxx headers within 1.0064

Compared: base `c9adeb9f2c1f3def845899feedc1a13e6240c6c9` with the tree `402506a04786e410a07c3542674b1b97892f545f`, head `ac52e07e3a4cff538533e79e7edf77ee4217f731` with the tree `9f3844b542658e6712a9702e11cccdbb8092f9b1`. The manifest `f30f6dbd192e80f6` has the hashes of what was compared.
evidence base c9adeb9f2c1f3def845899feedc1a13e6240c6c9 402506a04786e410a07c3542674b1b97892f545f
evidence head ac52e07e3a4cff538533e79e7edf77ee4217f731 9f3844b542658e6712a9702e11cccdbb8092f9b1
evidence program base buster-cxx+0 15752b6bedb48df5
evidence program base buster-cxx+1056 792133ee8ee930be
evidence program base buster-cxx+1584 462ceef85e1b9e32
evidence program base buster-cxx+2112 b6829211e4e0e37b
evidence program base buster-cxx+2640 b8b0f1b2765478a1
evidence program base buster-cxx+3168 f301f0ffd8bfa90a
evidence program base buster-cxx+3696 cfbce2ee507234dc
evidence program base buster-cxx+528 83fcab350109a46a
evidence program head buster-cxx+0 23f07edba5775342
evidence program head buster-cxx+1056 5e98ca9c7c3683ab
evidence program head buster-cxx+1584 081bed8c49d58f52
evidence program head buster-cxx+2112 4e5f53be9b190f86
evidence program head buster-cxx+2640 81e68b184c26fee3
evidence program head buster-cxx+3168 40b0e2ee829cf41b
evidence program head buster-cxx+3696 6c3001cdc5840558
evidence program head buster-cxx+528 e12b19c2ea18303d
evidence end

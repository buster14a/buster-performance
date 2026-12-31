`buster-opt -O2`, head `781cb14f4` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b31f54f1d49db013`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9987 (15 rounds) | 0.9991 (15 rounds) | 0.9987 (15 rounds) | 1.0035 (15 rounds) | 1.0042 (15 rounds) | 1.0005 (15 rounds) | 1.0001 (15 rounds) | 1.0012 (15 rounds) | **1.0008** | 1.0042 | 0.9994 | 1.25% |
| shell | 0.9976 (15 rounds) | 1.0000 (15 rounds) | 0.9991 (15 rounds) | 0.9996 (15 rounds) | 1.0030 (15 rounds) | 1.0004 (17 rounds) | 1.0012 (15 rounds) | 0.9988 (15 rounds) | **1.0000** | 1.0030 | 1.0002 | 0.84% |

Within the 1% gate: the slowest placement reads 1.0042.
evidence result speed buster-opt sqlite3 within 1.0042
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0030
evidence input shell 3c93cce10b411fd2

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `781cb14f4731cefa0b5438980f43d503010f2fae` with the tree `3811b6caf3981a73c42cda8398527de3718affd0`. The manifest `b31f54f1d49db013` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 781cb14f4731cefa0b5438980f43d503010f2fae 3811b6caf3981a73c42cda8398527de3718affd0
evidence program base buster-opt+0 124437a3a7723a4b
evidence program base buster-opt+1056 d697c279e3635809
evidence program base buster-opt+1584 53d18711cf9a9a30
evidence program base buster-opt+2112 26cfba5a1fc72159
evidence program base buster-opt+2640 227414645d7795bd
evidence program base buster-opt+3168 562f5d8ea3717d8b
evidence program base buster-opt+3696 0f1941d9f14b228b
evidence program base buster-opt+528 dad610ac0aa7f492
evidence program head buster-opt+0 3bd7adc690da4ebd
evidence program head buster-opt+1056 6aceacbbd9d7950b
evidence program head buster-opt+1584 bc2bb341178bf785
evidence program head buster-opt+2112 7d09d9b89a3af83f
evidence program head buster-opt+2640 1b6c2d59ce5eb717
evidence program head buster-opt+3168 0ae41f78292bdbc6
evidence program head buster-opt+3696 8d7d39b05af2e13e
evidence program head buster-opt+528 29d4a84934a36be6
evidence end

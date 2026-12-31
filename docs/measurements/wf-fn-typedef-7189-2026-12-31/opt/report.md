`buster-opt -O2`, head `568b88839` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `43c0f695183f74a6`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0020 (15 rounds) | 1.0005 (15 rounds) | 0.9949 (15 rounds) | 0.9983 (15 rounds) | 1.0024 (15 rounds) | 1.0037 (15 rounds) | 0.9997 (15 rounds) | 1.0003 (15 rounds) | **1.0002** | 1.0037 | 0.9989 | 0.68% |
| shell | 1.0005 (15 rounds) | 1.0004 (15 rounds) | 0.9997 (15 rounds) | 0.9987 (15 rounds) | 1.0044 (17 rounds) | 1.0071 (23 rounds) | 1.0008 (17 rounds) | 0.9998 (15 rounds) | **1.0014** | 1.0071 | 0.9990 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0071.
evidence result speed buster-opt sqlite3 within 1.0037
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0071
evidence input shell 3c93cce10b411fd2

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `568b888390cff6a3113e5a4d90513ba392dd3518` with the tree `72e9de5e502e42066eb3868609298cf12bf44b24`. The manifest `43c0f695183f74a6` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 568b888390cff6a3113e5a4d90513ba392dd3518 72e9de5e502e42066eb3868609298cf12bf44b24
evidence program base buster-opt+0 124437a3a7723a4b
evidence program base buster-opt+1056 d697c279e3635809
evidence program base buster-opt+1584 53d18711cf9a9a30
evidence program base buster-opt+2112 26cfba5a1fc72159
evidence program base buster-opt+2640 227414645d7795bd
evidence program base buster-opt+3168 562f5d8ea3717d8b
evidence program base buster-opt+3696 0f1941d9f14b228b
evidence program base buster-opt+528 dad610ac0aa7f492
evidence program head buster-opt+0 9552f1dc5f7b7d31
evidence program head buster-opt+1056 e47430d38b6eebdd
evidence program head buster-opt+1584 c7c55261e95ac552
evidence program head buster-opt+2112 fb20a2e400105b38
evidence program head buster-opt+2640 aa31d59b693466ea
evidence program head buster-opt+3168 2b17b99d7a6ecc28
evidence program head buster-opt+3696 6b3754668d6eba17
evidence program head buster-opt+528 ba063f81ee065967
evidence end

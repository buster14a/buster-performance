`buster-cc`, head `781cb14f4` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7ece53a98ab9778e`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (15 rounds) | 0.9941 (15 rounds) | 0.9996 (15 rounds) | 0.9994 (15 rounds) | 0.9980 (15 rounds) | 0.9958 (15 rounds) | 0.9990 (15 rounds) | 0.9969 (15 rounds) | **0.9980** | 1.0007 | 1.0005 | 0.81% |
| shell | 1.0007 (17 rounds) | 0.9971 (17 rounds) | 0.9991 (17 rounds) | 1.0001 (17 rounds) | 1.0025 (17 rounds) | 0.9935 (17 rounds) | 0.9981 (17 rounds) | 0.9985 (17 rounds) | **0.9987** | 1.0025 | 1.0007 | 1.24% |

Within the 1% gate: the slowest placement reads 1.0025.
evidence result speed buster-cc sqlite3 within 1.0007
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0025
evidence input shell 3c93cce10b411fd2

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `781cb14f4731cefa0b5438980f43d503010f2fae` with the tree `3811b6caf3981a73c42cda8398527de3718affd0`. The manifest `7ece53a98ab9778e` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 781cb14f4731cefa0b5438980f43d503010f2fae 3811b6caf3981a73c42cda8398527de3718affd0
evidence program base buster-cc+0 b9dc21439f44fd0f
evidence program base buster-cc+1056 441ecfa62874660f
evidence program base buster-cc+1584 beec4fbfff73369c
evidence program base buster-cc+2112 928a3b877337a6bd
evidence program base buster-cc+2640 81aaead5481dde06
evidence program base buster-cc+3168 4da0249fd2dc14d0
evidence program base buster-cc+3696 03eb5926e2fb5d11
evidence program base buster-cc+528 24b6a133f0c399a9
evidence program head buster-cc+0 af12836eac7bb339
evidence program head buster-cc+1056 e154921a90bd981f
evidence program head buster-cc+1584 0f6123a7dd681f03
evidence program head buster-cc+2112 1721d5f7c3736344
evidence program head buster-cc+2640 d9683d4febbbfc00
evidence program head buster-cc+3168 994709e08c76d2e0
evidence program head buster-cc+3696 49e9983a1b55e30b
evidence program head buster-cc+528 76202dc55dd373bc
evidence end

`buster-cc`, head `7e25be32e` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9055c813f7061267`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0001 (15 rounds) | 0.9979 (15 rounds) | 0.9990 (15 rounds) | 1.0038 (15 rounds) | 1.0021 (15 rounds) | 1.0090 | 0.9979 (17 rounds) | 1.0004 (15 rounds) | **1.0013** | 1.0090 | 0.9988 | 0.98% |
| shell | 0.9989 (17 rounds) | 0.9986 (15 rounds) | 0.9994 (17 rounds) | 1.0008 (17 rounds) | 0.9978 (17 rounds) | 1.0023 (17 rounds) | 1.0006 (17 rounds) | 0.9982 (17 rounds) | **0.9996** | 1.0023 | 1.0002 | 0.97% |

Within the 1% gate: the slowest placement reads 1.0090.
evidence result speed buster-cc sqlite3 within 1.0090
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0023
evidence input shell 3c93cce10b411fd2

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `7e25be32eb917d3e3e140e0ab957dbaf8658cc19` with the tree `497619aaf05dee84bc045166265e3c29b429d934`. The manifest `9055c813f7061267` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 7e25be32eb917d3e3e140e0ab957dbaf8658cc19 497619aaf05dee84bc045166265e3c29b429d934
evidence program base buster-cc+0 b9dc21439f44fd0f
evidence program base buster-cc+1056 441ecfa62874660f
evidence program base buster-cc+1584 beec4fbfff73369c
evidence program base buster-cc+2112 928a3b877337a6bd
evidence program base buster-cc+2640 81aaead5481dde06
evidence program base buster-cc+3168 4da0249fd2dc14d0
evidence program base buster-cc+3696 03eb5926e2fb5d11
evidence program base buster-cc+528 24b6a133f0c399a9
evidence program head buster-cc+0 2ce1673a46a70068
evidence program head buster-cc+1056 c76542fccd400fae
evidence program head buster-cc+1584 09bb75986600574f
evidence program head buster-cc+2112 ef62f43e79b01552
evidence program head buster-cc+2640 b55c48625a3e0def
evidence program head buster-cc+3168 2cfe5c003084b7c1
evidence program head buster-cc+3696 2ec572f19af895aa
evidence program head buster-cc+528 3015571ef3e08a0a
evidence end

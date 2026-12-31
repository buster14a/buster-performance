`buster-opt -O2`, head `7e25be32e` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7ba8c14468e2960c`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9997 (15 rounds) | 0.9984 (15 rounds) | 0.9985 (15 rounds) | 0.9984 (15 rounds) | 1.0035 (15 rounds) | 1.0022 (15 rounds) | 1.0025 (15 rounds) | 1.0009 (15 rounds) | **1.0005** | 1.0035 | 1.0000 | 0.61% |
| shell | 1.0028 (15 rounds) | 1.0024 (15 rounds) | 0.9997 (15 rounds) | 0.9987 (15 rounds) | 0.9998 (15 rounds) | 0.9998 (15 rounds) | 1.0001 (15 rounds) | 0.9991 (15 rounds) | **1.0003** | 1.0028 | 1.0002 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0035.
evidence result speed buster-opt sqlite3 within 1.0035
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0028
evidence input shell 3c93cce10b411fd2

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `7e25be32eb917d3e3e140e0ab957dbaf8658cc19` with the tree `497619aaf05dee84bc045166265e3c29b429d934`. The manifest `7ba8c14468e2960c` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 7e25be32eb917d3e3e140e0ab957dbaf8658cc19 497619aaf05dee84bc045166265e3c29b429d934
evidence program base buster-opt+0 124437a3a7723a4b
evidence program base buster-opt+1056 d697c279e3635809
evidence program base buster-opt+1584 53d18711cf9a9a30
evidence program base buster-opt+2112 26cfba5a1fc72159
evidence program base buster-opt+2640 227414645d7795bd
evidence program base buster-opt+3168 562f5d8ea3717d8b
evidence program base buster-opt+3696 0f1941d9f14b228b
evidence program base buster-opt+528 dad610ac0aa7f492
evidence program head buster-opt+0 518fb00fdf5e3cb4
evidence program head buster-opt+1056 e0571b1c568d2f28
evidence program head buster-opt+1584 de8249daf82d6ae3
evidence program head buster-opt+2112 36054f8ecb8cdd61
evidence program head buster-opt+2640 000e71aa9b8ce4f6
evidence program head buster-opt+3168 dec819596603a7e5
evidence program head buster-opt+3696 4e8ae7136ba59608
evidence program head buster-opt+528 cffb6f0ce5fb7764
evidence end

`buster-opt -O2`, head `dbf324bd7` over its base `02060f956` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7a5c51afbdb60054`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (15 rounds) | 1.0004 (15 rounds) | 1.0003 (15 rounds) | 0.9981 (15 rounds) | 1.0024 (15 rounds) | 1.0044 (15 rounds) | 0.9985 (13 rounds) | 1.0007 (15 rounds) | **1.0007** | 1.0044 | 0.9991 | 0.84% |
| shell | 0.9987 (15 rounds) | 0.9991 (15 rounds) | 0.9980 (15 rounds) | 1.0021 (15 rounds) | 1.0022 (15 rounds) | 1.0033 (17 rounds) | 1.0004 (15 rounds) | 1.0035 (15 rounds) | **1.0009** | 1.0035 | 0.9996 | 0.47% |

Within the 1% gate: the slowest placement reads 1.0044.
evidence result speed buster-opt sqlite3 within 1.0044
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0035
evidence input shell 3c93cce10b411fd2

Compared: base `02060f956f6a64a779051e7b1e56303e1c5967dc` with the tree `497619aaf05dee84bc045166265e3c29b429d934`, head `dbf324bd74e1381634de91d6c475f3bfa297c8cf` with the tree `c3f9d7e527ddd428c03e4907e1dddab9ba755623`. The manifest `7a5c51afbdb60054` has the hashes of what was compared.
evidence base 02060f956f6a64a779051e7b1e56303e1c5967dc 497619aaf05dee84bc045166265e3c29b429d934
evidence head dbf324bd74e1381634de91d6c475f3bfa297c8cf c3f9d7e527ddd428c03e4907e1dddab9ba755623
evidence program base buster-opt+0 518fb00fdf5e3cb4
evidence program base buster-opt+1056 e0571b1c568d2f28
evidence program base buster-opt+1584 de8249daf82d6ae3
evidence program base buster-opt+2112 36054f8ecb8cdd61
evidence program base buster-opt+2640 000e71aa9b8ce4f6
evidence program base buster-opt+3168 dec819596603a7e5
evidence program base buster-opt+3696 4e8ae7136ba59608
evidence program base buster-opt+528 cffb6f0ce5fb7764
evidence program head buster-opt+0 30c88809e0738215
evidence program head buster-opt+1056 bd912fbedc1483dc
evidence program head buster-opt+1584 6a9d8d65c29e9b20
evidence program head buster-opt+2112 6b25dedbc21fd809
evidence program head buster-opt+2640 1f8c505477d7ceef
evidence program head buster-opt+3168 854b43e411081814
evidence program head buster-opt+3696 6f3dc3b9c4addc4a
evidence program head buster-opt+528 d0240fd72e520e9e
evidence end

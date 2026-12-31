`buster-opt -O2`, head `3ac0a3a22` over its base `656b6944d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `57a4b3b04be26954`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0019 (15 rounds) | 0.9962 (23 rounds) | 0.9999 (15 rounds) | 0.9942 (15 rounds) | 0.9975 (15 rounds) | 0.9999 (15 rounds) | 0.9982 (17 rounds) | 0.9992 (15 rounds) | **0.9984** | 1.0019 | 1.0007 | 0.74% |
| shell | 1.0018 (15 rounds) | 1.0002 (15 rounds) | 1.0023 (15 rounds) | 0.9970 (15 rounds) | 1.0007 (15 rounds) | 1.0003 (15 rounds) | 1.0007 (15 rounds) | 1.0000 (15 rounds) | **1.0004** | 1.0023 | 1.0001 | 0.72% |
| lua33 | 1.0034 (15 rounds) | 0.9985 (15 rounds) | 1.0023 (15 rounds) | 0.9999 (15 rounds) | 1.0002 (15 rounds) | 0.9985 (15 rounds) | 0.9999 (15 rounds) | 1.0048 (15 rounds) | **1.0009** | 1.0048 | 1.0018 | 0.81% |
| musl1336 | 1.0080 | 0.9992 (17 rounds) | 0.9997 (17 rounds) | 0.9994 (17 rounds) | 1.0040 (19 rounds) | 1.0028 (17 rounds) | 0.9978 (17 rounds) | 1.0015 (17 rounds) | **1.0016** | 1.0080 | 0.9993 | 1.31% |
| ctest220 | 1.0021 (17 rounds) | 1.0009 (17 rounds) | 1.0021 (17 rounds) | 1.0021 (17 rounds) | 0.9980 (17 rounds) | 1.0033 (17 rounds) | 1.0002 (17 rounds) | 1.0028 (17 rounds) | **1.0014** | 1.0033 | 1.0033 | 1.06% |

Within the 1% gate: the slowest placement reads 1.0080.
evidence result speed buster-opt sqlite3 within 1.0019
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0023
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0048
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0080
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0033
evidence input ctest220 0b1828ccf6750458

Compared: base `656b6944d83a206bc11fa592f68f3c77a927a0eb` with the tree `8a3c6b1951be13371e55a6f385f84924114c869f`, head `3ac0a3a22567da3e601326539ffbd043a49c73f1` with the tree `fe8e54aa81832ffaefe48c7067d21126ac8054e8`. The manifest `57a4b3b04be26954` has the hashes of what was compared.
evidence base 656b6944d83a206bc11fa592f68f3c77a927a0eb 8a3c6b1951be13371e55a6f385f84924114c869f
evidence head 3ac0a3a22567da3e601326539ffbd043a49c73f1 fe8e54aa81832ffaefe48c7067d21126ac8054e8
evidence program base buster-opt+0 f0cbc32d4dbcfc88
evidence program base buster-opt+1056 f68569ec42994c2f
evidence program base buster-opt+1584 5d2792389659b410
evidence program base buster-opt+2112 471607903f898f98
evidence program base buster-opt+2640 efd2a964d8b26f4f
evidence program base buster-opt+3168 f59443d39cead041
evidence program base buster-opt+3696 0c78125079325975
evidence program base buster-opt+528 2da8170ec8d56caf
evidence program head buster-opt+0 696f592aca9833be
evidence program head buster-opt+1056 45353e50de8e3d58
evidence program head buster-opt+1584 30228224806c9518
evidence program head buster-opt+2112 7ce90b3adc5497f2
evidence program head buster-opt+2640 9e70c86825113fbe
evidence program head buster-opt+3168 d75186878585e819
evidence program head buster-opt+3696 c63237042dfbdc7c
evidence program head buster-opt+528 110a52a381888d9d
evidence end

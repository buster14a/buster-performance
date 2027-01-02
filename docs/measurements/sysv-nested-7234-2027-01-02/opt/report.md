`buster-opt -O2`, head `ee169e2be` over its base `aaa67368e` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `eba1ad0f8ead7daf`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (15 rounds) | 0.9956 (15 rounds) | 0.9998 (15 rounds) | 0.9967 (15 rounds) | 0.9993 (15 rounds) | 0.9995 (15 rounds) | 1.0011 (15 rounds) | 1.0038 (15 rounds) | **0.9996** | 1.0038 | 0.9995 | 0.94% |
| shell | 1.0026 (15 rounds) | 0.9989 (15 rounds) | 1.0000 (15 rounds) | 1.0024 (15 rounds) | 1.0001 (15 rounds) | 1.0024 (17 rounds) | 0.9992 (15 rounds) | 1.0020 (15 rounds) | **1.0010** | 1.0026 | 1.0001 | 0.66% |

Within the 1% gate: the slowest placement reads 1.0038.
evidence result speed buster-opt sqlite3 within 1.0038
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0026
evidence input shell 3c93cce10b411fd2

Compared: base `aaa67368e87d18788a44061aef8bbfd421d63b2f` with the tree `0346dd61a67f1a98477975d078cfbd5ff2b5a129`, head `ee169e2be203729eae7a989ca58ec4841bc5cf0f` with the tree `fc5a61f02ab2d021e0a71fb58785a4d24afbd9f9`. The manifest `eba1ad0f8ead7daf` has the hashes of what was compared.
evidence base aaa67368e87d18788a44061aef8bbfd421d63b2f 0346dd61a67f1a98477975d078cfbd5ff2b5a129
evidence head ee169e2be203729eae7a989ca58ec4841bc5cf0f fc5a61f02ab2d021e0a71fb58785a4d24afbd9f9
evidence program base buster-opt+0 bdf7aa0ef23a2ef7
evidence program base buster-opt+1056 a5b33e1d0fe3ed30
evidence program base buster-opt+1584 dcff8b9be44d9f93
evidence program base buster-opt+2112 b63630ba07d7e006
evidence program base buster-opt+2640 70ccbecb9fe6f98b
evidence program base buster-opt+3168 c3bc42da894c4df6
evidence program base buster-opt+3696 a9c4ada5b5a47bfa
evidence program base buster-opt+528 27cd21c1cc462248
evidence program head buster-opt+0 09147e100980628b
evidence program head buster-opt+1056 ea59ba361c8f2abf
evidence program head buster-opt+1584 3fe51e32caed8c0b
evidence program head buster-opt+2112 404284550e2ecc58
evidence program head buster-opt+2640 752e160b0e26360a
evidence program head buster-opt+3168 3dcc18c9feef76db
evidence program head buster-opt+3696 e6298227bf0c8a22
evidence program head buster-opt+528 6a1193a13a152d72
evidence end

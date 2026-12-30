`buster-cc`, head `8f122a66a` over its base `f821eb1cf` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b2f5c5046e8bdc39`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (17 rounds) | 1.0015 (17 rounds) | 1.0008 (17 rounds) | 1.0003 (17 rounds) | 1.0000 (17 rounds) | 1.0024 (17 rounds) | 1.0028 (17 rounds) | 1.0014 (17 rounds) | **1.0012** | 1.0028 | 0.9993 | 0.53% |
| shell | 0.9978 (17 rounds) | 0.9995 (17 rounds) | 1.0013 (17 rounds) | 1.0016 (15 rounds) | 1.0003 (17 rounds) | 1.0017 (17 rounds) | 0.9991 (17 rounds) | 1.0016 (17 rounds) | **1.0004** | 1.0017 | 1.0022 | 0.71% |
| lua33 | 1.0024 (15 rounds) | 1.0015 (15 rounds) | 1.0055 (19 rounds) | 0.9988 (15 rounds) | 0.9975 (17 rounds) | 1.0010 (15 rounds) | 1.0019 (15 rounds) | 0.9977 (17 rounds) | **1.0008** | 1.0055 | 1.0017 | 0.69% |
| musl1336 | 0.9957 (17 rounds) | 0.9969 (15 rounds) | 1.0008 (19 rounds) | 1.0047 (15 rounds) | 0.9965 (15 rounds) | 0.9984 (17 rounds) | 1.0031 (15 rounds) | 1.0009 (15 rounds) | **0.9996** | 1.0047 | 1.0005 | 0.76% |
| ctest220 | 1.0016 (17 rounds) | 0.9989 (19 rounds) | 1.0020 (19 rounds) | 0.9995 (17 rounds) | 1.0041 (19 rounds) | 1.0016 (17 rounds) | 0.9956 (17 rounds) | 0.9994 (19 rounds) | **1.0003** | 1.0041 | 1.0096 | 1.39% |

Within the 1% gate: the slowest placement reads 1.0055.
evidence result speed buster-cc sqlite3 within 1.0028
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0017
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0055
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0047
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0041
evidence input ctest220 0b1828ccf6750458

Compared: base `f821eb1cf0af300901154e65caa027c94d44115e` with the tree `66cc2a03c3208e362548d6161ecf3067ca230330`, head `8f122a66aa8d414c40c43532d1baf67baa10a693` with the tree `a7e07d11f0b31aed7aad5bf38be97712ed6db052`. The manifest `b2f5c5046e8bdc39` has the hashes of what was compared.
evidence base f821eb1cf0af300901154e65caa027c94d44115e 66cc2a03c3208e362548d6161ecf3067ca230330
evidence head 8f122a66aa8d414c40c43532d1baf67baa10a693 a7e07d11f0b31aed7aad5bf38be97712ed6db052
evidence program base buster-cc+0 4c0e708b8a68389f
evidence program base buster-cc+1056 c0dfa3d9d0983e73
evidence program base buster-cc+1584 25dca84975067aa9
evidence program base buster-cc+2112 832b347d743ad208
evidence program base buster-cc+2640 704afd0f86249a6d
evidence program base buster-cc+3168 408325c8115ded96
evidence program base buster-cc+3696 9811d324787a7238
evidence program base buster-cc+528 70d63f50576598a2
evidence program head buster-cc+0 2aef43c06e16478c
evidence program head buster-cc+1056 9eb3ca4e4a15bfd2
evidence program head buster-cc+1584 0226420e796ff3f3
evidence program head buster-cc+2112 8d2b0632a8df7378
evidence program head buster-cc+2640 64cd86c22f865106
evidence program head buster-cc+3168 b6a70b6ff4c630f6
evidence program head buster-cc+3696 c524cc8edafb8956
evidence program head buster-cc+528 f62d1cc6ec9cd0e2
evidence end

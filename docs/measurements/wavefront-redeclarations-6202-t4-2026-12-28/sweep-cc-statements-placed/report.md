`buster-cc`, head `faa3403d3` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2cdaf0524a96f320`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9959 (19 rounds) | 1.0004 (17 rounds) | 0.9956 (19 rounds) | 1.0007 (19 rounds) | 1.0033 (19 rounds) | 1.0020 (19 rounds) | 1.0007 (19 rounds) | 0.9985 (19 rounds) | **0.9996** | 1.0033 | 1.0010 | 1.80% |
| shell | 1.0006 (17 rounds) | 0.9994 (17 rounds) | 1.0016 (17 rounds) | 0.9976 (17 rounds) | 1.0043 (19 rounds) | 1.0021 (17 rounds) | 1.0017 (17 rounds) | 1.0020 (19 rounds) | **1.0012** | 1.0043 | 1.0033 | 1.34% |
| lua33 | 0.9957 (17 rounds) | 1.0034 (17 rounds) | 0.9940 (17 rounds) | 0.9980 (15 rounds) | 1.0042 (17 rounds) | 1.0062 (21 rounds) | 1.0044 (17 rounds) | 1.0013 (17 rounds) | **1.0009** | 1.0062 | 1.0007 | 1.18% |
| musl1336 | 1.0027 (19 rounds) | 1.0055 (19 rounds) | 1.0013 (17 rounds) | 0.9969 (15 rounds) | 1.0051 (19 rounds) | 1.0071 | 0.9981 (15 rounds) | 1.0026 (15 rounds) | **1.0024** | 1.0071 | 1.0002 | 0.88% |

Within the 1% gate: the slowest placement reads 1.0071.
evidence result speed buster-cc sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0043
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0062
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0071
evidence input musl1336 704cedacf9b758d1

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `faa3403d3ac9ec8988ed5eb2ab43d55d2a0b9074` with the tree `7743da13de3ff886eb8e17565152b64407224626`. The manifest `2cdaf0524a96f320` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head faa3403d3ac9ec8988ed5eb2ab43d55d2a0b9074 7743da13de3ff886eb8e17565152b64407224626
evidence program base buster-cc+0 22323ec807b5b82e
evidence program base buster-cc+1056 2fecee15ad601df2
evidence program base buster-cc+1584 2321808b2d11a490
evidence program base buster-cc+2112 8a61da75d165dd4b
evidence program base buster-cc+2640 01d63773a5158e7b
evidence program base buster-cc+3168 2f6c2a3a5e0c0ebd
evidence program base buster-cc+3696 e885551e2844d16c
evidence program base buster-cc+528 404eb80e8937cd31
evidence program head buster-cc+0 176e29a866891f18
evidence program head buster-cc+1056 65af4ce593c20770
evidence program head buster-cc+1584 9c86f9636c63feb6
evidence program head buster-cc+2112 207c06a638b3ece9
evidence program head buster-cc+2640 a7d3e8edae4ca6b6
evidence program head buster-cc+3168 f3b5caad62a0f33c
evidence program head buster-cc+3696 4e8d41022b8d6c75
evidence program head buster-cc+528 3a210a9874e91114
evidence end

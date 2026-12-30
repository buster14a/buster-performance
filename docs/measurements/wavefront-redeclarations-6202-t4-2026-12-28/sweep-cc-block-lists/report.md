`buster-cc`, head `423784206` over its base `050e9117b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4c050646ac8a0f3d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0012 (17 rounds) | 1.0005 (15 rounds) | 0.9957 (17 rounds) | 0.9999 (17 rounds) | 1.0015 (19 rounds) | 0.9975 (19 rounds) | 1.0022 (17 rounds) | 0.9971 (19 rounds) | **0.9995** | 1.0022 | 1.0032 | 2.34% |
| shell | 0.9984 (17 rounds) | 1.0004 (15 rounds) | 1.0026 (17 rounds) | 0.9962 (17 rounds) | 0.9978 (19 rounds) | 1.0026 (17 rounds) | 1.0003 (17 rounds) | 0.9993 (17 rounds) | **0.9997** | 1.0026 | 1.0028 | 1.33% |
| lua33 | 1.0008 (15 rounds) | 0.9997 (17 rounds) | 0.9980 (17 rounds) | 0.9967 (17 rounds) | 0.9987 (17 rounds) | 0.9989 (15 rounds) | 0.9966 (17 rounds) | 0.9990 (15 rounds) | **0.9986** | 1.0008 | 1.0021 | 1.03% |
| musl1336 | 0.9987 (15 rounds) | 1.0016 (15 rounds) | 0.9969 (15 rounds) | 0.9965 (15 rounds) | 0.9968 (19 rounds) | 0.9967 (17 rounds) | 1.0014 (19 rounds) | 0.9997 (15 rounds) | **0.9985** | 1.0016 | 1.0002 | 0.77% |
| ctest220 | 0.9993 (19 rounds) | 1.0005 (19 rounds) | 1.0057 (21 rounds) | 0.9999 (19 rounds) | 1.0017 (21 rounds) | 1.0007 (17 rounds) | 1.0038 (21 rounds) | 0.9986 (19 rounds) | **1.0013** | 1.0057 | 1.0105 | 2.09% |

Within the 1% gate: the slowest placement reads 1.0057.
evidence result speed buster-cc sqlite3 within 1.0022
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0026
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0008
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0016
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0057
evidence input ctest220 0b1828ccf6750458

Compared: base `050e9117b9cfe11fd044aa13e3459f9e8c08a0a6` with the tree `030c3f735af42de8855f889c37c5599ec794623b`, head `423784206c0bf96baa728fedb308bf6ad531aa77` with the tree `e0f6498ae958a3727a8f9940829983e466a62778`. The manifest `4c050646ac8a0f3d` has the hashes of what was compared.
evidence base 050e9117b9cfe11fd044aa13e3459f9e8c08a0a6 030c3f735af42de8855f889c37c5599ec794623b
evidence head 423784206c0bf96baa728fedb308bf6ad531aa77 e0f6498ae958a3727a8f9940829983e466a62778
evidence program base buster-cc+0 fa593b8cb2be8383
evidence program base buster-cc+1056 110f4e49a038f406
evidence program base buster-cc+1584 79638177a1be3c2a
evidence program base buster-cc+2112 b3af9034fad3d1d1
evidence program base buster-cc+2640 1478f05706748b09
evidence program base buster-cc+3168 378cc8ffbc581aa1
evidence program base buster-cc+3696 e2032e9ce11d7551
evidence program base buster-cc+528 d56554617111b3ec
evidence program head buster-cc+0 bd8d57655b37ac2b
evidence program head buster-cc+1056 d2e3b0ad7f405852
evidence program head buster-cc+1584 6aba8e1b0c1529ba
evidence program head buster-cc+2112 448b067bae7a3065
evidence program head buster-cc+2640 812c28ef67ab4b48
evidence program head buster-cc+3168 79310c5e6287712b
evidence program head buster-cc+3696 08d468dbfa8b7a6a
evidence program head buster-cc+528 879b58923f0bab59
evidence end

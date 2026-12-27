`buster-cc`, head `14edcc504` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7407dc52d9405bd8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0026 (17 rounds) | 1.0013 (17 rounds) | 1.0041 (17 rounds) | 1.0066 (23 rounds) | 1.0021 (15 rounds) | 1.0011 (17 rounds) | 0.9990 (15 rounds) | 1.0018 (15 rounds) | **1.0023** | 1.0066 | 1.0004 | 0.56% |
| shell | 0.9957 (17 rounds) | 1.0018 (17 rounds) | 0.9998 (17 rounds) | 1.0041 (19 rounds) | 1.0022 (17 rounds) | 0.9951 (17 rounds) | 1.0002 (17 rounds) | 1.0002 (17 rounds) | **0.9999** | 1.0041 | 1.0032 | 1.94% |
| lua33 | 0.9967 (17 rounds) | 0.9996 (15 rounds) | 0.9966 (17 rounds) | 0.9988 (19 rounds) | 0.9975 (17 rounds) | 0.9982 (15 rounds) | 0.9948 (17 rounds) | 0.9955 (17 rounds) | **0.9972** | 0.9996 | 0.9997 | 1.21% |
| musl1336 | 0.9947 (17 rounds) | 1.0027 (15 rounds) | 0.9988 (19 rounds) | 0.9986 (15 rounds) | 0.9959 (17 rounds) | 0.9989 (15 rounds) | 1.0006 (17 rounds) | 1.0018 (15 rounds) | **0.9990** | 1.0027 | 1.0000 | 0.84% |
| ctest220 | 0.9976 (21 rounds) | 1.0057 | 1.0037 (21 rounds) | 1.0035 (17 rounds) | 1.0018 (19 rounds) | 1.0092 | 0.9915 (23 rounds) | 0.9990 (15 rounds) | **1.0015** | 1.0092 | 1.0062 | 2.04% |
| raddbg | 0.9990 (17 rounds) | 0.9963 (15 rounds) | 0.9977 (17 rounds) | 0.9964 (17 rounds) | 0.9986 (17 rounds) | 0.9942 (15 rounds) | 0.9989 (17 rounds) | 0.9949 (15 rounds) | **0.9970** | 0.9990 | 1.0003 | 1.14% |
| radbin | 0.9936 (21 rounds) | 1.0036 (21 rounds) | 0.9959 (21 rounds) | 0.9966 (23 rounds) | 0.9960 (19 rounds) | 0.9943 (21 rounds) | 0.9943 (21 rounds) | 0.9940 (21 rounds) | **0.9960** | 1.0036 | 1.0000 | 0.69% |
| lnk | 1.0007 (21 rounds) | 1.0036 (21 rounds) | 0.9986 (21 rounds) | 1.0026 (21 rounds) | 0.9976 (21 rounds) | 1.0032 (21 rounds) | 0.9987 (21 rounds) | 0.9988 (21 rounds) | **1.0005** | 1.0036 | 1.0015 | 0.86% |

Within the 1% gate: the slowest placement reads 1.0092.
evidence result speed buster-cc sqlite3 within 1.0066
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0041
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 0.9996
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0027
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0092
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9990
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0036
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0036
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5160460ab17416493582f3a9b00ae73c2e239dc5` with the tree `0f9199d029259374cc48bd3c98d416347e99dc1a`, head `14edcc5040bface4366eeccf7bf7cb86426c408d` with the tree `bb9d0d4d8556327d34c52fcf0d0114829f3728f6`. The manifest `7407dc52d9405bd8` has the hashes of what was compared.
evidence base 5160460ab17416493582f3a9b00ae73c2e239dc5 0f9199d029259374cc48bd3c98d416347e99dc1a
evidence head 14edcc5040bface4366eeccf7bf7cb86426c408d bb9d0d4d8556327d34c52fcf0d0114829f3728f6
evidence program base buster-cc+0 f4fcbe721a98031b
evidence program base buster-cc+1056 a1a6b42caa791a59
evidence program base buster-cc+1584 5fc0a82e8a173ba7
evidence program base buster-cc+2112 44bbfe9e3c86c557
evidence program base buster-cc+2640 7aadbc6847e036d9
evidence program base buster-cc+3168 0c037d1af7d06547
evidence program base buster-cc+3696 8afc4bbea721e353
evidence program base buster-cc+528 397880f4cba55bf7
evidence program head buster-cc+0 ff407c53158d0183
evidence program head buster-cc+1056 303a5fd8dd7a2b01
evidence program head buster-cc+1584 1aa68a9dbe355049
evidence program head buster-cc+2112 ad68ba58bfc11e35
evidence program head buster-cc+2640 1a828c8a7d877276
evidence program head buster-cc+3168 0491d1a63f82cd57
evidence program head buster-cc+3696 1eb6895967b15b4f
evidence program head buster-cc+528 aef13c997c1e0bb1
evidence end

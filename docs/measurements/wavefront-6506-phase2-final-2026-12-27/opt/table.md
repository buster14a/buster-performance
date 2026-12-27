`buster-opt -O2`, head `14edcc504` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e92e915e1b015a97`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0036 (15 rounds) | 0.9972 (15 rounds) | 1.0014 (15 rounds) | 0.9988 (15 rounds) | 1.0014 (15 rounds) | 0.9989 (15 rounds) | 1.0015 (15 rounds) | 1.0028 (15 rounds) | **1.0007** | 1.0036 | 1.0012 | 0.71% |
| shell | 1.0026 (17 rounds) | 0.9957 (17 rounds) | 1.0009 (17 rounds) | 0.9994 (17 rounds) | 1.0007 (15 rounds) | 0.9972 (15 rounds) | 1.0024 (15 rounds) | 1.0040 (19 rounds) | **1.0004** | 1.0040 | 0.9995 | 0.50% |
| lua33 | 1.0002 (17 rounds) | 1.0022 (15 rounds) | 1.0062 (19 rounds) | 1.0003 (15 rounds) | 1.0020 (15 rounds) | 1.0004 (15 rounds) | 1.0021 (15 rounds) | 1.0021 (15 rounds) | **1.0019** | 1.0062 | 0.9998 | 0.42% |
| musl1336 | 1.0050 (19 rounds) | 1.0057 (21 rounds) | 1.0070 | 1.0029 (17 rounds) | 1.0019 (19 rounds) | 1.0009 (17 rounds) | 0.9833 (17 rounds) | 1.0045 (19 rounds) | **1.0014** | 1.0070 | 1.0003 | 2.59% |
| ctest220 | 0.9983 (19 rounds) | 0.9960 (19 rounds) | 1.0029 (19 rounds) | 1.0008 (19 rounds) | 0.9977 (21 rounds) | 0.9931 (19 rounds) | 0.9996 (19 rounds) | 1.0029 (19 rounds) | **0.9989** | 1.0029 | 1.0016 | 1.74% |
| raddbg | 1.0008 (15 rounds) | 0.9958 (15 rounds) | 1.0017 (15 rounds) | 0.9995 (13 rounds) | 0.9970 (15 rounds) | 0.9972 (15 rounds) | 1.0044 (15 rounds) | 1.0012 (15 rounds) | **0.9997** | 1.0044 | 0.9990 | 0.54% |
| radbin | 0.9942 (15 rounds) | 0.9938 (19 rounds) | 1.0021 (15 rounds) | 0.9977 (15 rounds) | 0.9948 (23 rounds) | 0.9977 (17 rounds) | 0.9969 (17 rounds) | 1.0020 (17 rounds) | **0.9974** | 1.0021 | 1.0010 | 1.42% |
| lnk | 0.9988 (21 rounds) | 0.9969 (15 rounds) | 1.0052 (17 rounds) | 0.9992 (17 rounds) | 0.9981 (15 rounds) | 0.9969 (15 rounds) | 0.9968 (15 rounds) | 1.0049 (17 rounds) | **0.9996** | 1.0052 | 0.9995 | 0.38% |

Within the 1% gate: the slowest placement reads 1.0070.
evidence result speed buster-opt sqlite3 within 1.0036
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0040
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0062
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0070
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0029
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0044
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0021
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0052
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5160460ab17416493582f3a9b00ae73c2e239dc5` with the tree `0f9199d029259374cc48bd3c98d416347e99dc1a`, head `14edcc5040bface4366eeccf7bf7cb86426c408d` with the tree `bb9d0d4d8556327d34c52fcf0d0114829f3728f6`. The manifest `e92e915e1b015a97` has the hashes of what was compared.
evidence base 5160460ab17416493582f3a9b00ae73c2e239dc5 0f9199d029259374cc48bd3c98d416347e99dc1a
evidence head 14edcc5040bface4366eeccf7bf7cb86426c408d bb9d0d4d8556327d34c52fcf0d0114829f3728f6
evidence program base buster-opt+0 dffedf4881bbfbb6
evidence program base buster-opt+1056 d9c8e1030a640764
evidence program base buster-opt+1584 afb47700e1c57749
evidence program base buster-opt+2112 c2fa214dfb67559f
evidence program base buster-opt+2640 e7786468c1bdfb13
evidence program base buster-opt+3168 28ff4ff64b790371
evidence program base buster-opt+3696 c4b1e367ea9967b0
evidence program base buster-opt+528 1d702f5e62aa3d30
evidence program head buster-opt+0 8fcff95fcd625a5c
evidence program head buster-opt+1056 0696ceed4ce87178
evidence program head buster-opt+1584 71b9a44db36130a2
evidence program head buster-opt+2112 1d38a25143d3fdbf
evidence program head buster-opt+2640 cf301e4e496a7e76
evidence program head buster-opt+3168 5e25accdd8349043
evidence program head buster-opt+3696 53a412b3e2a0a3d4
evidence program head buster-opt+528 0fd0aff96e644bfd
evidence end

`buster-cc`, head `c45256d72` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `356cd801ce866beb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (15 rounds) | 1.0035 (17 rounds) | 1.0001 (15 rounds) | 1.0008 (17 rounds) | 0.9980 (15 rounds) | 1.0009 (15 rounds) | 1.0040 (17 rounds) | 1.0004 (17 rounds) | **1.0011** | 1.0040 | 1.0017 | 1.41% |
| shell | 1.0034 (17 rounds) | 1.0006 (17 rounds) | 0.9973 (17 rounds) | 1.0018 (17 rounds) | 1.0030 (17 rounds) | 1.0036 (19 rounds) | 1.0004 (17 rounds) | 0.9999 (19 rounds) | **1.0013** | 1.0036 | 1.0017 | 0.92% |
| lua33 | 1.0035 (15 rounds) | 1.0017 (15 rounds) | 0.9971 (17 rounds) | 0.9985 (17 rounds) | 0.9963 (15 rounds) | 0.9980 (15 rounds) | 0.9965 (15 rounds) | 0.9974 (15 rounds) | **0.9986** | 1.0035 | 1.0028 | 0.70% |
| musl1336 | 0.9976 (17 rounds) | 0.9985 (15 rounds) | 0.9995 (15 rounds) | 1.0000 (15 rounds) | 0.9945 (15 rounds) | 1.0010 (17 rounds) | 1.0010 (17 rounds) | 0.9977 (15 rounds) | **0.9987** | 1.0010 | 0.9995 | 1.13% |
| ctest220 | 0.9995 (23 rounds) | 1.0008 (17 rounds) | 1.0035 (first 1.0159) | 1.0060 (first 1.0140) | 1.0022 (first 1.0141) | 1.0019 (17 rounds) | 0.9986 (19 rounds) | 1.0084 | **1.0026** | 1.0084 | 1.0063 | 1.25% |
| raddbg | 0.9993 (17 rounds) | 0.9990 (15 rounds) | 0.9950 (15 rounds) | 0.9970 (15 rounds) | 0.9979 (17 rounds) | 0.9972 (15 rounds) | 0.9983 (15 rounds) | 0.9964 (15 rounds) | **0.9975** | 0.9993 | 0.9993 | 0.64% |
| radbin | 0.9986 (21 rounds) | 0.9946 (21 rounds) | 0.9900 (21 rounds) | 0.9974 (21 rounds) | 0.9970 (21 rounds) | 0.9933 (21 rounds) | 0.9930 (21 rounds) | 0.9937 (19 rounds) | **0.9947** | 0.9986 | 1.0014 | 0.75% |
| lnk | 1.0005 (21 rounds) | 0.9956 (19 rounds) | 1.0012 (21 rounds) | 1.0022 (21 rounds) | 0.9990 (19 rounds) | 0.9985 (21 rounds) | 0.9991 (21 rounds) | 0.9999 (19 rounds) | **0.9995** | 1.0022 | 1.0019 | 1.90% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p1056 | 1.0035 | 1.0062 | 1.00% |
| ctest220 at p1584 | 1.0060 | 1.0062 | 0.95% |
| ctest220 at p2112 | 1.0022 | 1.0050 | 1.04% |

Within the 1% gate: the slowest placement reads 1.0084.
evidence result speed buster-cc sqlite3 within 1.0040
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0036
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0035
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0010
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0084
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9993
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.9986
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0022
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5160460ab17416493582f3a9b00ae73c2e239dc5` with the tree `0f9199d029259374cc48bd3c98d416347e99dc1a`, head `c45256d72c108540175db5d0dd68b4877d7f5775` with the tree `1203e8433ecbd43fba72e59ea1546a6a70c09ad7`. The manifest `356cd801ce866beb` has the hashes of what was compared.
evidence base 5160460ab17416493582f3a9b00ae73c2e239dc5 0f9199d029259374cc48bd3c98d416347e99dc1a
evidence head c45256d72c108540175db5d0dd68b4877d7f5775 1203e8433ecbd43fba72e59ea1546a6a70c09ad7
evidence program base buster-cc+0 f4fcbe721a98031b
evidence program base buster-cc+1056 a1a6b42caa791a59
evidence program base buster-cc+1584 5fc0a82e8a173ba7
evidence program base buster-cc+2112 44bbfe9e3c86c557
evidence program base buster-cc+2640 7aadbc6847e036d9
evidence program base buster-cc+3168 0c037d1af7d06547
evidence program base buster-cc+3696 8afc4bbea721e353
evidence program base buster-cc+528 397880f4cba55bf7
evidence program head buster-cc+0 00e1a263540a6a66
evidence program head buster-cc+1056 da94974a867e21fb
evidence program head buster-cc+1584 c2be6900ee13f4d7
evidence program head buster-cc+2112 97898449eca450e2
evidence program head buster-cc+2640 440f920ff9354fad
evidence program head buster-cc+3168 c4662a5a339d8075
evidence program head buster-cc+3696 5cb6308d311e9dcd
evidence program head buster-cc+528 747a02a55c6f8eea
evidence end

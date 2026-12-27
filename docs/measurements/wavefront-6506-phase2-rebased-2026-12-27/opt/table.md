`buster-opt -O2`, head `c45256d72` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `451dab847e897c6f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0079 | 0.9998 (15 rounds) | 1.0013 (15 rounds) | 1.0009 (15 rounds) | 1.0026 (15 rounds) | 1.0007 (15 rounds) | 1.0048 (17 rounds) | 1.0006 (15 rounds) | **1.0023** | 1.0079 | 0.9991 | 0.85% |
| shell | 1.0000 (15 rounds) | 0.9966 (15 rounds) | 1.0069 | 0.9990 (15 rounds) | 1.0028 (15 rounds) | 0.9983 (15 rounds) | 1.0030 (15 rounds) | 1.0002 (15 rounds) | **1.0009** | 1.0069 | 1.0013 | 0.75% |
| lua33 | 0.9982 (15 rounds) | 0.9986 (15 rounds) | 1.0048 (15 rounds) | 1.0011 (15 rounds) | 1.0015 (15 rounds) | 1.0017 (15 rounds) | 0.9978 (15 rounds) | 0.9975 (15 rounds) | **1.0001** | 1.0048 | 0.9994 | 0.67% |
| musl1336 | 0.9754 (17 rounds) | 1.0024 (17 rounds) | 1.0006 (17 rounds) | 0.9976 (17 rounds) | 1.0000 (17 rounds) | 0.9972 (17 rounds) | 0.9895 (15 rounds) | 1.0014 (17 rounds) | **0.9955** | 1.0024 | 1.0035 | 6.37% |
| ctest220 | 0.9970 (19 rounds) | 1.0033 (17 rounds) | 0.9956 (19 rounds) | 1.0006 (17 rounds) | 0.9943 (19 rounds) | 0.9961 (17 rounds) | 1.0030 (19 rounds) | 0.9987 (17 rounds) | **0.9986** | 1.0033 | 1.0036 | 3.09% |
| raddbg | 0.9973 (17 rounds) | 1.0003 (15 rounds) | 1.0037 (15 rounds) | 0.9962 (15 rounds) | 0.9981 (15 rounds) | 0.9986 (15 rounds) | 1.0003 (15 rounds) | 0.9990 (15 rounds) | **0.9992** | 1.0037 | 0.9990 | 0.63% |
| radbin | 0.9955 (23 rounds) | 1.0011 (15 rounds) | 1.0043 (15 rounds) | 0.9956 (15 rounds) | 0.9938 (15 rounds) | 0.9973 (17 rounds) | 0.9977 (15 rounds) | 0.9999 (19 rounds) | **0.9982** | 1.0043 | 1.0001 | 0.63% |
| lnk | 0.9952 (15 rounds) | 1.0015 (21 rounds) | 1.0027 (15 rounds) | 0.9971 (15 rounds) | 0.9975 (15 rounds) | 1.0010 (15 rounds) | 0.9991 (15 rounds) | 1.0017 (15 rounds) | **0.9995** | 1.0027 | 0.9997 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0079.
evidence result speed buster-opt sqlite3 within 1.0079
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0069
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0048
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0024
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0033
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0037
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0043
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0027
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5160460ab17416493582f3a9b00ae73c2e239dc5` with the tree `0f9199d029259374cc48bd3c98d416347e99dc1a`, head `c45256d72c108540175db5d0dd68b4877d7f5775` with the tree `1203e8433ecbd43fba72e59ea1546a6a70c09ad7`. The manifest `451dab847e897c6f` has the hashes of what was compared.
evidence base 5160460ab17416493582f3a9b00ae73c2e239dc5 0f9199d029259374cc48bd3c98d416347e99dc1a
evidence head c45256d72c108540175db5d0dd68b4877d7f5775 1203e8433ecbd43fba72e59ea1546a6a70c09ad7
evidence program base buster-opt+0 dffedf4881bbfbb6
evidence program base buster-opt+1056 d9c8e1030a640764
evidence program base buster-opt+1584 afb47700e1c57749
evidence program base buster-opt+2112 c2fa214dfb67559f
evidence program base buster-opt+2640 e7786468c1bdfb13
evidence program base buster-opt+3168 28ff4ff64b790371
evidence program base buster-opt+3696 c4b1e367ea9967b0
evidence program base buster-opt+528 1d702f5e62aa3d30
evidence program head buster-opt+0 5b780c5a30131e31
evidence program head buster-opt+1056 b9086276b8875e33
evidence program head buster-opt+1584 edde5d3e2f5a3466
evidence program head buster-opt+2112 a3ddf8a4ffb3f032
evidence program head buster-opt+2640 0f20df44aae13cb0
evidence program head buster-opt+3168 732da7119c07d121
evidence program head buster-opt+3696 b3f24c80bc4d5f90
evidence program head buster-opt+528 82c740eb2dd50425
evidence end

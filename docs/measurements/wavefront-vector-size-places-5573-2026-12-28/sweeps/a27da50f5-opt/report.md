`buster-opt -O2`, head `a27da50f5` over its base `c3bb5d119` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e168d861c7bcd481`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (15 rounds) | 1.0008 (17 rounds) | 1.0031 (17 rounds) | 0.9992 (15 rounds) | 1.0023 (15 rounds) | 1.0048 (17 rounds) | 1.0017 (15 rounds) | 1.0007 (15 rounds) | **1.0017** | 1.0048 | 0.9999 | 1.57% |
| shell | 1.0002 (17 rounds) | 1.0021 (15 rounds) | 1.0021 (17 rounds) | 0.9997 (17 rounds) | 0.9975 (15 rounds) | 1.0063 (21 rounds) | 0.9992 (15 rounds) | 1.0041 (21 rounds) | **1.0014** | 1.0063 | 1.0012 | 0.69% |
| lua33 | 1.0007 (15 rounds) | 0.9925 (15 rounds) | 1.0015 (17 rounds) | 1.0000 (15 rounds) | 0.9979 (15 rounds) | 1.0028 (15 rounds) | 1.0013 (15 rounds) | 0.9994 (15 rounds) | **0.9995** | 1.0028 | 1.0006 | 0.82% |
| musl1336 | 0.9991 (17 rounds) | 0.9959 (19 rounds) | 0.9957 (17 rounds) | 0.9894 (17 rounds) | 0.9902 (17 rounds) | 0.9965 (17 rounds) | 0.9971 (19 rounds) | 0.9996 (15 rounds) | **0.9954** | 0.9996 | 0.9993 | 1.32% |
| ctest220 | 1.0028 (21 rounds) | 0.9979 (21 rounds) | 0.9972 (21 rounds) | 1.0005 (19 rounds) | 0.9968 (19 rounds) | 1.0009 (19 rounds) | 1.0008 (19 rounds) | 0.9961 (19 rounds) | **0.9991** | 1.0028 | 1.0006 | 0.37% |
| raddbg | 1.0016 (17 rounds) | 1.0021 (15 rounds) | 0.9996 (17 rounds) | 1.0037 (17 rounds) | 1.0003 (17 rounds) | 1.0030 (19 rounds) | 1.0024 (15 rounds) | 1.0033 (15 rounds) | **1.0020** | 1.0037 | 1.0013 | 0.81% |
| radbin | 0.9940 (19 rounds) | 0.9957 (17 rounds) | 0.9967 (17 rounds) | 1.0021 (15 rounds) | 0.9947 (15 rounds) | 0.9960 (15 rounds) | 0.9986 (15 rounds) | 0.9951 (15 rounds) | **0.9966** | 1.0021 | 0.9985 | 1.03% |
| lnk | 0.9949 (17 rounds) | 0.9964 (15 rounds) | 0.9957 (15 rounds) | 0.9987 (15 rounds) | 0.9936 (15 rounds) | 1.0000 (15 rounds) | 0.9974 (15 rounds) | 0.9972 (15 rounds) | **0.9967** | 1.0000 | 1.0001 | 0.52% |

Within the 1% gate: the slowest placement reads 1.0063.
evidence result speed buster-opt sqlite3 within 1.0048
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0063
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0028
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.9996
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0028
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0037
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0021
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0000
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `c3bb5d119b691d101f125f9ce1a8394db39a2d6a` with the tree `94e85d3216f8c43e7610467ce7350fbba38ca595`, head `a27da50f5a4ca302221c4e48c4901463227df405` with the tree `1b2416e6635a9957db68695b0c876a199075274e`. The manifest `e168d861c7bcd481` has the hashes of what was compared.
evidence base c3bb5d119b691d101f125f9ce1a8394db39a2d6a 94e85d3216f8c43e7610467ce7350fbba38ca595
evidence head a27da50f5a4ca302221c4e48c4901463227df405 1b2416e6635a9957db68695b0c876a199075274e
evidence program base buster-opt+0 3c5f285ca3ae5cd3
evidence program base buster-opt+1056 288e1ec5360d800e
evidence program base buster-opt+1584 25c54a04b627b3e3
evidence program base buster-opt+2112 42c38af7192db782
evidence program base buster-opt+2640 98f74d5020b9ffc7
evidence program base buster-opt+3168 b5246439c6b0596f
evidence program base buster-opt+3696 214f64e8709e6b68
evidence program base buster-opt+528 fc84e1ec2adbb476
evidence program head buster-opt+0 5a69ec721d0be8d9
evidence program head buster-opt+1056 3fbe43a73c76e4d1
evidence program head buster-opt+1584 3a2ea8cd80a1d16a
evidence program head buster-opt+2112 4c58e7432ba58e9a
evidence program head buster-opt+2640 227a7fd2bc107648
evidence program head buster-opt+3168 bb93898b76c2ef08
evidence program head buster-opt+3696 4e4b66b38968c3e6
evidence program head buster-opt+528 71aa923e48c83c3b
evidence end

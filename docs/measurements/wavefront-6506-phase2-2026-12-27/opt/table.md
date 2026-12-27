`buster-opt -O2`, head `8d8f423dd` over its base `afae25a2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `49de802e9c4b0725`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (15 rounds) | 1.0022 (15 rounds) | 1.0024 (15 rounds) | 1.0004 (13 rounds) | 1.0013 (15 rounds) | 0.9987 (15 rounds) | 1.0093 | 1.0011 (15 rounds) | **1.0019** | 1.0093 | 1.0009 | 0.93% |
| shell | 1.0001 (15 rounds) | 1.0027 (15 rounds) | 1.0018 (17 rounds) | 0.9990 (15 rounds) | 0.9991 (17 rounds) | 0.9949 (15 rounds) | 1.0074 | 1.0006 (17 rounds) | **1.0007** | 1.0074 | 1.0000 | 0.50% |
| lua33 | 0.9967 (15 rounds) | 1.0021 (15 rounds) | 1.0035 (15 rounds) | 0.9987 (15 rounds) | 0.9985 (13 rounds) | 1.0041 (15 rounds) | 0.9964 (15 rounds) | 0.9979 (15 rounds) | **0.9997** | 1.0041 | 1.0002 | 1.37% |
| musl1336 | 1.0006 (17 rounds) | 1.0075 | 0.9875 (17 rounds) | 0.9839 (15 rounds) | 0.9952 (15 rounds) | 0.9993 (17 rounds) | 0.9942 (17 rounds) | 0.9954 (17 rounds) | **0.9954** | 1.0075 | 0.9980 | 7.44% |
| ctest220 | 0.9979 (19 rounds) | 1.0007 (19 rounds) | 1.0004 (19 rounds) | 0.9928 (19 rounds) | 0.9928 (19 rounds) | 0.9956 (17 rounds) | 1.0044 (21 rounds) | 1.0018 (19 rounds) | **0.9983** | 1.0044 | 1.0019 | 1.14% |
| raddbg | 0.9968 (15 rounds) | 0.9975 (15 rounds) | 1.0002 (13 rounds) | 0.9964 (15 rounds) | 0.9996 (15 rounds) | 1.0007 (15 rounds) | 0.9982 (17 rounds) | 0.9981 (15 rounds) | **0.9984** | 1.0007 | 0.9997 | 0.70% |
| radbin | 0.9940 (15 rounds) | 1.0020 (15 rounds) | 1.0008 (15 rounds) | 0.9937 (17 rounds) | 0.9949 (15 rounds) | 0.9987 (15 rounds) | 0.9969 (17 rounds) | 1.0015 (17 rounds) | **0.9978** | 1.0020 | 0.9999 | 0.70% |
| lnk | 0.9967 (15 rounds) | 1.0033 (17 rounds) | 1.0011 (15 rounds) | 0.9969 (15 rounds) | 0.9975 (19 rounds) | 1.0005 (13 rounds) | 0.9970 (19 rounds) | 0.9996 (19 rounds) | **0.9991** | 1.0033 | 0.9997 | 0.58% |

Within the 1% gate: the slowest placement reads 1.0093.
evidence result speed buster-opt sqlite3 within 1.0093
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0074
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0041
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0075
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0044
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0007
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0020
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0033
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `afae25a2cfdcaa8aee6354ef988c7c01085ee021` with the tree `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`, head `8d8f423dd0e92c02635dc1860999a27b465b412f` with the tree `ad929a6338dda2636bdf9610fac0f1253d6ba88c`. The manifest `49de802e9c4b0725` has the hashes of what was compared.
evidence base afae25a2cfdcaa8aee6354ef988c7c01085ee021 eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0
evidence head 8d8f423dd0e92c02635dc1860999a27b465b412f ad929a6338dda2636bdf9610fac0f1253d6ba88c
evidence program base buster-opt+0 647f31319f6f95b4
evidence program base buster-opt+1056 7b4bffdb4b021416
evidence program base buster-opt+1584 01b02bb46f4d7231
evidence program base buster-opt+2112 10834c68768992a3
evidence program base buster-opt+2640 39407968d0056cac
evidence program base buster-opt+3168 1d9bb610694d07ac
evidence program base buster-opt+3696 23626bdb52731e77
evidence program base buster-opt+528 8f09fd370b4259ff
evidence program head buster-opt+0 64293663f00af803
evidence program head buster-opt+1056 4de662c2252d1295
evidence program head buster-opt+1584 c559001b3392ff9d
evidence program head buster-opt+2112 18c99423c33f61e2
evidence program head buster-opt+2640 457cd29b99b3d9a7
evidence program head buster-opt+3168 e9c8163c2415e69e
evidence program head buster-opt+3696 4cdfed791547dd20
evidence program head buster-opt+528 0d21c15a873e8870
evidence end

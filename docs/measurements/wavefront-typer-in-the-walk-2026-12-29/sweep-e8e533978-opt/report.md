`buster-opt -O2`, head `e8e533978` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `06bdff416743ed21`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0040 (15 rounds) | 0.9955 (15 rounds) | 0.9962 (15 rounds) | 0.9946 (21 rounds) | 0.9989 (17 rounds) | 1.0004 (17 rounds) | 0.9960 (15 rounds) | 0.9982 (17 rounds) | **0.9980** | 1.0040 | 1.0005 | 0.59% |
| shell | 1.0046 (19 rounds) | 0.9986 (17 rounds) | 0.9965 (15 rounds) | 0.9961 (15 rounds) | 1.0014 (15 rounds) | 1.0015 (17 rounds) | 0.9966 (17 rounds) | 1.0022 (15 rounds) | **0.9997** | 1.0046 | 1.0000 | 0.66% |
| lua33 | 1.0009 (15 rounds) | 0.9945 (15 rounds) | 0.9973 (15 rounds) | 0.9982 (17 rounds) | 0.9983 (15 rounds) | 0.9971 (17 rounds) | 0.9993 (17 rounds) | 0.9974 (15 rounds) | **0.9979** | 1.0009 | 1.0011 | 0.66% |
| musl1336 | 0.9949 (17 rounds) | 0.9988 (17 rounds) | 0.9972 (19 rounds) | 0.9985 (19 rounds) | 0.9938 (17 rounds) | 0.9971 (17 rounds) | 0.9987 (19 rounds) | 1.0008 (19 rounds) | **0.9975** | 1.0008 | 1.0013 | 1.15% |
| ctest220 | 0.9950 (19 rounds) | 0.9902 (21 rounds) | 0.9864 (21 rounds) | 0.9919 (19 rounds) | 0.9933 (21 rounds) | 0.9881 (19 rounds) | 0.9922 (19 rounds) | 0.9923 (19 rounds) | **0.9912** | 0.9950 | 1.0002 | 0.79% |
| raddbg | 1.0014 (15 rounds) | 0.9944 (17 rounds) | 0.9970 (15 rounds) | 0.9973 (17 rounds) | 0.9961 (19 rounds) | 0.9965 (17 rounds) | 0.9981 (15 rounds) | 0.9976 (15 rounds) | **0.9973** | 1.0014 | 1.0005 | 0.86% |
| radbin | 0.9996 (15 rounds) | 0.9976 (17 rounds) | 0.9935 (17 rounds) | 0.9979 (23 rounds) | 0.9922 (15 rounds) | 0.9966 (21 rounds) | 1.0017 (15 rounds) | 0.9976 (17 rounds) | **0.9971** | 1.0017 | 0.9990 | 0.65% |
| lnk | 0.9992 (15 rounds) | 0.9948 (15 rounds) | 0.9958 (15 rounds) | 0.9984 (15 rounds) | 0.9949 (15 rounds) | 0.9933 (15 rounds) | 0.9977 (15 rounds) | 0.9976 (15 rounds) | **0.9965** | 0.9992 | 0.9991 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0046.
evidence result speed buster-opt sqlite3 within 1.0040
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0046
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0009
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0008
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9950
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0014
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0017
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 0.9992
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `e8e53397877397220ec60dcb6da41d234dadeab7` with the tree `8934e3a1e773231624dd7cff2ad62c1b4c18bff5`. The manifest `06bdff416743ed21` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head e8e53397877397220ec60dcb6da41d234dadeab7 8934e3a1e773231624dd7cff2ad62c1b4c18bff5
evidence program base buster-opt+0 bdcca1f309f4d284
evidence program base buster-opt+1056 75bfd944147b376f
evidence program base buster-opt+1584 d96ffd0ddf496141
evidence program base buster-opt+2112 20f50e3ff2f56cfa
evidence program base buster-opt+2640 09bda7770024386c
evidence program base buster-opt+3168 62ab19a6739d2543
evidence program base buster-opt+3696 39e809d0bcd1ec69
evidence program base buster-opt+528 4bc3860e5f671a41
evidence program head buster-opt+0 32db6426bcaedbff
evidence program head buster-opt+1056 c31e0e886519e138
evidence program head buster-opt+1584 fd9545539adb1722
evidence program head buster-opt+2112 628ad845983ae88d
evidence program head buster-opt+2640 efa7c37b66c6e1ec
evidence program head buster-opt+3168 11c2b9376828d7e1
evidence program head buster-opt+3696 4cfd4e3bc22aa6d3
evidence program head buster-opt+528 d5f273f78e050d2e
evidence end

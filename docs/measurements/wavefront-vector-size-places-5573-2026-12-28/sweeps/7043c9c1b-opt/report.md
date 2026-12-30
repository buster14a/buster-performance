`buster-opt -O2`, head `7043c9c1b` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7cc55066e95783f3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (19 rounds) | 1.0035 (15 rounds) | 1.0012 (17 rounds) | 0.9998 (15 rounds) | 1.0003 (15 rounds) | 1.0051 (19 rounds) | 0.9993 (15 rounds) | 0.9996 (15 rounds) | **1.0012** | 1.0051 | 1.0003 | 0.88% |
| shell | 0.9973 (19 rounds) | 1.0039 (15 rounds) | 1.0009 (15 rounds) | 1.0018 (17 rounds) | 1.0015 (15 rounds) | 1.0078 | 0.9990 (17 rounds) | 1.0002 (17 rounds) | **1.0016** | 1.0078 | 1.0005 | 0.79% |
| lua33 | 1.0008 (17 rounds) | 1.0030 (17 rounds) | 1.0018 (15 rounds) | 0.9990 (15 rounds) | 0.9977 (17 rounds) | 0.9987 (15 rounds) | 0.9979 (15 rounds) | 1.0009 (15 rounds) | **1.0000** | 1.0030 | 0.9995 | 1.03% |
| musl1336 | 0.9994 (19 rounds) | 1.0031 (17 rounds) | 1.0000 (17 rounds) | 0.9947 (17 rounds) | 0.9880 (17 rounds) | 0.9978 (19 rounds) | 0.9907 (17 rounds) | 1.0017 (17 rounds) | **0.9969** | 1.0031 | 1.0001 | 1.38% |
| ctest220 | 1.0018 (19 rounds) | 0.9990 (21 rounds) | 0.9945 (19 rounds) | 1.0006 (21 rounds) | 1.0022 (21 rounds) | 0.9948 (17 rounds) | 0.9971 (19 rounds) | 1.0017 (21 rounds) | **0.9990** | 1.0022 | 0.9993 | 0.89% |
| raddbg | 1.0026 (17 rounds) | 1.0025 (19 rounds) | 1.0063 (21 rounds) | 1.0075 | 1.0013 (15 rounds) | 1.0046 (17 rounds) | 1.0038 (15 rounds) | 1.0035 (19 rounds) | **1.0040** | 1.0075 | 1.0004 | 0.56% |
| radbin | 1.0009 (21 rounds) | 1.0028 (21 rounds) | 1.0001 (19 rounds) | 1.0027 (17 rounds) | 0.9961 (21 rounds) | 1.0008 (17 rounds) | 1.0034 (17 rounds) | 1.0025 (17 rounds) | **1.0012** | 1.0034 | 1.0000 | 0.56% |
| lnk | 1.0004 (15 rounds) | 1.0030 (15 rounds) | 1.0014 (15 rounds) | 1.0033 (15 rounds) | 0.9980 (15 rounds) | 0.9997 (15 rounds) | 1.0008 (15 rounds) | 1.0025 (15 rounds) | **1.0011** | 1.0033 | 0.9999 | 0.42% |

Within the 1% gate: the slowest placement reads 1.0078.
evidence result speed buster-opt sqlite3 within 1.0051
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0078
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0030
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0031
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0022
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0075
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0034
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0033
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `7043c9c1bfd7b4f6e7fda97b84376304b5933fc9` with the tree `8dc7f5022a654c7e3df31db013e8c11c15a86495`. The manifest `7cc55066e95783f3` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head 7043c9c1bfd7b4f6e7fda97b84376304b5933fc9 8dc7f5022a654c7e3df31db013e8c11c15a86495
evidence program base buster-opt+0 bdcca1f309f4d284
evidence program base buster-opt+1056 75bfd944147b376f
evidence program base buster-opt+1584 d96ffd0ddf496141
evidence program base buster-opt+2112 20f50e3ff2f56cfa
evidence program base buster-opt+2640 09bda7770024386c
evidence program base buster-opt+3168 62ab19a6739d2543
evidence program base buster-opt+3696 39e809d0bcd1ec69
evidence program base buster-opt+528 4bc3860e5f671a41
evidence program head buster-opt+0 ff3b876056170cec
evidence program head buster-opt+1056 d6e4d45fe12cbf5c
evidence program head buster-opt+1584 9727fa0ca151f0d1
evidence program head buster-opt+2112 c80190b3d22d23ac
evidence program head buster-opt+2640 5894223cad6a0b0b
evidence program head buster-opt+3168 b6b60d9c4a94eac9
evidence program head buster-opt+3696 c98e027ccbeebe74
evidence program head buster-opt+528 1c50c7c6f6ebe097
evidence end

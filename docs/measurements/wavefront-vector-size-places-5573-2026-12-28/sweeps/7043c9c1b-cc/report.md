`buster-cc`, head `7043c9c1b` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dcd5325665a63304`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (17 rounds) | 1.0028 (17 rounds) | 1.0012 (19 rounds) | 1.0036 (19 rounds) | 1.0002 (17 rounds) | 1.0004 (19 rounds) | 1.0002 (19 rounds) | 0.9991 (19 rounds) | **1.0011** | 1.0036 | 0.9994 | 0.95% |
| shell | 1.0051 (21 rounds) | 1.0030 (17 rounds) | 1.0032 (21 rounds) | 1.0008 (17 rounds) | 1.0011 (17 rounds) | 1.0021 (17 rounds) | 0.9980 (17 rounds) | 1.0008 (17 rounds) | **1.0018** | 1.0051 | 1.0022 | 0.71% |
| lua33 | 1.0023 (15 rounds) | 1.0047 (17 rounds) | 0.9998 (17 rounds) | 1.0017 (17 rounds) | 1.0001 (15 rounds) | 1.0033 (17 rounds) | 1.0059 (21 rounds) | 0.9995 (17 rounds) | **1.0022** | 1.0059 | 1.0010 | 1.01% |
| musl1336 | 1.0015 (15 rounds) | 1.0032 (15 rounds) | 1.0024 (19 rounds) | 1.0005 (15 rounds) | 0.9989 (17 rounds) | 0.9995 (15 rounds) | 0.9988 (17 rounds) | 1.0024 (15 rounds) | **1.0009** | 1.0032 | 1.0004 | 1.13% |
| ctest220 | 1.0008 (19 rounds) | 1.0018 (17 rounds) | 1.0009 (19 rounds) | 1.0012 (19 rounds) | 1.0002 (19 rounds) | 0.9976 (19 rounds) | 1.0026 (21 rounds) | 1.0004 (17 rounds) | **1.0007** | 1.0026 | 1.0042 | 0.87% |

Within the 1% gate: the slowest placement reads 1.0059.
evidence result speed buster-cc sqlite3 within 1.0036
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0051
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0059
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0032
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0026
evidence input ctest220 0b1828ccf6750458

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `7043c9c1bfd7b4f6e7fda97b84376304b5933fc9` with the tree `8dc7f5022a654c7e3df31db013e8c11c15a86495`. The manifest `dcd5325665a63304` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head 7043c9c1bfd7b4f6e7fda97b84376304b5933fc9 8dc7f5022a654c7e3df31db013e8c11c15a86495
evidence program base buster-cc+0 22323ec807b5b82e
evidence program base buster-cc+1056 2fecee15ad601df2
evidence program base buster-cc+1584 2321808b2d11a490
evidence program base buster-cc+2112 8a61da75d165dd4b
evidence program base buster-cc+2640 01d63773a5158e7b
evidence program base buster-cc+3168 2f6c2a3a5e0c0ebd
evidence program base buster-cc+3696 e885551e2844d16c
evidence program base buster-cc+528 404eb80e8937cd31
evidence program head buster-cc+0 49f7e7a502fb01d5
evidence program head buster-cc+1056 abf9e6c9ad8f64ab
evidence program head buster-cc+1584 3e0eeb2d474b7ea2
evidence program head buster-cc+2112 10e429e3bc51325a
evidence program head buster-cc+2640 acf7948564304bad
evidence program head buster-cc+3168 8c79b81822cffc7f
evidence program head buster-cc+3696 2eccc18cb7d55cc2
evidence program head buster-cc+528 027911ce259d4ad7
evidence end

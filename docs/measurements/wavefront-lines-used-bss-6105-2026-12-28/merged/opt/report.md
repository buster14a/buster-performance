`buster-opt -O2`, head `f2ad19dd8` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `95815acdbb8ec7ea`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9990 (15 rounds) | 1.0019 (15 rounds) | 0.9942 (15 rounds) | 1.0025 (17 rounds) | 0.9980 (15 rounds) | 1.0009 (15 rounds) | 1.0002 (15 rounds) | 1.0013 (17 rounds) | **0.9997** | 1.0025 | 1.0009 | 1.24% |
| shell | 0.9986 (17 rounds) | 0.9976 (17 rounds) | 0.9969 (15 rounds) | 1.0023 (15 rounds) | 0.9982 (15 rounds) | 0.9988 (15 rounds) | 1.0003 (17 rounds) | 0.9970 (15 rounds) | **0.9987** | 1.0023 | 1.0005 | 1.24% |
| lua33 | 0.9963 (15 rounds) | 0.9974 (15 rounds) | 0.9990 (13 rounds) | 1.0009 (15 rounds) | 0.9982 (15 rounds) | 0.9983 (17 rounds) | 0.9969 (15 rounds) | 0.9984 (15 rounds) | **0.9982** | 1.0009 | 0.9986 | 0.62% |
| musl1336 | 0.9995 (17 rounds) | 0.9892 (15 rounds) | 1.0014 (17 rounds) | 0.9992 (19 rounds) | 0.9952 (15 rounds) | 1.0084 | 0.9971 (19 rounds) | 0.9954 (19 rounds) | **0.9982** | 1.0084 | 0.9985 | 3.01% |
| ctest220 | 0.9958 (19 rounds) | 0.9967 (17 rounds) | 1.0021 (19 rounds) | 1.0036 (19 rounds) | 1.0026 (19 rounds) | 1.0037 (19 rounds) | 0.9949 (19 rounds) | 1.0033 (17 rounds) | **1.0003** | 1.0037 | 1.0017 | 0.65% |

Within the 1% gate: the slowest placement reads 1.0084.
evidence result speed buster-opt sqlite3 within 1.0025
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0023
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0009
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0084
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0037
evidence input ctest220 0b1828ccf6750458

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `f2ad19dd8d7e356d8528b8e54bc98285ef79185e` with the tree `58c3d6e2b7f06c1fcab3f3ec95405e77b54c9c08`. The manifest `95815acdbb8ec7ea` has the hashes of what was compared.
evidence base 1c4e6c05de1031a2c9f0b822fff075fa416a6d90 3db1edd385ffb36ab708ee0e2db9ad3453b1a14d
evidence head f2ad19dd8d7e356d8528b8e54bc98285ef79185e 58c3d6e2b7f06c1fcab3f3ec95405e77b54c9c08
evidence program base buster-opt+0 f1e72c9de0891c4e
evidence program base buster-opt+1056 3ce4d4bf20be9f71
evidence program base buster-opt+1584 ce31222986ac920a
evidence program base buster-opt+2112 099e59bc202e7952
evidence program base buster-opt+2640 8689954f2d47e50e
evidence program base buster-opt+3168 5c1520ad2f3ab6ba
evidence program base buster-opt+3696 f217fd07789e38b9
evidence program base buster-opt+528 a1926d497caeef88
evidence program head buster-opt+0 8b6051fa3bb8e966
evidence program head buster-opt+1056 e72b4135077dcea3
evidence program head buster-opt+1584 0c55e4ed02bc3ed3
evidence program head buster-opt+2112 27a8a877554356e3
evidence program head buster-opt+2640 9f231430ea2b6006
evidence program head buster-opt+3168 b506b4de38fa7358
evidence program head buster-opt+3696 08cf9e87c1a95e22
evidence program head buster-opt+528 d9d1bd9d0ee4951e
evidence end

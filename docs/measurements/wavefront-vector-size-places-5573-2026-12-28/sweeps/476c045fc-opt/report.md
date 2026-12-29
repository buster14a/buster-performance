`buster-opt -O2`, head `476c045fc` over its base `3204fc704` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0c3c40fb88c1d2c8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0032 (15 rounds) | 0.9991 (15 rounds) | 1.0049 (17 rounds) | 1.0022 (15 rounds) | 0.9998 (17 rounds) | 0.9976 (15 rounds) | 1.0018 (15 rounds) | 1.0006 (17 rounds) | **1.0011** | 1.0049 | 1.0000 | 0.91% |
| shell | 1.0024 (17 rounds) | 0.9948 (15 rounds) | 1.0026 (17 rounds) | 1.0004 (17 rounds) | 1.0043 (17 rounds) | 1.0002 (15 rounds) | 0.9993 (15 rounds) | 1.0001 (15 rounds) | **1.0005** | 1.0043 | 0.9999 | 1.88% |
| lua33 | 1.0034 (15 rounds) | 1.0059 (19 rounds) | 1.0050 (17 rounds) | 1.0005 (15 rounds) | 1.0003 (15 rounds) | 1.0005 (15 rounds) | 1.0010 (15 rounds) | 0.9982 (15 rounds) | **1.0019** | 1.0059 | 0.9997 | 0.75% |
| musl1336 | 1.0053 (19 rounds) | 1.0024 (17 rounds) | 1.0091 | 0.9947 (17 rounds) | 1.0058 (23 rounds) | 1.0012 (19 rounds) | 0.9952 (19 rounds) | 0.9953 (21 rounds) | **1.0011** | 1.0091 | 1.0024 | 1.07% |
| ctest220 | 0.9967 (19 rounds) | 1.0017 (21 rounds) | 1.0048 (19 rounds) | 1.0027 (17 rounds) | 1.0022 (21 rounds) | 0.9981 (21 rounds) | 0.9978 (21 rounds) | 1.0058 (23 rounds) | **1.0012** | 1.0058 | 1.0017 | 0.98% |
| raddbg | 0.9956 (19 rounds) | 0.9985 (17 rounds) | 1.0017 (17 rounds) | 0.9970 (17 rounds) | 0.9972 (21 rounds) | 0.9980 (17 rounds) | 1.0014 (15 rounds) | 1.0005 (15 rounds) | **0.9987** | 1.0017 | 0.9988 | 1.06% |
| radbin | 0.9971 (15 rounds) | 0.9969 (19 rounds) | 0.9979 (15 rounds) | 0.9974 (19 rounds) | 1.0025 (19 rounds) | 0.9958 (15 rounds) | 0.9978 (15 rounds) | 0.9939 (21 rounds) | **0.9974** | 1.0025 | 0.9995 | 0.63% |
| lnk | 0.9980 (15 rounds) | 0.9961 (13 rounds) | 0.9997 (13 rounds) | 0.9968 (15 rounds) | 1.0015 (21 rounds) | 0.9944 (15 rounds) | 1.0002 (15 rounds) | 0.9959 (17 rounds) | **0.9978** | 1.0015 | 0.9997 | 0.52% |

Within the 1% gate: the slowest placement reads 1.0091.
evidence result speed buster-opt sqlite3 within 1.0049
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0043
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0059
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0091
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0058
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0017
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0025
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0015
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `3204fc704949d3aaa0a97cb3308b725bf3982b03` with the tree `d45449c519d7ca03d6be34e901143c5157c9ea55`, head `476c045fc3bd1ef8954677469193719718cef206` with the tree `d1d30c48b40b263e21f64e8c3381999c8938fdf0`. The manifest `0c3c40fb88c1d2c8` has the hashes of what was compared.
evidence base 3204fc704949d3aaa0a97cb3308b725bf3982b03 d45449c519d7ca03d6be34e901143c5157c9ea55
evidence head 476c045fc3bd1ef8954677469193719718cef206 d1d30c48b40b263e21f64e8c3381999c8938fdf0
evidence program base buster-opt+0 a020d02d7c7468ba
evidence program base buster-opt+1056 4272123460eeb994
evidence program base buster-opt+1584 3f182190393a01e1
evidence program base buster-opt+2112 a360425d2b9982af
evidence program base buster-opt+2640 1cee63ce2cf81c05
evidence program base buster-opt+3168 92282dc9648fb2cf
evidence program base buster-opt+3696 84ee7a2ff2f68f22
evidence program base buster-opt+528 f5592a48de08879a
evidence program head buster-opt+0 95bb8be139c10e59
evidence program head buster-opt+1056 0e5d885080c3e0a6
evidence program head buster-opt+1584 3b13364e7bced46e
evidence program head buster-opt+2112 460090a703ecb876
evidence program head buster-opt+2640 5a93209c7cd47b69
evidence program head buster-opt+3168 caa225883290b4ef
evidence program head buster-opt+3696 cf534cebafa0d127
evidence program head buster-opt+528 c238de2a4ddd5355
evidence end

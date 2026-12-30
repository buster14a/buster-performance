`buster-opt -O2`, head `c163af9b1` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `346d765b6453e348`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0031 (17 rounds) | 1.0071 | 1.0014 (17 rounds) | 1.0051 (19 rounds) | 1.0033 (19 rounds) | 1.0048 (21 rounds) | 0.9978 (15 rounds) | 1.0033 (15 rounds) | **1.0032** | 1.0071 | 1.0005 | 0.78% |
| shell | 1.0012 (17 rounds) | 1.0064 (23 rounds) | 1.0001 (19 rounds) | 1.0021 (17 rounds) | 1.0049 (19 rounds) | 1.0026 (17 rounds) | 0.9988 (15 rounds) | 1.0012 (17 rounds) | **1.0022** | 1.0064 | 1.0000 | 0.74% |

Within the 1% gate: the slowest placement reads 1.0071.
evidence result speed buster-opt sqlite3 within 1.0071
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0064
evidence input shell 3c93cce10b411fd2

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `c163af9b198248284fa22a048a5578df47239409` with the tree `1ed81155c32618488e1f981618e1a12adb25c3c6`. The manifest `346d765b6453e348` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head c163af9b198248284fa22a048a5578df47239409 1ed81155c32618488e1f981618e1a12adb25c3c6
evidence program base buster-opt+0 bdcca1f309f4d284
evidence program base buster-opt+1056 75bfd944147b376f
evidence program base buster-opt+1584 d96ffd0ddf496141
evidence program base buster-opt+2112 20f50e3ff2f56cfa
evidence program base buster-opt+2640 09bda7770024386c
evidence program base buster-opt+3168 62ab19a6739d2543
evidence program base buster-opt+3696 39e809d0bcd1ec69
evidence program base buster-opt+528 4bc3860e5f671a41
evidence program head buster-opt+0 234a453e52b3a46f
evidence program head buster-opt+1056 6d71108c73455574
evidence program head buster-opt+1584 773d24d236278765
evidence program head buster-opt+2112 75c1eaebbe7ca3dd
evidence program head buster-opt+2640 c2429eb4572fd383
evidence program head buster-opt+3168 905a628f084d74dd
evidence program head buster-opt+3696 54ba4c093a074c19
evidence program head buster-opt+528 ee97b52f77665545
evidence end

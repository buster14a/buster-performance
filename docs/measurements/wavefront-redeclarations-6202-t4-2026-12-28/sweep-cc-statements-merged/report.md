`buster-cc`, head `c163af9b1` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bff5df7983de15a9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0040 (19 rounds) | 1.0007 (19 rounds) | 1.0022 (19 rounds) | 0.9999 (19 rounds) | 1.0029 (19 rounds) | 0.9902 (19 rounds) | 1.0069 | 1.0022 (21 rounds) | **1.0011** | 1.0069 | 1.0022 | 3.69% |
| shell | 1.0051 (19 rounds) | 1.0044 (17 rounds) | 1.0005 (17 rounds) | 0.9958 (17 rounds) | 1.0035 (17 rounds) | 1.0034 (17 rounds) | 1.0027 (19 rounds) | 1.0007 (19 rounds) | **1.0020** | 1.0051 | 1.0014 | 0.81% |
| lua33 | 1.0073 | 1.0052 (19 rounds) | 0.9997 (17 rounds) | 0.9944 (15 rounds) | 1.0090 | 1.0127 (first 1.0106) | 1.0066 (23 rounds) | 1.0036 (17 rounds) | **1.0048** | 1.0127 | 1.0015 | 1.13% |
| musl1336 | 1.0003 (17 rounds) | 1.0056 (21 rounds) | 1.0042 (19 rounds) | 0.9977 (19 rounds) | 1.0047 (21 rounds) | 1.0056 (19 rounds) | 1.0036 (17 rounds) | 1.0035 (21 rounds) | **1.0031** | 1.0056 | 1.0003 | 1.19% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p2640 | 1.0127 | 1.0000 | 0.25% |

**Over the 1% gate**: the slowest placement reads 1.0127.
evidence result speed buster-cc sqlite3 within 1.0069
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0051
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0127
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0056
evidence input musl1336 704cedacf9b758d1

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `c163af9b198248284fa22a048a5578df47239409` with the tree `1ed81155c32618488e1f981618e1a12adb25c3c6`. The manifest `bff5df7983de15a9` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head c163af9b198248284fa22a048a5578df47239409 1ed81155c32618488e1f981618e1a12adb25c3c6
evidence program base buster-cc+0 22323ec807b5b82e
evidence program base buster-cc+1056 2fecee15ad601df2
evidence program base buster-cc+1584 2321808b2d11a490
evidence program base buster-cc+2112 8a61da75d165dd4b
evidence program base buster-cc+2640 01d63773a5158e7b
evidence program base buster-cc+3168 2f6c2a3a5e0c0ebd
evidence program base buster-cc+3696 e885551e2844d16c
evidence program base buster-cc+528 404eb80e8937cd31
evidence program head buster-cc+0 3695889aab520df7
evidence program head buster-cc+1056 667a12c958b1f2a9
evidence program head buster-cc+1584 2e53d51fbd89dad0
evidence program head buster-cc+2112 ba9b5257ae31a3c0
evidence program head buster-cc+2640 8705af6493234d85
evidence program head buster-cc+3168 de9b7ccaf2d95ce0
evidence program head buster-cc+3696 8cd12f693327b0d0
evidence program head buster-cc+528 7651f466805cf4c9
evidence end

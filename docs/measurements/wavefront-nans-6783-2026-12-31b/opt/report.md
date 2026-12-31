`buster-opt -O2`, head `be7bf6d07` over its base `6c8ecaa0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c1f0511a04eac5a7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (15 rounds) | 1.0012 (15 rounds) | 0.9971 (15 rounds) | 1.0017 (15 rounds) | 1.0025 (13 rounds) | 0.9918 (17 rounds) | 1.0028 (15 rounds) | 0.9987 (15 rounds) | **0.9996** | 1.0028 | 0.9996 | 0.54% |
| shell | 1.0025 (15 rounds) | 1.0011 (15 rounds) | 0.9996 (15 rounds) | 1.0050 (17 rounds) | 1.0002 (15 rounds) | 0.9949 (15 rounds) | 1.0054 (17 rounds) | 1.0020 (15 rounds) | **1.0013** | 1.0054 | 1.0003 | 0.50% |

Within the 1% gate: the slowest placement reads 1.0054.
evidence result speed buster-opt sqlite3 within 1.0028
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0054
evidence input shell 3c93cce10b411fd2

Compared: base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` with the tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`, head `be7bf6d076e885741dea6159f4f5412b52326ac2` with the tree `b703ed3fa42a8ea85429e54e1ac76abe4cbe4738`. The manifest `c1f0511a04eac5a7` has the hashes of what was compared.
evidence base 6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009 0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d
evidence head be7bf6d076e885741dea6159f4f5412b52326ac2 b703ed3fa42a8ea85429e54e1ac76abe4cbe4738
evidence program base buster-opt+0 c60db4943decbf6b
evidence program base buster-opt+1056 1d3625dab4dfac8b
evidence program base buster-opt+1584 282725ac91980938
evidence program base buster-opt+2112 505411a7ccaab9b0
evidence program base buster-opt+2640 d8437f2b57e16f79
evidence program base buster-opt+3168 72b4dec1eeb88ccf
evidence program base buster-opt+3696 5a801ea13698996d
evidence program base buster-opt+528 c011fe096e7a0783
evidence program head buster-opt+0 8f23a7db68191b17
evidence program head buster-opt+1056 2645d5da58701079
evidence program head buster-opt+1584 13ab45cae38766e9
evidence program head buster-opt+2112 a3927201ae0e9114
evidence program head buster-opt+2640 05244d8f8f516e14
evidence program head buster-opt+3168 25076313831888ce
evidence program head buster-opt+3696 d7586479c868a018
evidence program head buster-opt+528 995145e06696f93e
evidence end

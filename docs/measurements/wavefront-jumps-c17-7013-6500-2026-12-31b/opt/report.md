`buster-opt -O2`, head `440b5f2aa` over its base `6c8ecaa0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a47a993b52d06619`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 (15 rounds) | 0.9984 (15 rounds) | 0.9931 (15 rounds) | 1.0083 | 1.0025 (15 rounds) | 0.9964 (15 rounds) | 0.9980 (15 rounds) | 1.0055 (15 rounds) | **1.0004** | 1.0083 | 1.0005 | 0.35% |
| shell | 1.0028 (17 rounds) | 0.9981 (15 rounds) | 0.9961 (15 rounds) | 1.0063 (19 rounds) | 1.0022 (15 rounds) | 0.9954 (15 rounds) | 0.9968 (15 rounds) | 1.0026 (15 rounds) | **1.0000** | 1.0063 | 0.9996 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0083.
evidence result speed buster-opt sqlite3 within 1.0083
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0063
evidence input shell 3c93cce10b411fd2

Compared: base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` with the tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`, head `440b5f2aac5e09d8a000215dc29891fb37b9ae7b` with the tree `90344706664cbca8a392c9a2efe5b0f66888fe27`. The manifest `a47a993b52d06619` has the hashes of what was compared.
evidence base 6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009 0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d
evidence head 440b5f2aac5e09d8a000215dc29891fb37b9ae7b 90344706664cbca8a392c9a2efe5b0f66888fe27
evidence program base buster-opt+0 c60db4943decbf6b
evidence program base buster-opt+1056 1d3625dab4dfac8b
evidence program base buster-opt+1584 282725ac91980938
evidence program base buster-opt+2112 505411a7ccaab9b0
evidence program base buster-opt+2640 d8437f2b57e16f79
evidence program base buster-opt+3168 72b4dec1eeb88ccf
evidence program base buster-opt+3696 5a801ea13698996d
evidence program base buster-opt+528 c011fe096e7a0783
evidence program head buster-opt+0 8b875ad69a7c44f7
evidence program head buster-opt+1056 dbf78a1ee519118f
evidence program head buster-opt+1584 609658a4bce7bbbb
evidence program head buster-opt+2112 2cd3958ed74e335b
evidence program head buster-opt+2640 b5993de4727e5c57
evidence program head buster-opt+3168 7a879f11e6ae602f
evidence program head buster-opt+3696 8217d0969ca98f2f
evidence program head buster-opt+528 feb95d7df00a6e4b
evidence end

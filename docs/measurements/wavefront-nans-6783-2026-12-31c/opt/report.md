`buster-opt -O2`, head `1d13040b8` over its base `00bf30388` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d846700d75805b1d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0052 (17 rounds) | 1.0027 (15 rounds) | 1.0000 (15 rounds) | 1.0019 (15 rounds) | 1.0018 (15 rounds) | 1.0002 (15 rounds) | 0.9987 (13 rounds) | 0.9998 (15 rounds) | **1.0013** | 1.0052 | 1.0003 | 0.88% |
| shell | 1.0034 (15 rounds) | 1.0025 (15 rounds) | 0.9982 (15 rounds) | 0.9997 (15 rounds) | 0.9998 (15 rounds) | 1.0003 (15 rounds) | 0.9988 (15 rounds) | 0.9975 (15 rounds) | **1.0000** | 1.0034 | 0.9999 | 1.03% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-opt sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0034
evidence input shell 3c93cce10b411fd2

Compared: base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` with the tree `abf704c462eaa2d05fed518592bdcd546057c311`, head `1d13040b816c6348b84803c6da7ae7e4459ecb25` with the tree `608e8177db1315cd60e11bc15963c94dd1424b3f`. The manifest `d846700d75805b1d` has the hashes of what was compared.
evidence base 00bf30388af6023b859c7a0a6eb4bf7314fd1502 abf704c462eaa2d05fed518592bdcd546057c311
evidence head 1d13040b816c6348b84803c6da7ae7e4459ecb25 608e8177db1315cd60e11bc15963c94dd1424b3f
evidence program base buster-opt+0 25eedfae9c326a3f
evidence program base buster-opt+1056 7bd3f0e317d161b3
evidence program base buster-opt+1584 fc85e9d9835c0286
evidence program base buster-opt+2112 fc476d54bb69c1a3
evidence program base buster-opt+2640 9f215adf39dcdc7b
evidence program base buster-opt+3168 ebd9b7f6da530a46
evidence program base buster-opt+3696 d460c30ee2f53b20
evidence program base buster-opt+528 eb612d9199b72292
evidence program head buster-opt+0 65a7a6304271b8e6
evidence program head buster-opt+1056 84108e0187dcab62
evidence program head buster-opt+1584 2c0b6dd224fc0319
evidence program head buster-opt+2112 1f9818a67ccda52b
evidence program head buster-opt+2640 a5e48a4291d7299b
evidence program head buster-opt+3168 7150f7bd44f2ab6f
evidence program head buster-opt+3696 a681be08181cea94
evidence program head buster-opt+528 fddf6d9b4d4e2e29
evidence end

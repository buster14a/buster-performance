`buster-opt -O2`, head `349ad009e` over its base `0c50033cd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `763e82de72cd41c5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0079 | 0.9997 (15 rounds) | 0.9975 (15 rounds) | 1.0026 (15 rounds) | 1.0046 (15 rounds) | 1.0029 (15 rounds) | 0.9973 (15 rounds) | 1.0015 (15 rounds) | **1.0017** | 1.0079 | 0.9988 | 0.80% |
| shell | 1.0036 (15 rounds) | 1.0002 (15 rounds) | 0.9982 (15 rounds) | 1.0041 (17 rounds) | 1.0013 (15 rounds) | 1.0007 (15 rounds) | 0.9959 (15 rounds) | 1.0046 (17 rounds) | **1.0011** | 1.0046 | 0.9999 | 1.35% |

Within the 1% gate: the slowest placement reads 1.0079.
evidence result speed buster-opt sqlite3 within 1.0079
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0046
evidence input shell 3c93cce10b411fd2

Compared: base `0c50033cd134d35cdd21cc1d48d7047ffa3ca68a` with the tree `3ff921ca072af788522ca4ba1e9d286a4255ad9c`, head `349ad009e1a92b573f3ea9122dcef34de785e90b` with the tree `485229846afb6f1ce854626d66cc838976646c67`. The manifest `763e82de72cd41c5` has the hashes of what was compared.
evidence base 0c50033cd134d35cdd21cc1d48d7047ffa3ca68a 3ff921ca072af788522ca4ba1e9d286a4255ad9c
evidence head 349ad009e1a92b573f3ea9122dcef34de785e90b 485229846afb6f1ce854626d66cc838976646c67
evidence program base buster-opt+0 fed3e8b5f4f67a1e
evidence program base buster-opt+1056 9e2f875da4695a43
evidence program base buster-opt+1584 97f09681dba7ad7b
evidence program base buster-opt+2112 26a5ef1024c6d822
evidence program base buster-opt+2640 4285da9bd2c23056
evidence program base buster-opt+3168 b9b75183b1aeb34c
evidence program base buster-opt+3696 99e00a83ba6ed0c2
evidence program base buster-opt+528 9dedff9c9ed7140f
evidence program head buster-opt+0 b94a44e408065adf
evidence program head buster-opt+1056 83cf892d308659d1
evidence program head buster-opt+1584 91c997b3ec55afdb
evidence program head buster-opt+2112 40e32614abf2440f
evidence program head buster-opt+2640 fa7aaf42b713537a
evidence program head buster-opt+3168 e1658e2d532c24dc
evidence program head buster-opt+3696 fc43dda5ea21c873
evidence program head buster-opt+528 f3608e03b8c25d22
evidence end

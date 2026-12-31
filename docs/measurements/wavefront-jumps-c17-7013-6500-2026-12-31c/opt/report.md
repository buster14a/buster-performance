`buster-opt -O2`, head `d8f03ad76` over its base `00bf30388` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4a202471f2dad174`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0024 (15 rounds) | 1.0084 | 0.9994 (15 rounds) | 1.0018 (15 rounds) | 0.9994 (15 rounds) | 1.0050 (17 rounds) | 1.0000 (15 rounds) | 0.9972 (15 rounds) | **1.0017** | 1.0084 | 0.9995 | 0.91% |
| shell | 1.0008 (15 rounds) | 1.0018 (15 rounds) | 0.9964 (15 rounds) | 1.0058 (17 rounds) | 0.9997 (15 rounds) | 1.0047 (17 rounds) | 0.9993 (15 rounds) | 1.0024 (15 rounds) | **1.0014** | 1.0058 | 0.9994 | 1.12% |

Within the 1% gate: the slowest placement reads 1.0084.
evidence result speed buster-opt sqlite3 within 1.0084
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0058
evidence input shell 3c93cce10b411fd2

Compared: base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` with the tree `abf704c462eaa2d05fed518592bdcd546057c311`, head `d8f03ad76bea01ff4bc68838585f2d6317fc13a1` with the tree `1b42b108df3ee5df8747648ad4e2e635757e85ec`. The manifest `4a202471f2dad174` has the hashes of what was compared.
evidence base 00bf30388af6023b859c7a0a6eb4bf7314fd1502 abf704c462eaa2d05fed518592bdcd546057c311
evidence head d8f03ad76bea01ff4bc68838585f2d6317fc13a1 1b42b108df3ee5df8747648ad4e2e635757e85ec
evidence program base buster-opt+0 25eedfae9c326a3f
evidence program base buster-opt+1056 7bd3f0e317d161b3
evidence program base buster-opt+1584 fc85e9d9835c0286
evidence program base buster-opt+2112 fc476d54bb69c1a3
evidence program base buster-opt+2640 9f215adf39dcdc7b
evidence program base buster-opt+3168 ebd9b7f6da530a46
evidence program base buster-opt+3696 d460c30ee2f53b20
evidence program base buster-opt+528 eb612d9199b72292
evidence program head buster-opt+0 fc153c6f46c8e0ca
evidence program head buster-opt+1056 941cf8c7dcc0eb0f
evidence program head buster-opt+1584 8babf1eb70cb7b91
evidence program head buster-opt+2112 65937e50cc6d797f
evidence program head buster-opt+2640 8be6e3f034cce78f
evidence program head buster-opt+3168 07fd5b781e6f7647
evidence program head buster-opt+3696 2d4359bec789ee5f
evidence program head buster-opt+528 8d153bc18e25ed13
evidence end

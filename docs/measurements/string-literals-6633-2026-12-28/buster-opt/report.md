`buster-opt -O2`, head `e15088107` over its base `ae2a72ab9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a8a2c58e642f23bd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9983 (15 rounds) | 1.0033 (21 rounds) | 1.0041 (19 rounds) | 1.0003 (17 rounds) | 0.9998 (17 rounds) | 1.0032 (17 rounds) | 1.0003 (15 rounds) | 1.0034 (17 rounds) | **1.0016** | 1.0041 | 1.0004 | 0.38% |
| shell | 0.9940 (15 rounds) | 1.0001 (21 rounds) | 1.0043 (19 rounds) | 0.9961 (19 rounds) | 1.0027 (19 rounds) | 1.0019 (19 rounds) | 0.9989 (17 rounds) | 0.9995 (15 rounds) | **0.9997** | 1.0043 | 1.0016 | 0.86% |

Within the 1% gate: the slowest placement reads 1.0043.
evidence result speed buster-opt sqlite3 within 1.0041
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0043
evidence input shell 3c93cce10b411fd2

Compared: base `ae2a72ab943770af56b7a17021971683152c487e` with the tree `16454a8a1d665004e1109f3be2cf9da11e021ea8`, head `e15088107a177a8e6c661879dec14cc7c93b5fcc` with the tree `5df06c26f533e2ef1a3b1b4e01d3710e24dc645d`. The manifest `a8a2c58e642f23bd` has the hashes of what was compared.
evidence base ae2a72ab943770af56b7a17021971683152c487e 16454a8a1d665004e1109f3be2cf9da11e021ea8
evidence head e15088107a177a8e6c661879dec14cc7c93b5fcc 5df06c26f533e2ef1a3b1b4e01d3710e24dc645d
evidence program base buster-opt+0 fcd2af61480598b6
evidence program base buster-opt+1056 d61dded0d606737b
evidence program base buster-opt+1584 3ac0b408e6b48723
evidence program base buster-opt+2112 f60cb965b4c0d0c3
evidence program base buster-opt+2640 26fd0b96292456ef
evidence program base buster-opt+3168 b09b6be7e0d7a82d
evidence program base buster-opt+3696 af0e7393d86d177a
evidence program base buster-opt+528 f08255b4dab81e9d
evidence program head buster-opt+0 88b6aaa0d9eb85f2
evidence program head buster-opt+1056 38d4315b9babe97f
evidence program head buster-opt+1584 73b25d6105ae8064
evidence program head buster-opt+2112 1dfdc53f7c982983
evidence program head buster-opt+2640 ee34e04d8078e8e2
evidence program head buster-opt+3168 debbee4b3e316997
evidence program head buster-opt+3696 94a61038b106abab
evidence program head buster-opt+528 01fc0a8b4fdd6ff5
evidence end

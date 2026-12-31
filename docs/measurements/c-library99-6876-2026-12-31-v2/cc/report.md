`buster-cc`, head `894c4afb1` over its base `d49b4c67c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a9be19190b657d36`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0011 (19 rounds) | 0.9990 (19 rounds) | 1.0006 (21 rounds) | 1.0002 (19 rounds) | 0.9959 (17 rounds) | 0.9996 (17 rounds) | 1.0033 (17 rounds) | 1.0001 (17 rounds) | **1.0000** | 1.0033 | 1.0013 | 2.13% |
| shell | 0.9994 (17 rounds) | 0.9972 (19 rounds) | 1.0042 (19 rounds) | 0.9974 (17 rounds) | 0.9997 (17 rounds) | 0.9987 (17 rounds) | 1.0005 (17 rounds) | 0.9981 (15 rounds) | **0.9994** | 1.0042 | 1.0000 | 0.78% |

Within the 1% gate: the slowest placement reads 1.0042.
evidence result speed buster-cc sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0042
evidence input shell 3c93cce10b411fd2

Compared: base `d49b4c67ccd71635eb22c2e81bf0d250dbf24956` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`, head `894c4afb1542bb05930caf8bba98853d861f07c9` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`. The manifest `a9be19190b657d36` has the hashes of what was compared.
evidence base d49b4c67ccd71635eb22c2e81bf0d250dbf24956 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence head 894c4afb1542bb05930caf8bba98853d861f07c9 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence program base buster-cc+0 9472b865a8cb8d17
evidence program base buster-cc+1056 6fd9d4cd58ed2958
evidence program base buster-cc+1584 e96ba9b8052831d3
evidence program base buster-cc+2112 3f85d2db763cb9b4
evidence program base buster-cc+2640 d576882ee23375d9
evidence program base buster-cc+3168 a523028215ca3f86
evidence program base buster-cc+3696 f041e5798901dcbd
evidence program base buster-cc+528 ea6b49fe61109bb4
evidence program head buster-cc+0 9f0f4c5be51ea721
evidence program head buster-cc+1056 64f4e557037edc5c
evidence program head buster-cc+1584 9c38f77e154c5f0e
evidence program head buster-cc+2112 a6071ad52845f385
evidence program head buster-cc+2640 71ac02721d493afe
evidence program head buster-cc+3168 0a38832e3fc315b5
evidence program head buster-cc+3696 d2d502b5ced1dd50
evidence program head buster-cc+528 07ffe43ff8d52975
evidence end

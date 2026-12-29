`buster-opt -O2`, head `41cd6fc2f` over its base `e0ea14e56` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f1859ff2d5e8e527`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9990 (23 rounds) | 1.0006 (15 rounds) | 0.9988 (17 rounds) | 1.0025 (15 rounds) | 1.0061 (19 rounds) | 0.9986 (15 rounds) | 0.9996 (17 rounds) | 1.0007 (17 rounds) | **1.0008** | 1.0061 | 1.0005 | 0.90% |
| shell | 1.0027 (15 rounds) | 1.0030 (15 rounds) | 0.9937 (15 rounds) | 0.9988 (15 rounds) | 1.0012 (15 rounds) | 0.9996 (17 rounds) | 0.9953 (17 rounds) | 1.0006 (17 rounds) | **0.9994** | 1.0030 | 0.9998 | 0.92% |
| lua33 | 1.0020 (15 rounds) | 1.0022 (17 rounds) | 0.9946 (15 rounds) | 1.0014 (15 rounds) | 1.0019 (15 rounds) | 0.9978 (17 rounds) | 0.9974 (15 rounds) | 0.9986 (17 rounds) | **0.9995** | 1.0022 | 1.0012 | 0.76% |
| musl1336 | 0.9999 (23 rounds) | 1.0037 (19 rounds) | 0.9891 (17 rounds) | 0.9994 (17 rounds) | 1.0027 (17 rounds) | 1.0014 (15 rounds) | 1.0031 (17 rounds) | 1.0086 | **1.0010** | 1.0086 | 0.9979 | 1.99% |
| ctest220 | 1.0020 (21 rounds) | 1.0009 (19 rounds) | 0.9962 (19 rounds) | 0.9972 (21 rounds) | 0.9977 (19 rounds) | 1.0002 (23 rounds) | 1.0037 (21 rounds) | 0.9982 (19 rounds) | **0.9995** | 1.0037 | 1.0006 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0086.
evidence result speed buster-opt sqlite3 within 1.0061
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0030
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0022
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0086
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0037
evidence input ctest220 0b1828ccf6750458

Compared: base `e0ea14e56801a059f111fd971956f3f043db1573` with the tree `c0725915a907ef9adc96ece117f74fa3424960b9`, head `41cd6fc2fd00d76da51ae21e4735444627bededd` with the tree `24e2a1c5bef679af3421555293799f7ee412ad83`. The manifest `f1859ff2d5e8e527` has the hashes of what was compared.
evidence base e0ea14e56801a059f111fd971956f3f043db1573 c0725915a907ef9adc96ece117f74fa3424960b9
evidence head 41cd6fc2fd00d76da51ae21e4735444627bededd 24e2a1c5bef679af3421555293799f7ee412ad83
evidence program base buster-opt+0 71d69ce22752cd78
evidence program base buster-opt+1056 0e0c66887bfebd3f
evidence program base buster-opt+1584 44986f0b6a726b3a
evidence program base buster-opt+2112 59f87ac53d6402a9
evidence program base buster-opt+2640 57a94ab44affe362
evidence program base buster-opt+3168 a571cd1e49aacc74
evidence program base buster-opt+3696 ecb8e8d53e54adfe
evidence program base buster-opt+528 914c4fe7abda7d62
evidence program head buster-opt+0 3b6818dd21dce956
evidence program head buster-opt+1056 85d150ec13cf8d45
evidence program head buster-opt+1584 7e3a532a7b2d80e7
evidence program head buster-opt+2112 2c8ae5150b88530b
evidence program head buster-opt+2640 fb542031b73ff5f3
evidence program head buster-opt+3168 aad1af8376ea3d6b
evidence program head buster-opt+3696 55ce6e8e9ef42881
evidence program head buster-opt+528 7b436a37b9513b25
evidence end

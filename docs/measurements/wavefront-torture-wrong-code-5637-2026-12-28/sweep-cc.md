`buster-cc`, head `1fdf1eca9` over its base `87f7c0909` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `39869f161f110344`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 (17 rounds) | 1.0010 (17 rounds) | 0.9994 (19 rounds) | 1.0005 (23 rounds) | 1.0040 (17 rounds) | 1.0014 (17 rounds) | 0.9981 (17 rounds) | 1.0017 (15 rounds) | **1.0006** | 1.0040 | 1.0001 | 0.71% |
| shell | 1.0002 (19 rounds) | 1.0047 (19 rounds) | 0.9996 (19 rounds) | 1.0045 | 0.9976 (15 rounds) | 1.0020 (17 rounds) | 0.9997 (17 rounds) | 0.9989 (17 rounds) | **1.0009** | 1.0047 | 1.0008 | 1.16% |
| lua33 | 0.9944 (17 rounds) | 1.0010 (17 rounds) | 1.0009 (17 rounds) | 1.0031 (17 rounds) | 1.0020 (17 rounds) | 0.9995 (15 rounds) | 0.9956 (15 rounds) | 1.0008 (15 rounds) | **0.9997** | 1.0031 | 0.9994 | 1.34% |
| musl1336 | 0.9991 (17 rounds) | 0.9980 (17 rounds) | 0.9966 (15 rounds) | 0.9993 (17 rounds) | 0.9993 (17 rounds) | 0.9999 (13 rounds) | 0.9981 (15 rounds) | 0.9966 (15 rounds) | **0.9983** | 0.9999 | 0.9990 | 0.64% |
| ctest220 | 0.9980 (21 rounds) | 1.0001 (23 rounds) | 0.9962 (19 rounds) | 1.0013 (19 rounds) | 1.0007 (21 rounds) | 1.0006 (19 rounds) | 0.9970 (21 rounds) | 0.9992 (17 rounds) | **0.9991** | 1.0013 | 1.0020 | 0.89% |

Within the 1% gate: the slowest placement reads 1.0047.

Compared: base `87f7c090932de8b4b77e5113347c2f82e1e1a088` with the tree `f1fd88cbbbf8c0fbedbb75d659e7bb6cafba7a74`, head `1fdf1eca93a19c75948a4a05db1b999e5c44c2ea` with the tree `ba553722856a808de5bf082d9ca6e9486f1ac48b`. The manifest `39869f161f110344` has the hashes of what was compared.

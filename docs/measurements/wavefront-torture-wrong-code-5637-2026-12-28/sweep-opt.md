`buster-opt -O2`, head `1fdf1eca9` over its base `87f7c0909` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5a4e1941bf64512a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0033 (17 rounds) | 1.0000 (15 rounds) | 1.0009 (13 rounds) | 0.9946 (15 rounds) | 1.0023 (15 rounds) | 0.9975 (15 rounds) | 1.0030 (15 rounds) | 0.9961 (17 rounds) | **0.9997** | 1.0033 | 0.9995 | 0.51% |
| shell | 1.0010 (15 rounds) | 1.0041 (17 rounds) | 0.9971 (15 rounds) | 0.9987 (17 rounds) | 1.0006 (15 rounds) | 0.9955 (15 rounds) | 0.9998 (15 rounds) | 0.9976 (19 rounds) | **0.9993** | 1.0041 | 1.0005 | 0.52% |
| lua33 | 1.0004 (15 rounds) | 0.9977 (15 rounds) | 0.9975 (15 rounds) | 0.9965 (15 rounds) | 0.9991 (15 rounds) | 0.9976 (15 rounds) | 0.9974 (15 rounds) | 0.9982 (17 rounds) | **0.9980** | 1.0004 | 0.9995 | 0.80% |
| musl1336 | 1.0064 (21 rounds) | 0.9944 (17 rounds) | 1.0025 (17 rounds) | 0.9994 (19 rounds) | 0.9977 (17 rounds) | 0.9964 (15 rounds) | 0.9906 (17 rounds) | 1.0022 (15 rounds) | **0.9987** | 1.0064 | 1.0010 | 1.73% |
| ctest220 | 1.0033 (19 rounds) | 1.0032 (19 rounds) | 1.0042 (19 rounds) | 0.9966 (17 rounds) | 1.0004 (19 rounds) | 1.0006 (19 rounds) | 0.9990 (19 rounds) | 1.0055 (21 rounds) | **1.0016** | 1.0055 | 1.0020 | 1.51% |

Within the 1% gate: the slowest placement reads 1.0064.

Compared: base `87f7c090932de8b4b77e5113347c2f82e1e1a088` with the tree `f1fd88cbbbf8c0fbedbb75d659e7bb6cafba7a74`, head `1fdf1eca93a19c75948a4a05db1b999e5c44c2ea` with the tree `ba553722856a808de5bf082d9ca6e9486f1ac48b`. The manifest `5a4e1941bf64512a` has the hashes of what was compared.

`buster-opt -O2`, head `e40b33c73` over its base `5752ce0ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4ce0de11f7925bf9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9976 (15 rounds) | 0.9901 (13 rounds) | 0.9973 (17 rounds) | 1.0047 (21 rounds) | 1.0013 (19 rounds) | 0.9915 (17 rounds) | 0.9936 (17 rounds) | 1.0075 | **0.9979** | 1.0075 | 0.9976 | 1.82% |
| shell | 0.9977 (17 rounds) | 0.9957 (15 rounds) | 0.9964 (15 rounds) | 1.0044 (19 rounds) | 0.9996 (19 rounds) | 0.9952 (19 rounds) | 0.9941 (17 rounds) | 1.0027 (17 rounds) | **0.9982** | 1.0044 | 1.0000 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0075.
evidence result speed buster-opt sqlite3 within 1.0075
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0044
evidence input shell 3c93cce10b411fd2

Compared: base `5752ce0abef52f8c0fc373474ddd4a66a6db0702` with the tree `d35262e3f1a403a6dc420fe4de44e29430d1e566`, head `e40b33c737f18afdcf9ced19c4713d70948323f6` with the tree `ebcb76932f523e683e8fc396292ae3b9f826e4cd`. The manifest `4ce0de11f7925bf9` has the hashes of what was compared.
evidence base 5752ce0abef52f8c0fc373474ddd4a66a6db0702 d35262e3f1a403a6dc420fe4de44e29430d1e566
evidence head e40b33c737f18afdcf9ced19c4713d70948323f6 ebcb76932f523e683e8fc396292ae3b9f826e4cd
evidence program base buster-opt+0 0782065aa98a4cc6
evidence program base buster-opt+1056 53765d44c3570686
evidence program base buster-opt+1584 7d9cd18c53d3fceb
evidence program base buster-opt+2112 afb0e81d606492b7
evidence program base buster-opt+2640 82a1dc494313f266
evidence program base buster-opt+3168 1c144ba163175069
evidence program base buster-opt+3696 1e4597baead1038e
evidence program base buster-opt+528 9b3f7a2db77e8258
evidence program head buster-opt+0 f4fe23fbc9eb9fdb
evidence program head buster-opt+1056 d9e4e2b65c43d909
evidence program head buster-opt+1584 e7e4999b4a35c880
evidence program head buster-opt+2112 ec511c5077b11442
evidence program head buster-opt+2640 d598793543d1525f
evidence program head buster-opt+3168 d28e67e8277f2f52
evidence program head buster-opt+3696 697fe38d15a192a6
evidence program head buster-opt+528 ef40755e0cab09d1
evidence end

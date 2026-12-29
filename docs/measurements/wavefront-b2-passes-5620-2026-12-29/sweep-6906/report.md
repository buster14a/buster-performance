`buster-opt -O2`, head `04131333d` over its base `43a150287` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `37fb58b09da0ab45`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 (13 rounds) | 1.0019 (15 rounds) | 0.9993 (15 rounds) | 1.0008 (15 rounds) | 1.0009 (17 rounds) | 1.0019 (15 rounds) | 0.9992 (15 rounds) | 1.0005 (15 rounds) | **1.0007** | 1.0019 | 0.9999 | 0.68% |
| shell | 0.9980 (15 rounds) | 1.0001 (17 rounds) | 0.9999 (15 rounds) | 1.0003 (17 rounds) | 0.9990 (17 rounds) | 0.9989 (17 rounds) | 0.9986 (15 rounds) | 0.9996 (17 rounds) | **0.9993** | 1.0003 | 1.0005 | 0.80% |

Within the 1% gate: the slowest placement reads 1.0019.
evidence result speed buster-opt sqlite3 within 1.0019
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0003
evidence input shell 3c93cce10b411fd2

Compared: base `43a1502876d5bf4914bf608f6b85a3b68e56313f` with the tree `9da8bee4da45aa2833ae09559e3c34402aeff8c2`, head `04131333dec927e0217a7cb3d994e9c6675aefa1` with the tree `a20334ccd11f3dbc088f2a3813ba2e5d6bb27202`. The manifest `37fb58b09da0ab45` has the hashes of what was compared.
evidence base 43a1502876d5bf4914bf608f6b85a3b68e56313f 9da8bee4da45aa2833ae09559e3c34402aeff8c2
evidence head 04131333dec927e0217a7cb3d994e9c6675aefa1 a20334ccd11f3dbc088f2a3813ba2e5d6bb27202
evidence program base buster-opt+0 deb4d9d575fbae86
evidence program base buster-opt+1056 6ce4cb755cd7d278
evidence program base buster-opt+1584 889704e18d0dc6ab
evidence program base buster-opt+2112 7456207a92e23b04
evidence program base buster-opt+2640 8f708acf562ae304
evidence program base buster-opt+3168 730e8930fa21764b
evidence program base buster-opt+3696 b2d41a2a80dbd57d
evidence program base buster-opt+528 2afb7ef2b2a949eb
evidence program head buster-opt+0 5a1dbc8cb40f9f3f
evidence program head buster-opt+1056 49c4899aa385c28f
evidence program head buster-opt+1584 d29fcf8e92900364
evidence program head buster-opt+2112 0dea5306fe723bf3
evidence program head buster-opt+2640 679bb13cb2662483
evidence program head buster-opt+3168 4760b7aa69c67723
evidence program head buster-opt+3696 45c1bcb5e4dd4a06
evidence program head buster-opt+528 f5695631a0f262a4
evidence end

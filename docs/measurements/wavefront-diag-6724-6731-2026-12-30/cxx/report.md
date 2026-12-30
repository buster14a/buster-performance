`buster-cxx`, head `554e0d225` over its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9b97e35c5d616d9e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9995 (19 rounds) | 0.9978 (17 rounds) | 0.9984 (19 rounds) | 0.9982 (17 rounds) | 1.0024 (19 rounds) | 0.9978 (17 rounds) | 0.9980 (17 rounds) | 0.9970 (19 rounds) | **0.9986** | 1.0024 | 1.0014 | 0.96% |

Within the 1% gate: the slowest placement reads 1.0024.
evidence result speed buster-cxx headers within 1.0024

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9` with the tree `3e720cee2fc12180216162c337403dfdd0cd0d34`. The manifest `9b97e35c5d616d9e` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head 554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9 3e720cee2fc12180216162c337403dfdd0cd0d34
evidence program base buster-cxx+0 06242c42790fd110
evidence program base buster-cxx+1056 8cc169f21da4d513
evidence program base buster-cxx+1584 7749cb1986fd16d4
evidence program base buster-cxx+2112 453eb5bd38f0dd43
evidence program base buster-cxx+2640 6701b538cffd9ff6
evidence program base buster-cxx+3168 0fe5715c1371caac
evidence program base buster-cxx+3696 50d385b050109c72
evidence program base buster-cxx+528 3fe810c0a31afbdb
evidence program head buster-cxx+0 bcc9b53ea2b91897
evidence program head buster-cxx+1056 f2dde74de3339223
evidence program head buster-cxx+1584 952b521f4add1aa6
evidence program head buster-cxx+2112 2132c02e624eae3d
evidence program head buster-cxx+2640 09f34ea0a80ef7bd
evidence program head buster-cxx+3168 a01b8610658e0deb
evidence program head buster-cxx+3696 7e28cc6dcbcf6cd8
evidence program head buster-cxx+528 958adf96d292da0f
evidence end

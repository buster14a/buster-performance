`buster-cxx`, head `c944b513e` over its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0c800e9969befa31`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9991 (21 rounds) | 0.9960 (23 rounds) | 0.9998 (21 rounds) | 1.0011 (21 rounds) | 0.9962 (19 rounds) | 0.9948 (19 rounds) | 0.9993 (17 rounds) | 0.9960 (17 rounds) | **0.9978** | 1.0011 | 1.0014 | 1.00% |

Within the 1% gate: the slowest placement reads 1.0011.
evidence result speed buster-cxx headers within 1.0011

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `c944b513e8f0b8d801bfd9d68612b54b4352b175` with the tree `c2e51e0b49eb6fc55371eee9b058f917eb8a1a38`. The manifest `0c800e9969befa31` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head c944b513e8f0b8d801bfd9d68612b54b4352b175 c2e51e0b49eb6fc55371eee9b058f917eb8a1a38
evidence program base buster-cxx+0 f09827f9b679e3b9
evidence program base buster-cxx+1056 2af0c07dcbecc5fe
evidence program base buster-cxx+1584 d08b2b62c352ffb0
evidence program base buster-cxx+2112 5f7b5906c88c7c46
evidence program base buster-cxx+2640 1c4afcb2418e7d8a
evidence program base buster-cxx+3168 ce9951c928e48f3a
evidence program base buster-cxx+3696 67c8e8a4d9d44238
evidence program base buster-cxx+528 a1621668383d47ae
evidence program head buster-cxx+0 e0d916374bf9487a
evidence program head buster-cxx+1056 247aa4f8ca34afe6
evidence program head buster-cxx+1584 a8f09490b04e9028
evidence program head buster-cxx+2112 099170629a78a466
evidence program head buster-cxx+2640 f7b941b8d1f934ee
evidence program head buster-cxx+3168 5a516e21fb43da98
evidence program head buster-cxx+3696 df2faaa6c9903d51
evidence program head buster-cxx+528 106ff549b393d457
evidence end

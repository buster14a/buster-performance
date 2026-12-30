`buster-cxx`, head `423784206` over its base `050e9117b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1a24383496565f1c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9967 (17 rounds) | 1.0025 (17 rounds) | 0.9995 (17 rounds) | 1.0023 (17 rounds) | 1.0017 (17 rounds) | 1.0022 (17 rounds) | 0.9967 (17 rounds) | 0.9981 (17 rounds) | **1.0000** | 1.0025 | 0.9991 | 0.74% |

Within the 1% gate: the slowest placement reads 1.0025.
evidence result speed buster-cxx headers within 1.0025

Compared: base `050e9117b9cfe11fd044aa13e3459f9e8c08a0a6` with the tree `030c3f735af42de8855f889c37c5599ec794623b`, head `423784206c0bf96baa728fedb308bf6ad531aa77` with the tree `e0f6498ae958a3727a8f9940829983e466a62778`. The manifest `1a24383496565f1c` has the hashes of what was compared.
evidence base 050e9117b9cfe11fd044aa13e3459f9e8c08a0a6 030c3f735af42de8855f889c37c5599ec794623b
evidence head 423784206c0bf96baa728fedb308bf6ad531aa77 e0f6498ae958a3727a8f9940829983e466a62778
evidence program base buster-cxx+0 7133a35b68cc243d
evidence program base buster-cxx+1056 bf1020499c8be0bf
evidence program base buster-cxx+1584 31cb91595053ee2e
evidence program base buster-cxx+2112 92c0541432cf739f
evidence program base buster-cxx+2640 3ae0c44b13a8ba92
evidence program base buster-cxx+3168 f0c20fa94436def2
evidence program base buster-cxx+3696 cbe53717c1ef1fd1
evidence program base buster-cxx+528 b2c4ae3fd66a1854
evidence program head buster-cxx+0 6f1b91bd2382bb8b
evidence program head buster-cxx+1056 1d3e6fb785c0346a
evidence program head buster-cxx+1584 cb8483f7f43e1db8
evidence program head buster-cxx+2112 c6ab5e40c256758e
evidence program head buster-cxx+2640 f970e194ec766372
evidence program head buster-cxx+3168 2fd442a9d22e6504
evidence program head buster-cxx+3696 1c35d70d9c1d05aa
evidence program head buster-cxx+528 f559cc8c86508400
evidence end

`buster-opt -O2`, head `e1d32da5e` over its base `c794aeb0b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `543fd3a29d3d317c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 (15 rounds) | 1.0033 (17 rounds) | 0.9968 (21 rounds) | 1.0007 (15 rounds) | 1.0014 (15 rounds) | 1.0036 (15 rounds) | 0.9984 (15 rounds) | 1.0060 (19 rounds) | **1.0013** | 1.0060 | 1.0019 | 2.11% |
| shell | 0.9962 (15 rounds) | 1.0010 (15 rounds) | 0.9994 (15 rounds) | 0.9991 (15 rounds) | 1.0039 (17 rounds) | 1.0009 (15 rounds) | 0.9987 (15 rounds) | 1.0013 (15 rounds) | **1.0000** | 1.0039 | 0.9989 | 1.25% |

Within the 1% gate: the slowest placement reads 1.0060.
evidence result speed buster-opt sqlite3 within 1.0060
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0039
evidence input shell 3c93cce10b411fd2

Compared: base `c794aeb0bb8db60527385fda66cb0d1ca9067625` with the tree `9e38505bb7eda5551c1799dd385d23f60e6ab547`, head `e1d32da5eb9293df22d8c33cf4151904c24b3dca` with the tree `1e848724416a7dde5ef3554639ab6ec555761332`. The manifest `543fd3a29d3d317c` has the hashes of what was compared.
evidence base c794aeb0bb8db60527385fda66cb0d1ca9067625 9e38505bb7eda5551c1799dd385d23f60e6ab547
evidence head e1d32da5eb9293df22d8c33cf4151904c24b3dca 1e848724416a7dde5ef3554639ab6ec555761332
evidence program base buster-opt+0 e4c6a649036afe0b
evidence program base buster-opt+1056 81c8f6a48c421fbf
evidence program base buster-opt+1584 3c50224ef09a2b4f
evidence program base buster-opt+2112 28351c418b254e07
evidence program base buster-opt+2640 2198e8fecdf53267
evidence program base buster-opt+3168 66bc5e0f6b809f5b
evidence program base buster-opt+3696 bc1d560026497c14
evidence program base buster-opt+528 0dfb661c55b65f2a
evidence program head buster-opt+0 099448ac8d152159
evidence program head buster-opt+1056 991ac726080e9116
evidence program head buster-opt+1584 c449d0f37274534b
evidence program head buster-opt+2112 4947bb41d1375c17
evidence program head buster-opt+2640 6bf753fb39658859
evidence program head buster-opt+3168 b13f3fb8014d0b77
evidence program head buster-opt+3696 54c11f8b434d140b
evidence program head buster-opt+528 c6ccf29fa5bbe522
evidence end

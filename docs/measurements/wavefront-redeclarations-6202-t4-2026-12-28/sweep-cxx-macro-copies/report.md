`buster-cxx`, head `82724c2a9` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `452584586e2b2efd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0014 (19 rounds) | 0.9980 (17 rounds) | 0.9991 (17 rounds) | 0.9986 (17 rounds) | 0.9997 (17 rounds) | 1.0028 (19 rounds) | 0.9988 (17 rounds) | 0.9995 (17 rounds) | **0.9997** | 1.0028 | 0.9995 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0028.
evidence result speed buster-cxx headers within 1.0028

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `82724c2a9959d97ac94555dfcbce5bd6f2abdc39` with the tree `cfc40d00c1196ae712a836a1bbcdee0dd994d439`. The manifest `452584586e2b2efd` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 82724c2a9959d97ac94555dfcbce5bd6f2abdc39 cfc40d00c1196ae712a836a1bbcdee0dd994d439
evidence program base buster-cxx+0 72f5ba26287b6934
evidence program base buster-cxx+1056 51778393d89e0548
evidence program base buster-cxx+1584 d02a99ad904b3149
evidence program base buster-cxx+2112 7aadc28578a05bb3
evidence program base buster-cxx+2640 1943db7c069b62f0
evidence program base buster-cxx+3168 0365f506988425c1
evidence program base buster-cxx+3696 340de6c4b43ed3c0
evidence program base buster-cxx+528 2144c9aa172130a1
evidence program head buster-cxx+0 24c4fa9e812d1e2c
evidence program head buster-cxx+1056 5bd121c478dc6ae8
evidence program head buster-cxx+1584 1be00ec3c841b2b7
evidence program head buster-cxx+2112 9564720657a51225
evidence program head buster-cxx+2640 2364f0354605b1a5
evidence program head buster-cxx+3168 a228786d6b40ec75
evidence program head buster-cxx+3696 f257196bab129862
evidence program head buster-cxx+528 0af1c47ca1d3e537
evidence end

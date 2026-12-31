`buster-cxx`, head `d3f1ffd62` over its base `f76995792` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1c6b4e5cce7c508a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9995 (19 rounds) | 1.0001 (15 rounds) | 1.0006 (17 rounds) | 0.9982 (15 rounds) | 1.0026 (15 rounds) | 0.9955 (15 rounds) | 1.0008 (17 rounds) | 1.0015 (17 rounds) | **0.9998** | 1.0026 | 0.9987 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0026.
evidence result speed buster-cxx headers within 1.0026

Compared: base `f76995792952c7bd3fd0cc9cb8de23e4b2696b4f` with the tree `8e811fec6081b02467a15d47551ef4e7b330094e`, head `d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c` with the tree `638c2d3d7b196649e391be1ed5d76b14e36eb2af`. The manifest `1c6b4e5cce7c508a` has the hashes of what was compared.
evidence base f76995792952c7bd3fd0cc9cb8de23e4b2696b4f 8e811fec6081b02467a15d47551ef4e7b330094e
evidence head d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c 638c2d3d7b196649e391be1ed5d76b14e36eb2af
evidence program base buster-cxx+0 85e2110e471589ac
evidence program base buster-cxx+1056 c861cffde19217c5
evidence program base buster-cxx+1584 c94d0b83ff956d72
evidence program base buster-cxx+2112 197f1f8322ddeffd
evidence program base buster-cxx+2640 22785a498255ee43
evidence program base buster-cxx+3168 373013429b298d15
evidence program base buster-cxx+3696 17ab7e24a4e87c2e
evidence program base buster-cxx+528 4044f48d02bda0b2
evidence program head buster-cxx+0 85e2110e471589ac
evidence program head buster-cxx+1056 c861cffde19217c5
evidence program head buster-cxx+1584 c94d0b83ff956d72
evidence program head buster-cxx+2112 197f1f8322ddeffd
evidence program head buster-cxx+2640 22785a498255ee43
evidence program head buster-cxx+3168 373013429b298d15
evidence program head buster-cxx+3696 17ab7e24a4e87c2e
evidence program head buster-cxx+528 4044f48d02bda0b2
evidence end

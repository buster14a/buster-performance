`buster-opt -O2`, head `95d700918` over its base `8dce627e0` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `93058cd17e05112a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9938 (15 rounds) | 0.9966 (15 rounds) | 0.9998 (15 rounds) | 0.9996 (15 rounds) | 0.9965 (15 rounds) | 1.0040 (15 rounds) | 1.0027 (15 rounds) | 0.9997 (15 rounds) | **0.9991** | 1.0040 | 0.9995 | 1.72% |
| shell | 1.0033 (17 rounds) | 0.9963 (15 rounds) | 1.0005 (15 rounds) | 1.0056 (21 rounds) | 1.0019 (17 rounds) | 1.0048 (19 rounds) | 1.0026 (15 rounds) | 1.0002 (15 rounds) | **1.0019** | 1.0056 | 1.0016 | 1.31% |

Within the 1% gate: the slowest placement reads 1.0056.
evidence result speed buster-opt sqlite3 within 1.0040
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0056
evidence input shell 3c93cce10b411fd2

Compared: base `8dce627e0b6139f68c92220ed3b3c263a98e1984` with the tree `aeacaa42c0a06c0367a87bba71b398abbcb92576`, head `95d7009186bc832f04e13e156df135e28cbe3ad1` with the tree `bfd89a08b9c6f92492f6cc06d110ce74496da18f`. The manifest `93058cd17e05112a` has the hashes of what was compared.
evidence base 8dce627e0b6139f68c92220ed3b3c263a98e1984 aeacaa42c0a06c0367a87bba71b398abbcb92576
evidence head 95d7009186bc832f04e13e156df135e28cbe3ad1 bfd89a08b9c6f92492f6cc06d110ce74496da18f
evidence program base buster-opt+0 874bb9aa75373059
evidence program base buster-opt+1056 18e60963a0388c39
evidence program base buster-opt+1584 633f599092e01fc9
evidence program base buster-opt+2112 8212d81b03a649bc
evidence program base buster-opt+2640 8a23beb5ed76f9c1
evidence program base buster-opt+3168 d7af4d5d2e793623
evidence program base buster-opt+3696 bf33f386a09fb1cf
evidence program base buster-opt+528 c2f9f60f37afb744
evidence program head buster-opt+0 aa7563b731ad5d40
evidence program head buster-opt+1056 68190b6ab00bc876
evidence program head buster-opt+1584 4ea87eb50e1f85f1
evidence program head buster-opt+2112 0d17fdc8851678eb
evidence program head buster-opt+2640 fbdd81e7365367f6
evidence program head buster-opt+3168 57399b11206bb280
evidence program head buster-opt+3696 dc77b617b85ea825
evidence program head buster-opt+528 5b50d2290c892a07
evidence end

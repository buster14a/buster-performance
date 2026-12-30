`buster-cxx`, head `5fb81ca75` over its base `fd767edc3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8e0fd7088a8552d7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9886 (19 rounds) | 0.9813 (17 rounds) | 0.9805 (17 rounds) | 0.9757 (17 rounds) | 0.9907 (19 rounds) | 0.9828 (17 rounds) | 0.9767 (19 rounds) | 0.9746 (17 rounds) | **0.9814** | 0.9907 | 1.0068 | 1.87% |

Within the 1% gate: the slowest placement reads 0.9907.
evidence result speed buster-cxx headers within 0.9907

Compared: base `fd767edc33889a274174eb001ee32b033e6c7d0d` with the tree `c3edbb36b19fb4ba233445883369e78a1d5c0a80`, head `5fb81ca7572d781fce5361e4b9059445256344bb` with the tree `3ff921ca072af788522ca4ba1e9d286a4255ad9c`. The manifest `8e0fd7088a8552d7` has the hashes of what was compared.
evidence base fd767edc33889a274174eb001ee32b033e6c7d0d c3edbb36b19fb4ba233445883369e78a1d5c0a80
evidence head 5fb81ca7572d781fce5361e4b9059445256344bb 3ff921ca072af788522ca4ba1e9d286a4255ad9c
evidence program base buster-cxx+0 09b36360ac79e719
evidence program base buster-cxx+1056 daed2990e74d840e
evidence program base buster-cxx+1584 e8a11654233962be
evidence program base buster-cxx+2112 31d9790ff2b0735c
evidence program base buster-cxx+2640 7a6f0f9b1c887013
evidence program base buster-cxx+3168 448bec3f96aa5891
evidence program base buster-cxx+3696 7a805286e3562360
evidence program base buster-cxx+528 ef190af4834c94c9
evidence program head buster-cxx+0 8032630c0c9f9223
evidence program head buster-cxx+1056 443b43a9b796ad4b
evidence program head buster-cxx+1584 c1c872adca95deba
evidence program head buster-cxx+2112 295351aff8cafce7
evidence program head buster-cxx+2640 fe59002011262173
evidence program head buster-cxx+3168 9755f1e08df561ee
evidence program head buster-cxx+3696 83205255806dbd77
evidence program head buster-cxx+528 fb459c2e91c45087
evidence end

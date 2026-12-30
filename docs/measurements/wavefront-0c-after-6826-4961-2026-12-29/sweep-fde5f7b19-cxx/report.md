`buster-cxx`, head `fde5f7b19` over its base `ef7f31cd4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c5eb79c1dc941d81`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9846 (17 rounds) | 0.9857 (17 rounds) | 0.9765 (17 rounds) | 0.9753 (17 rounds) | 0.9898 (17 rounds) | 0.9826 (17 rounds) | 0.9769 (19 rounds) | 0.9765 (17 rounds) | **0.9810** | 0.9898 | 1.0073 | 1.17% |

Within the 1% gate: the slowest placement reads 0.9898.
evidence result speed buster-cxx headers within 0.9898

Compared: base `ef7f31cd4abc5ad3e8ae19958656be59cc1cea79` with the tree `937d3ee0c56e1b19f3991d6299384ed618b77fa5`, head `fde5f7b195629ce271c37b1840c7ed0aa09700be` with the tree `5657c4b6fa5cb2f9f1a95303caef7250f1de59de`. The manifest `c5eb79c1dc941d81` has the hashes of what was compared.
evidence base ef7f31cd4abc5ad3e8ae19958656be59cc1cea79 937d3ee0c56e1b19f3991d6299384ed618b77fa5
evidence head fde5f7b195629ce271c37b1840c7ed0aa09700be 5657c4b6fa5cb2f9f1a95303caef7250f1de59de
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

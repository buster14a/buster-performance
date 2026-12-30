`buster-cxx`, head `349ad009e` over its base `0c50033cd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b9daa13d3b1146e4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0031 (17 rounds) | 1.0035 (17 rounds) | 1.0005 (17 rounds) | 0.9978 (17 rounds) | 0.9998 (17 rounds) | 1.0029 (17 rounds) | 0.9981 (19 rounds) | 0.9986 (17 rounds) | **1.0005** | 1.0035 | 1.0011 | 0.81% |

Within the 1% gate: the slowest placement reads 1.0035.
evidence result speed buster-cxx headers within 1.0035

Compared: base `0c50033cd134d35cdd21cc1d48d7047ffa3ca68a` with the tree `3ff921ca072af788522ca4ba1e9d286a4255ad9c`, head `349ad009e1a92b573f3ea9122dcef34de785e90b` with the tree `485229846afb6f1ce854626d66cc838976646c67`. The manifest `b9daa13d3b1146e4` has the hashes of what was compared.
evidence base 0c50033cd134d35cdd21cc1d48d7047ffa3ca68a 3ff921ca072af788522ca4ba1e9d286a4255ad9c
evidence head 349ad009e1a92b573f3ea9122dcef34de785e90b 485229846afb6f1ce854626d66cc838976646c67
evidence program base buster-cxx+0 8032630c0c9f9223
evidence program base buster-cxx+1056 443b43a9b796ad4b
evidence program base buster-cxx+1584 c1c872adca95deba
evidence program base buster-cxx+2112 295351aff8cafce7
evidence program base buster-cxx+2640 fe59002011262173
evidence program base buster-cxx+3168 9755f1e08df561ee
evidence program base buster-cxx+3696 83205255806dbd77
evidence program base buster-cxx+528 fb459c2e91c45087
evidence program head buster-cxx+0 364ca412276b880b
evidence program head buster-cxx+1056 072904aca5577093
evidence program head buster-cxx+1584 7650854a6d6b153c
evidence program head buster-cxx+2112 6dc111c61adacceb
evidence program head buster-cxx+2640 5cd79fd585185cff
evidence program head buster-cxx+3168 693325727c376a09
evidence program head buster-cxx+3696 1e52d66ddb60a7a9
evidence program head buster-cxx+528 a4390fac1fd19752
evidence end

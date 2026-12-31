`buster-cxx`, head `1d13040b8` over its base `00bf30388` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `30fa0dd3f71df5ca`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0021 (17 rounds) | 0.9989 (17 rounds) | 1.0027 (17 rounds) | 0.9939 (17 rounds) | 0.9991 (15 rounds) | 0.9985 (15 rounds) | 0.9979 (15 rounds) | 0.9953 (17 rounds) | **0.9985** | 1.0027 | 0.9991 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0027.
evidence result speed buster-cxx headers within 1.0027

Compared: base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` with the tree `abf704c462eaa2d05fed518592bdcd546057c311`, head `1d13040b816c6348b84803c6da7ae7e4459ecb25` with the tree `608e8177db1315cd60e11bc15963c94dd1424b3f`. The manifest `30fa0dd3f71df5ca` has the hashes of what was compared.
evidence base 00bf30388af6023b859c7a0a6eb4bf7314fd1502 abf704c462eaa2d05fed518592bdcd546057c311
evidence head 1d13040b816c6348b84803c6da7ae7e4459ecb25 608e8177db1315cd60e11bc15963c94dd1424b3f
evidence program base buster-cxx+0 6cb1410dce883706
evidence program base buster-cxx+1056 6fbcafce66c8fe22
evidence program base buster-cxx+1584 63910d1ff056f757
evidence program base buster-cxx+2112 7e1bd7f8c8de7975
evidence program base buster-cxx+2640 099ad5af4c035687
evidence program base buster-cxx+3168 41f0fa7fb2b70043
evidence program base buster-cxx+3696 9f049a55f4a1ffa8
evidence program base buster-cxx+528 77170cf199ae7a4d
evidence program head buster-cxx+0 f26f98f3062e9efa
evidence program head buster-cxx+1056 7599ebc41184082c
evidence program head buster-cxx+1584 24bc81f15ac25a60
evidence program head buster-cxx+2112 ee5302534b355531
evidence program head buster-cxx+2640 c6500377f3584827
evidence program head buster-cxx+3168 77b982d76d2038f1
evidence program head buster-cxx+3696 8ac2077647cc1cbe
evidence program head buster-cxx+528 f50767a7a7e68049
evidence end

`buster-cxx`, head `7043c9c1b` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bbe90e2cc6a295b2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0041 (23 rounds) | 1.0047 (19 rounds) | 0.9961 (19 rounds) | 1.0006 (19 rounds) | 0.9901 (23 rounds) | 0.9972 (21 rounds) | 0.9968 (21 rounds) | 0.9975 (19 rounds) | **0.9984** | 1.0047 | 1.0001 | 0.84% |

Within the 1% gate: the slowest placement reads 1.0047.
evidence result speed buster-cxx headers within 1.0047

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `7043c9c1bfd7b4f6e7fda97b84376304b5933fc9` with the tree `8dc7f5022a654c7e3df31db013e8c11c15a86495`. The manifest `bbe90e2cc6a295b2` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head 7043c9c1bfd7b4f6e7fda97b84376304b5933fc9 8dc7f5022a654c7e3df31db013e8c11c15a86495
evidence program base buster-cxx+0 eb07ccc7cddb8daf
evidence program base buster-cxx+1056 cd3410660c487e1f
evidence program base buster-cxx+1584 4a23093a6b1305ff
evidence program base buster-cxx+2112 a6993a15fe5c6cf6
evidence program base buster-cxx+2640 19543e43bb521662
evidence program base buster-cxx+3168 8cba3c7eabf67d61
evidence program base buster-cxx+3696 f961079b19455916
evidence program base buster-cxx+528 57a5f56bb568c3da
evidence program head buster-cxx+0 a28bee9339f66708
evidence program head buster-cxx+1056 f06e3b7604388e6d
evidence program head buster-cxx+1584 e62bbd1c80c5cd24
evidence program head buster-cxx+2112 84e45fb2a23feded
evidence program head buster-cxx+2640 b5b2f124c913b8dc
evidence program head buster-cxx+3168 851a9da72a8713c6
evidence program head buster-cxx+3696 2d5cbccc1e84a8ea
evidence program head buster-cxx+528 2e24acb8e5c0ad61
evidence end

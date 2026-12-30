`buster-cxx`, head `8f122a66a` over its base `f821eb1cf` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a59751e1712fb203`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9998 (17 rounds) | 1.0015 (17 rounds) | 0.9999 (17 rounds) | 0.9970 (17 rounds) | 1.0003 (19 rounds) | 1.0003 (17 rounds) | 0.9998 (17 rounds) | 0.9989 (17 rounds) | **0.9997** | 1.0015 | 1.0003 | 0.97% |

Within the 1% gate: the slowest placement reads 1.0015.
evidence result speed buster-cxx headers within 1.0015

Compared: base `f821eb1cf0af300901154e65caa027c94d44115e` with the tree `66cc2a03c3208e362548d6161ecf3067ca230330`, head `8f122a66aa8d414c40c43532d1baf67baa10a693` with the tree `a7e07d11f0b31aed7aad5bf38be97712ed6db052`. The manifest `a59751e1712fb203` has the hashes of what was compared.
evidence base f821eb1cf0af300901154e65caa027c94d44115e 66cc2a03c3208e362548d6161ecf3067ca230330
evidence head 8f122a66aa8d414c40c43532d1baf67baa10a693 a7e07d11f0b31aed7aad5bf38be97712ed6db052
evidence program base buster-cxx+0 d9788c3d10c77d47
evidence program base buster-cxx+1056 c2faa4af121ada66
evidence program base buster-cxx+1584 255454b7f64790d5
evidence program base buster-cxx+2112 23ee226d6e42cd1f
evidence program base buster-cxx+2640 59be3e9e8bed1f60
evidence program base buster-cxx+3168 a4a09bf7418ec945
evidence program base buster-cxx+3696 3643af84d1ee6ff3
evidence program base buster-cxx+528 e6708171a1cb1084
evidence program head buster-cxx+0 872d91f7108e6826
evidence program head buster-cxx+1056 56b18512ef985bc2
evidence program head buster-cxx+1584 3415abeb7aed52f6
evidence program head buster-cxx+2112 0a5459b552274f99
evidence program head buster-cxx+2640 c9c0d8582288002f
evidence program head buster-cxx+3168 f27e47715f70325f
evidence program head buster-cxx+3696 6f629f5b7451ad0e
evidence program head buster-cxx+528 f0fd3944a8ab4eb2
evidence end

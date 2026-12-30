`buster-cxx`, head `704aa2ef2` over its base `0805d055f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `07a629dfb1415614`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0005 (19 rounds) | 1.0023 (17 rounds) | 0.9985 (17 rounds) | 1.0000 (17 rounds) | 0.9986 (19 rounds) | 1.0008 (19 rounds) | 1.0014 (19 rounds) | 1.0010 (17 rounds) | **1.0004** | 1.0023 | 1.0008 | 1.41% |

Within the 1% gate: the slowest placement reads 1.0023.
evidence result speed buster-cxx headers within 1.0023

Compared: base `0805d055f9fbc7f8c52b567434eb54ace3e48cbf` with the tree `2dac8b42c5c65ee6d6799a43cc67e265caa48d1d`, head `704aa2ef219a080e28823767b85a04eec3cbfa89` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`. The manifest `07a629dfb1415614` has the hashes of what was compared.
evidence base 0805d055f9fbc7f8c52b567434eb54ace3e48cbf 2dac8b42c5c65ee6d6799a43cc67e265caa48d1d
evidence head 704aa2ef219a080e28823767b85a04eec3cbfa89 b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence program base buster-cxx+0 a0fab0085f91b919
evidence program base buster-cxx+1056 cc2ca8c2109bb4f8
evidence program base buster-cxx+1584 7d7c9ad1848814bf
evidence program base buster-cxx+2112 82fac6fd16414c3e
evidence program base buster-cxx+2640 dafcdecb208b0ae5
evidence program base buster-cxx+3168 f987c7f30e5d98e2
evidence program base buster-cxx+3696 0b1b77faaaf8f504
evidence program base buster-cxx+528 813b026cd78d1960
evidence program head buster-cxx+0 f09827f9b679e3b9
evidence program head buster-cxx+1056 2af0c07dcbecc5fe
evidence program head buster-cxx+1584 d08b2b62c352ffb0
evidence program head buster-cxx+2112 5f7b5906c88c7c46
evidence program head buster-cxx+2640 1c4afcb2418e7d8a
evidence program head buster-cxx+3168 ce9951c928e48f3a
evidence program head buster-cxx+3696 67c8e8a4d9d44238
evidence program head buster-cxx+528 a1621668383d47ae
evidence end

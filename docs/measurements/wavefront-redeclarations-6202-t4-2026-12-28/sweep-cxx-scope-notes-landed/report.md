`buster-cxx`, head `0805d055f` over its base `1c5587696` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fbaaab390b81c113`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9956 (17 rounds) | 1.0061 | 0.9997 (17 rounds) | 1.0022 (17 rounds) | 1.0018 (17 rounds) | 1.0017 (19 rounds) | 0.9994 (17 rounds) | 1.0020 (17 rounds) | **1.0011** | 1.0061 | 1.0029 | 1.90% |

Within the 1% gate: the slowest placement reads 1.0061.
evidence result speed buster-cxx headers within 1.0061

Compared: base `1c55876969719d3eedacc71ac22f4bda737e7f53` with the tree `836a8a58ed59c5cc70afc32403f6b1513d09af21`, head `0805d055f9fbc7f8c52b567434eb54ace3e48cbf` with the tree `2dac8b42c5c65ee6d6799a43cc67e265caa48d1d`. The manifest `fbaaab390b81c113` has the hashes of what was compared.
evidence base 1c55876969719d3eedacc71ac22f4bda737e7f53 836a8a58ed59c5cc70afc32403f6b1513d09af21
evidence head 0805d055f9fbc7f8c52b567434eb54ace3e48cbf 2dac8b42c5c65ee6d6799a43cc67e265caa48d1d
evidence program base buster-cxx+0 f4b0ff30682ce8ad
evidence program base buster-cxx+1056 074bf1df238873ae
evidence program base buster-cxx+1584 1e106ed23ba705ce
evidence program base buster-cxx+2112 44f151bd08b4ab2d
evidence program base buster-cxx+2640 d90382b8129e7cb3
evidence program base buster-cxx+3168 104a65346e8ae8e4
evidence program base buster-cxx+3696 e605c2f4983d19bd
evidence program base buster-cxx+528 3c90384020f8cb1d
evidence program head buster-cxx+0 a0fab0085f91b919
evidence program head buster-cxx+1056 cc2ca8c2109bb4f8
evidence program head buster-cxx+1584 7d7c9ad1848814bf
evidence program head buster-cxx+2112 82fac6fd16414c3e
evidence program head buster-cxx+2640 dafcdecb208b0ae5
evidence program head buster-cxx+3168 f987c7f30e5d98e2
evidence program head buster-cxx+3696 0b1b77faaaf8f504
evidence program head buster-cxx+528 813b026cd78d1960
evidence end

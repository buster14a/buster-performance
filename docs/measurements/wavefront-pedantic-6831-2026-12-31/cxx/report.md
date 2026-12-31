`buster-cxx`, head `3ac0a3a22` over its base `656b6944d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `115319f07edc112e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0038 (19 rounds) | 0.9987 (17 rounds) | 1.0010 (17 rounds) | 0.9962 (17 rounds) | 0.9961 (17 rounds) | 0.9976 (15 rounds) | 1.0011 (15 rounds) | 0.9946 (17 rounds) | **0.9986** | 1.0038 | 1.0001 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0038.
evidence result speed buster-cxx headers within 1.0038

Compared: base `656b6944d83a206bc11fa592f68f3c77a927a0eb` with the tree `8a3c6b1951be13371e55a6f385f84924114c869f`, head `3ac0a3a22567da3e601326539ffbd043a49c73f1` with the tree `fe8e54aa81832ffaefe48c7067d21126ac8054e8`. The manifest `115319f07edc112e` has the hashes of what was compared.
evidence base 656b6944d83a206bc11fa592f68f3c77a927a0eb 8a3c6b1951be13371e55a6f385f84924114c869f
evidence head 3ac0a3a22567da3e601326539ffbd043a49c73f1 fe8e54aa81832ffaefe48c7067d21126ac8054e8
evidence program base buster-cxx+0 08be61e3a4fbe65a
evidence program base buster-cxx+1056 bb4fe175d863b5e8
evidence program base buster-cxx+1584 07ee61e3afb64b06
evidence program base buster-cxx+2112 c793b0eb7a800fba
evidence program base buster-cxx+2640 638aeb2ad56c945f
evidence program base buster-cxx+3168 0188078d503757aa
evidence program base buster-cxx+3696 90c926e61ee00c81
evidence program base buster-cxx+528 e26fcd5ca7e845ac
evidence program head buster-cxx+0 1a9d07e04fe5d484
evidence program head buster-cxx+1056 6683014876444d84
evidence program head buster-cxx+1584 b6e148da59f0254c
evidence program head buster-cxx+2112 2768f5a86a8b07c3
evidence program head buster-cxx+2640 6dc88938ce184f09
evidence program head buster-cxx+3168 fde2f0da2b1dfaa6
evidence program head buster-cxx+3696 75b9fcfe477d1bdf
evidence program head buster-cxx+528 500b3e911a8d35b1
evidence end

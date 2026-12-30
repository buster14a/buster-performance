`buster-cxx`, head `041f205d7` over its base `ba2f255bd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `db10640dda2a66e7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9914 (21 rounds) | 0.9890 (23 rounds) | 0.9979 (21 rounds) | 1.0019 (21 rounds) | 0.9915 (21 rounds) | 0.9914 (21 rounds) | 0.9920 (21 rounds) | 1.0001 (23 rounds) | **0.9944** | 1.0019 | 1.0024 | 4.63% |

Within the 1% gate: the slowest placement reads 1.0019.
evidence result speed buster-cxx headers within 1.0019

Compared: base `ba2f255bda68bdbb861573f66a2c4362c4cd3e50` with the tree `9f97f392f2f493ebde93990efcda4a7fe96567db`, head `041f205d73889cb189cb009c11c4de1f5402ec5f` with the tree `f06ce4e5fc926baaff0ae8fc27c2f73008a1578c`. The manifest `db10640dda2a66e7` has the hashes of what was compared.
evidence base ba2f255bda68bdbb861573f66a2c4362c4cd3e50 9f97f392f2f493ebde93990efcda4a7fe96567db
evidence head 041f205d73889cb189cb009c11c4de1f5402ec5f f06ce4e5fc926baaff0ae8fc27c2f73008a1578c
evidence program base buster-cxx+0 6841e168ec74e158
evidence program base buster-cxx+1056 c0dd0509f02bdd0c
evidence program base buster-cxx+1584 78673b2d2b999a26
evidence program base buster-cxx+2112 8f60e9119d6467c5
evidence program base buster-cxx+2640 8a1c51e5e99dcf80
evidence program base buster-cxx+3168 a7afe3abdd3f6c88
evidence program base buster-cxx+3696 1d675d3956c596bf
evidence program base buster-cxx+528 5cd384e252587b36
evidence program head buster-cxx+0 639b48777fde4189
evidence program head buster-cxx+1056 aced25cd767ca869
evidence program head buster-cxx+1584 514f8ed0bc8f65cc
evidence program head buster-cxx+2112 245b4d2a5b913067
evidence program head buster-cxx+2640 b0b2a2ca7025726f
evidence program head buster-cxx+3168 229612680cc85d85
evidence program head buster-cxx+3696 ac7a327a963aba9c
evidence program head buster-cxx+528 452e25d8250854af
evidence end

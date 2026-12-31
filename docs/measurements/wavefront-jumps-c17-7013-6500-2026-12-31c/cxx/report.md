`buster-cxx`, head `d8f03ad76` over its base `00bf30388` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `499f0f9234f4e78d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0019 (17 rounds) | 1.0004 (17 rounds) | 0.9980 (15 rounds) | 0.9991 (15 rounds) | 0.9996 (17 rounds) | 1.0002 (17 rounds) | 0.9996 (15 rounds) | 1.0003 (17 rounds) | **0.9999** | 1.0019 | 1.0001 | 0.59% |

Within the 1% gate: the slowest placement reads 1.0019.
evidence result speed buster-cxx headers within 1.0019

Compared: base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` with the tree `abf704c462eaa2d05fed518592bdcd546057c311`, head `d8f03ad76bea01ff4bc68838585f2d6317fc13a1` with the tree `1b42b108df3ee5df8747648ad4e2e635757e85ec`. The manifest `499f0f9234f4e78d` has the hashes of what was compared.
evidence base 00bf30388af6023b859c7a0a6eb4bf7314fd1502 abf704c462eaa2d05fed518592bdcd546057c311
evidence head d8f03ad76bea01ff4bc68838585f2d6317fc13a1 1b42b108df3ee5df8747648ad4e2e635757e85ec
evidence program base buster-cxx+0 6cb1410dce883706
evidence program base buster-cxx+1056 6fbcafce66c8fe22
evidence program base buster-cxx+1584 63910d1ff056f757
evidence program base buster-cxx+2112 7e1bd7f8c8de7975
evidence program base buster-cxx+2640 099ad5af4c035687
evidence program base buster-cxx+3168 41f0fa7fb2b70043
evidence program base buster-cxx+3696 9f049a55f4a1ffa8
evidence program base buster-cxx+528 77170cf199ae7a4d
evidence program head buster-cxx+0 8bf986495cde637c
evidence program head buster-cxx+1056 f5d4bf89bff05661
evidence program head buster-cxx+1584 abf1c7020411736a
evidence program head buster-cxx+2112 45705a4011bb78a5
evidence program head buster-cxx+2640 1aa66281981c3fe6
evidence program head buster-cxx+3168 6c5ee78557449ec0
evidence program head buster-cxx+3696 48f0cad34bf295f0
evidence program head buster-cxx+528 528820240a30b52c
evidence end

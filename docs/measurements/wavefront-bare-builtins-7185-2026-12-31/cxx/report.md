`buster-cxx`, head `781cb14f4` over its base `f52284f64` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9259491170a5b08d`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9956 (17 rounds) | 0.9995 (17 rounds) | 0.9991 (17 rounds) | 0.9996 (17 rounds) | 0.9978 (17 rounds) | 0.9958 (17 rounds) | 0.9970 (17 rounds) | 0.9975 (19 rounds) | **0.9977** | 0.9996 | 1.0022 | 1.65% |

Within the 1% gate: the slowest placement reads 0.9996.
evidence result speed buster-cxx headers within 0.9996

Compared: base `f52284f6477a5f5e152c898d10e7bf29f80410f1` with the tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`, head `781cb14f4731cefa0b5438980f43d503010f2fae` with the tree `3811b6caf3981a73c42cda8398527de3718affd0`. The manifest `9259491170a5b08d` has the hashes of what was compared.
evidence base f52284f6477a5f5e152c898d10e7bf29f80410f1 ee0e46f44f4734fb1315e51768bea11fe3b11a1f
evidence head 781cb14f4731cefa0b5438980f43d503010f2fae 3811b6caf3981a73c42cda8398527de3718affd0
evidence program base buster-cxx+0 181ac670c0345619
evidence program base buster-cxx+1056 32cf490cf4576caf
evidence program base buster-cxx+1584 395c715882c920e4
evidence program base buster-cxx+2112 e0882d939abf00a4
evidence program base buster-cxx+2640 bc139bf3ee4b64f6
evidence program base buster-cxx+3168 3dd302f78fcbfede
evidence program base buster-cxx+3696 157d3a51b082f376
evidence program base buster-cxx+528 e3a391dc5f661ff7
evidence program head buster-cxx+0 aee8a5986a6c9066
evidence program head buster-cxx+1056 a58542e64e771616
evidence program head buster-cxx+1584 5c78cbf4852bdcde
evidence program head buster-cxx+2112 e83c808c36be9466
evidence program head buster-cxx+2640 f8625f6ffe5bdd80
evidence program head buster-cxx+3168 c588ffe5f24b10f3
evidence program head buster-cxx+3696 cc90cd38af40f2a8
evidence program head buster-cxx+528 a261228707c5f5ab
evidence end

`buster-cc`, head `554e0d225` over its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `66597b15c03968e0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9974 (17 rounds) | 0.9952 (17 rounds) | 0.9996 (19 rounds) | 1.0002 (17 rounds) | 0.9985 (17 rounds) | 0.9996 (17 rounds) | 1.0033 (17 rounds) | 0.9977 (19 rounds) | **0.9989** | 1.0033 | 0.9998 | 1.00% |
| shell | 0.9968 (15 rounds) | 1.0006 (17 rounds) | 1.0008 (17 rounds) | 0.9966 (17 rounds) | 0.9962 (17 rounds) | 1.0014 (17 rounds) | 1.0060 (21 rounds) | 1.0009 (17 rounds) | **0.9999** | 1.0060 | 1.0050 | 1.25% |

Within the 1% gate: the slowest placement reads 1.0060.
evidence result speed buster-cc sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0060
evidence input shell 3c93cce10b411fd2

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9` with the tree `3e720cee2fc12180216162c337403dfdd0cd0d34`. The manifest `66597b15c03968e0` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head 554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9 3e720cee2fc12180216162c337403dfdd0cd0d34
evidence program base buster-cc+0 aa30e9453284662c
evidence program base buster-cc+1056 086ca5287f900730
evidence program base buster-cc+1584 db410866b326e94c
evidence program base buster-cc+2112 e1ec8bd3dcf21758
evidence program base buster-cc+2640 d19ec28848993fcd
evidence program base buster-cc+3168 3d1dda9f92f57c8f
evidence program base buster-cc+3696 af4f9f9f4d50a242
evidence program base buster-cc+528 48771126e46b7d95
evidence program head buster-cc+0 2eb782cecbcf362a
evidence program head buster-cc+1056 2639e3a7884ce9c9
evidence program head buster-cc+1584 5f52d85d051ffd08
evidence program head buster-cc+2112 2feac7cd02128b8f
evidence program head buster-cc+2640 8cde050e5ba10670
evidence program head buster-cc+3168 8ba09845e27da7ca
evidence program head buster-cc+3696 46f5f1c9edd9fff2
evidence program head buster-cc+528 298412d5d7866ee8
evidence end

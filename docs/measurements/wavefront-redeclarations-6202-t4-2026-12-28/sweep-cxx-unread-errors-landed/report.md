`buster-cxx`, head `80efe20b3` over its base `2f64f4989` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6f5f0cb315fa367c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9993 (21 rounds) | 0.9958 (17 rounds) | 1.0028 (19 rounds) | 1.0000 (17 rounds) | 0.9980 (17 rounds) | 0.9984 (21 rounds) | 0.9955 (17 rounds) | 0.9964 (17 rounds) | **0.9983** | 1.0028 | 1.0004 | 0.90% |

Within the 1% gate: the slowest placement reads 1.0028.
evidence result speed buster-cxx headers within 1.0028

Compared: base `2f64f4989f459c0ad5056136a8a6cc25f9378e6d` with the tree `3e720cee2fc12180216162c337403dfdd0cd0d34`, head `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with the tree `756108f95664ba2ec0a35f7e56518b1708e18a9a`. The manifest `6f5f0cb315fa367c` has the hashes of what was compared.
evidence base 2f64f4989f459c0ad5056136a8a6cc25f9378e6d 3e720cee2fc12180216162c337403dfdd0cd0d34
evidence head 80efe20b3aab917333f03b6f495e8d8fa99ead6d 756108f95664ba2ec0a35f7e56518b1708e18a9a
evidence program base buster-cxx+0 f6edbc6d02bbe83e
evidence program base buster-cxx+1056 268d4eec9c9d95cf
evidence program base buster-cxx+1584 3ce4ac6ae9d3a79c
evidence program base buster-cxx+2112 a9a2d1e0829897dd
evidence program base buster-cxx+2640 230945c8ce8c46b3
evidence program base buster-cxx+3168 c7869c78f1d669b0
evidence program base buster-cxx+3696 ae6c8b842b808013
evidence program base buster-cxx+528 2626ecfcd6a2cfe6
evidence program head buster-cxx+0 b1423b7e7d41deaa
evidence program head buster-cxx+1056 b71eb2607b43ac7a
evidence program head buster-cxx+1584 1f94fd69a6299350
evidence program head buster-cxx+2112 884a8bc3af879994
evidence program head buster-cxx+2640 11c8162e45e315a5
evidence program head buster-cxx+3168 be1733b605fe3e8e
evidence program head buster-cxx+3696 f61cf146dad2d465
evidence program head buster-cxx+528 8f4b77094486b4ac
evidence end

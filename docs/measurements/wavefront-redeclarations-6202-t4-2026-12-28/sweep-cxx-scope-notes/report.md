`buster-cxx`, head `f82b11f3b` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ca324cc3375a6346`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0000 (17 rounds) | 0.9999 (17 rounds) | 1.0012 (17 rounds) | 1.0005 (17 rounds) | 1.0002 (19 rounds) | 1.0006 (19 rounds) | 1.0006 (17 rounds) | 1.0014 (19 rounds) | **1.0005** | 1.0014 | 0.9996 | 0.74% |

Within the 1% gate: the slowest placement reads 1.0014.
evidence result speed buster-cxx headers within 1.0014

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `f82b11f3b152f214b823536800fee3c3b1013b32` with the tree `e250cb1b7a24abf8ac422a9715081d59ecc3fefb`. The manifest `ca324cc3375a6346` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head f82b11f3b152f214b823536800fee3c3b1013b32 e250cb1b7a24abf8ac422a9715081d59ecc3fefb
evidence program base buster-cxx+0 72f5ba26287b6934
evidence program base buster-cxx+1056 51778393d89e0548
evidence program base buster-cxx+1584 d02a99ad904b3149
evidence program base buster-cxx+2112 7aadc28578a05bb3
evidence program base buster-cxx+2640 1943db7c069b62f0
evidence program base buster-cxx+3168 0365f506988425c1
evidence program base buster-cxx+3696 340de6c4b43ed3c0
evidence program base buster-cxx+528 2144c9aa172130a1
evidence program head buster-cxx+0 d37e94f58c97905c
evidence program head buster-cxx+1056 ce75d4a09d1f2e4c
evidence program head buster-cxx+1584 5e9b3f33a90fcac4
evidence program head buster-cxx+2112 3d2c2496c580faf0
evidence program head buster-cxx+2640 042001a9e36abd8e
evidence program head buster-cxx+3168 19b09e06aad6cd7d
evidence program head buster-cxx+3696 5d44d1b6e18cb757
evidence program head buster-cxx+528 7458fce829b631e1
evidence end

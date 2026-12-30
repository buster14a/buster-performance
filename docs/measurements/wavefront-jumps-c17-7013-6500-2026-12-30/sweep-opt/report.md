`buster-opt -O2`, head `a9f0d58fe` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2885e24fffc0c563`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0016 (15 rounds) | 1.0009 (15 rounds) | 1.0017 (15 rounds) | 0.9982 (15 rounds) | 0.9981 (15 rounds) | 1.0052 (17 rounds) | 1.0042 (15 rounds) | 0.9998 (15 rounds) | **1.0012** | 1.0052 | 1.0004 | 0.94% |
| shell | 0.9964 (15 rounds) | 1.0017 (17 rounds) | 1.0009 (15 rounds) | 1.0007 (15 rounds) | 1.0000 (15 rounds) | 1.0023 (15 rounds) | 1.0021 (15 rounds) | 1.0010 (15 rounds) | **1.0006** | 1.0023 | 1.0006 | 0.37% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-opt sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0023
evidence input shell 3c93cce10b411fd2

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `a9f0d58fe9e30815d5593ea76d4bba02b17a20d8` with the tree `4038a9e1f069d56a940868311b5812d3950d35de`. The manifest `2885e24fffc0c563` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head a9f0d58fe9e30815d5593ea76d4bba02b17a20d8 4038a9e1f069d56a940868311b5812d3950d35de
evidence program base buster-opt+0 8a601b5357dec6ac
evidence program base buster-opt+1056 c62b13af8bb66c5d
evidence program base buster-opt+1584 d2bc5c80c215f5eb
evidence program base buster-opt+2112 71cd2eddcb5868e7
evidence program base buster-opt+2640 fdfec795bb8741c2
evidence program base buster-opt+3168 2f33eea2fcda58d6
evidence program base buster-opt+3696 b469be693d1ecac7
evidence program base buster-opt+528 72b0c528bca37db5
evidence program head buster-opt+0 cb3d93eb5864bc31
evidence program head buster-opt+1056 fe1be9a9df93a9e8
evidence program head buster-opt+1584 06ead5144af4c366
evidence program head buster-opt+2112 a4f3ec33bee923bf
evidence program head buster-opt+2640 2bef4e1b76093ea2
evidence program head buster-opt+3168 5b3c1acab12c1ee1
evidence program head buster-opt+3696 712084d5cbeb4801
evidence program head buster-opt+528 0bd68c5d3f74bc7f
evidence end

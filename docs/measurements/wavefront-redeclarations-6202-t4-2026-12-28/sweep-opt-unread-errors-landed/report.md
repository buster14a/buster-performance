`buster-opt -O2`, head `80efe20b3` over its base `2f64f4989` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ecf14987f8fc4f24`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 (19 rounds) | 0.9958 (17 rounds) | 0.9914 (17 rounds) | 0.9973 (19 rounds) | 1.0006 (19 rounds) | 0.9955 (17 rounds) | 0.9937 (17 rounds) | 1.0001 (19 rounds) | **0.9970** | 1.0014 | 0.9993 | 0.59% |
| shell | 1.0011 (17 rounds) | 0.9996 (17 rounds) | 0.9986 (19 rounds) | 0.9981 (19 rounds) | 1.0004 (17 rounds) | 0.9959 (19 rounds) | 0.9999 (19 rounds) | 1.0014 (19 rounds) | **0.9994** | 1.0014 | 1.0001 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0014.
evidence result speed buster-opt sqlite3 within 1.0014
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0014
evidence input shell 3c93cce10b411fd2

Compared: base `2f64f4989f459c0ad5056136a8a6cc25f9378e6d` with the tree `3e720cee2fc12180216162c337403dfdd0cd0d34`, head `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with the tree `756108f95664ba2ec0a35f7e56518b1708e18a9a`. The manifest `ecf14987f8fc4f24` has the hashes of what was compared.
evidence base 2f64f4989f459c0ad5056136a8a6cc25f9378e6d 3e720cee2fc12180216162c337403dfdd0cd0d34
evidence head 80efe20b3aab917333f03b6f495e8d8fa99ead6d 756108f95664ba2ec0a35f7e56518b1708e18a9a
evidence program base buster-opt+0 62a513880d37ef5b
evidence program base buster-opt+1056 61eab5daf7684f60
evidence program base buster-opt+1584 a1be09cda29126ab
evidence program base buster-opt+2112 4776d5920bfd67a8
evidence program base buster-opt+2640 aa5d96715c6ccd44
evidence program base buster-opt+3168 68072c3fd78b13d2
evidence program base buster-opt+3696 f83ce9b109568afd
evidence program base buster-opt+528 8b1147082d5c3a51
evidence program head buster-opt+0 8f49171e70387654
evidence program head buster-opt+1056 198b9dc892c0a5cf
evidence program head buster-opt+1584 bbf21bab39d207e0
evidence program head buster-opt+2112 fed093313d4451b2
evidence program head buster-opt+2640 1a7be5737935de47
evidence program head buster-opt+3168 2078a47f539541d4
evidence program head buster-opt+3696 a47dfbed1eac62d2
evidence program head buster-opt+528 1f557cb4c5cd5dc3
evidence end

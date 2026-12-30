`buster-opt -O2`, head `325114b5c` over its base `4b9722fe1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8f9200acf7d942b2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9957 (15 rounds) | 1.0047 (15 rounds) | 1.0030 (15 rounds) | 0.9961 (15 rounds) | 0.9968 (23 rounds) | 1.0017 (19 rounds) | 0.9992 (17 rounds) | 0.9982 (17 rounds) | **0.9994** | 1.0047 | 0.9996 | 0.61% |
| shell | 1.0002 (17 rounds) | 1.0031 (17 rounds) | 1.0029 (19 rounds) | 0.9998 (19 rounds) | 0.9993 (19 rounds) | 1.0017 (19 rounds) | 0.9980 (21 rounds) | 1.0004 (23 rounds) | **1.0007** | 1.0031 | 1.0005 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0047.
evidence result speed buster-opt sqlite3 within 1.0047
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0031
evidence input shell 3c93cce10b411fd2

Compared: base `4b9722fe119e8b5cf8279b5f459bfe1091ba54b3` with the tree `fdef9a98ca34a676d330f3a6df0df9fbf65ecbde`, head `325114b5c511d275e87a4e6e60ec1e1eb14b2f8c` with the tree `f0ac28cf56a6ec2c05bd62d5f60c9b952d9f31ce`. The manifest `8f9200acf7d942b2` has the hashes of what was compared.
evidence base 4b9722fe119e8b5cf8279b5f459bfe1091ba54b3 fdef9a98ca34a676d330f3a6df0df9fbf65ecbde
evidence head 325114b5c511d275e87a4e6e60ec1e1eb14b2f8c f0ac28cf56a6ec2c05bd62d5f60c9b952d9f31ce
evidence program base buster-opt+0 08d50c4fc662f09b
evidence program base buster-opt+1056 628edf0381c07543
evidence program base buster-opt+1584 675e3683162db0ee
evidence program base buster-opt+2112 c5c95d781fb2bae2
evidence program base buster-opt+2640 c822a45e4adc794e
evidence program base buster-opt+3168 c8e1bb95999f834d
evidence program base buster-opt+3696 982a247da769cded
evidence program base buster-opt+528 08c2427d5f0c7c5e
evidence program head buster-opt+0 a2c8e31322d3e5b2
evidence program head buster-opt+1056 b30b7da12f98cdfc
evidence program head buster-opt+1584 ba0602453b76dbf1
evidence program head buster-opt+2112 4d92049c11a82013
evidence program head buster-opt+2640 f11aa68e6dd7d684
evidence program head buster-opt+3168 5323bd22d66ff7de
evidence program head buster-opt+3696 a9d7436dfebe801c
evidence program head buster-opt+528 1f1c40beb6341ddf
evidence end

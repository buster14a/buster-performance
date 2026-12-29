`buster-opt -O2`, head `c4648fe28` over its base `a5e5817d5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e5f188b6535ffaad`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0049 (17 rounds) | 0.9988 (15 rounds) | 1.0097 | 1.0028 (15 rounds) | 1.0006 (15 rounds) | 1.0062 (19 rounds) | 1.0028 (15 rounds) | 0.9989 (15 rounds) | **1.0031** | 1.0097 | 0.9998 | 0.87% |
| shell | 0.9994 (15 rounds) | 1.0011 (17 rounds) | 1.0090 | 1.0027 (19 rounds) | 0.9971 (15 rounds) | 1.0043 (17 rounds) | 1.0012 (15 rounds) | 0.9987 (15 rounds) | **1.0017** | 1.0090 | 1.0000 | 0.82% |

Within the 1% gate: the slowest placement reads 1.0097.
evidence result speed buster-opt sqlite3 within 1.0097
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0090
evidence input shell 3c93cce10b411fd2

Compared: base `a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556` with the tree `917e50e15bf92fb557e400d3487b5bb2c386a3bd`, head `c4648fe28a2f7e009c068d60db7c0ec2b3f8e740` with the tree `7ac3bc9c97354aad54a0d4e03e162de52d2f839e`. The manifest `e5f188b6535ffaad` has the hashes of what was compared.
evidence base a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556 917e50e15bf92fb557e400d3487b5bb2c386a3bd
evidence head c4648fe28a2f7e009c068d60db7c0ec2b3f8e740 7ac3bc9c97354aad54a0d4e03e162de52d2f839e
evidence program base buster-opt+0 52dd1c14dd2298f2
evidence program base buster-opt+1056 98e244074124a19e
evidence program base buster-opt+1584 13de3464944c87f9
evidence program base buster-opt+2112 c46bfe86eed9a47b
evidence program base buster-opt+2640 e1c61ea779e87af2
evidence program base buster-opt+3168 b6e3d2823236f0c9
evidence program base buster-opt+3696 b89c354e0d731024
evidence program base buster-opt+528 f1000b9abdd3651c
evidence program head buster-opt+0 1f87319d62255bf4
evidence program head buster-opt+1056 8c1b3f323f4dc575
evidence program head buster-opt+1584 b2e60405947981ab
evidence program head buster-opt+2112 0d32351c62bccddf
evidence program head buster-opt+2640 a06364f0e3a68021
evidence program head buster-opt+3168 004c8ce7be917e77
evidence program head buster-opt+3696 df1f316272fa4be6
evidence program head buster-opt+528 8a15fce121c4db67
evidence end

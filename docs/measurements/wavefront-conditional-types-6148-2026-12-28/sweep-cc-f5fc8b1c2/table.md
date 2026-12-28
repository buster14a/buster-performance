`buster-cc`, head `f5fc8b1c2` over its base `c9324994a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ca99a7e21779d207`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0013 (15 rounds) | 1.0042 (17 rounds) | 1.0028 (15 rounds) | 0.9972 (15 rounds) | 0.9988 (15 rounds) | 1.0048 (17 rounds) | 1.0004 (15 rounds) | 0.9995 (15 rounds) | **1.0011** | 1.0048 | 1.0014 | 1.25% |
| shell | 0.9995 (17 rounds) | 1.0017 (17 rounds) | 1.0007 (17 rounds) | 0.9929 (17 rounds) | 1.0013 (17 rounds) | 1.0024 (17 rounds) | 1.0030 (17 rounds) | 0.9986 (17 rounds) | **1.0000** | 1.0030 | 1.0020 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0048.
evidence result speed buster-cc sqlite3 within 1.0048
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0030
evidence input shell 3c93cce10b411fd2

Compared: base `c9324994aa56d03f1a2bb698cf5d12bf1f9dc362` with the tree `23e86402f1d10816499fe91a41e897694720d872`, head `f5fc8b1c2ae5586bb567ad7d0914bbcc1b7331b5` with the tree `c807ecafb1d8b6b165c9e1b203c5c897e0fb83e8`. The manifest `ca99a7e21779d207` has the hashes of what was compared.
evidence base c9324994aa56d03f1a2bb698cf5d12bf1f9dc362 23e86402f1d10816499fe91a41e897694720d872
evidence head f5fc8b1c2ae5586bb567ad7d0914bbcc1b7331b5 c807ecafb1d8b6b165c9e1b203c5c897e0fb83e8
evidence program base buster-cc+0 ba22b584b9b6039a
evidence program base buster-cc+1056 3e1da2e12d7fc45a
evidence program base buster-cc+1584 2daef2d415f89415
evidence program base buster-cc+2112 30d3c23d6246007b
evidence program base buster-cc+2640 0419227febdf9d03
evidence program base buster-cc+3168 67fa41ee4037df7e
evidence program base buster-cc+3696 b24375a3fd0a8a16
evidence program base buster-cc+528 6f60624cf1f2d93e
evidence program head buster-cc+0 894fddfcd2458342
evidence program head buster-cc+1056 a1a4f5aa03eb3473
evidence program head buster-cc+1584 e2bf2d03b36a908e
evidence program head buster-cc+2112 6d3c294ec51659c3
evidence program head buster-cc+2640 077454c70ca378eb
evidence program head buster-cc+3168 346d91fd8835462c
evidence program head buster-cc+3696 21a043c2d74b667a
evidence program head buster-cc+528 b4449e4fc4f3724b
evidence end

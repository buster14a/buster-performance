`buster-cc`, head `93aa775b4` over its base `c9324994a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fd372b590c2b6f0a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0038 (17 rounds) | 1.0012 (15 rounds) | 1.0000 (15 rounds) | 0.9989 (15 rounds) | 1.0015 (15 rounds) | 1.0061 (21 rounds) | 1.0020 (15 rounds) | 0.9984 (15 rounds) | **1.0015** | 1.0061 | 1.0016 | 2.48% |
| shell | 1.0020 (15 rounds) | 1.0003 (17 rounds) | 1.0011 (17 rounds) | 0.9930 (17 rounds) | 0.9994 (17 rounds) | 1.0082 | 0.9993 (17 rounds) | 0.9994 (17 rounds) | **1.0003** | 1.0082 | 1.0009 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0082.
evidence result speed buster-cc sqlite3 within 1.0061
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0082
evidence input shell 3c93cce10b411fd2

Compared: base `c9324994aa56d03f1a2bb698cf5d12bf1f9dc362` with the tree `23e86402f1d10816499fe91a41e897694720d872`, head `93aa775b49e836dc89a28f6320799375685cf20b` with the tree `68eae4a1e03039a0897e7a02162fecc3201f11ce`. The manifest `fd372b590c2b6f0a` has the hashes of what was compared.
evidence base c9324994aa56d03f1a2bb698cf5d12bf1f9dc362 23e86402f1d10816499fe91a41e897694720d872
evidence head 93aa775b49e836dc89a28f6320799375685cf20b 68eae4a1e03039a0897e7a02162fecc3201f11ce
evidence program base buster-cc+0 ba22b584b9b6039a
evidence program base buster-cc+1056 3e1da2e12d7fc45a
evidence program base buster-cc+1584 2daef2d415f89415
evidence program base buster-cc+2112 30d3c23d6246007b
evidence program base buster-cc+2640 0419227febdf9d03
evidence program base buster-cc+3168 67fa41ee4037df7e
evidence program base buster-cc+3696 b24375a3fd0a8a16
evidence program base buster-cc+528 6f60624cf1f2d93e
evidence program head buster-cc+0 ee88b697e75dabeb
evidence program head buster-cc+1056 5e761381f5ff39a1
evidence program head buster-cc+1584 a3686b59b7b05bd4
evidence program head buster-cc+2112 be70111568ed55a4
evidence program head buster-cc+2640 1ac09c129b2a2235
evidence program head buster-cc+3168 b9856f42f7e32b94
evidence program head buster-cc+3696 7a6f486d02537939
evidence program head buster-cc+528 3b1c1e96767bf6b1
evidence end

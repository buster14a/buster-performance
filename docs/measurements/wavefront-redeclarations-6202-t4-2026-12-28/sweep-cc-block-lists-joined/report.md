`buster-cc`, head `704aa2ef2` over its base `0805d055f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4215d98faed8b29a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9995 (17 rounds) | 1.0025 (17 rounds) | 1.0016 (17 rounds) | 0.9995 (17 rounds) | 0.9995 (17 rounds) | 1.0015 (17 rounds) | 1.0008 (17 rounds) | 1.0017 (17 rounds) | **1.0008** | 1.0025 | 0.9996 | 0.47% |
| shell | 1.0012 (17 rounds) | 1.0045 (17 rounds) | 1.0010 (17 rounds) | 0.9986 (17 rounds) | 1.0010 (17 rounds) | 1.0035 (17 rounds) | 1.0004 (17 rounds) | 1.0028 (15 rounds) | **1.0016** | 1.0045 | 1.0039 | 0.95% |
| lua33 | 1.0034 (17 rounds) | 1.0008 (15 rounds) | 0.9985 (15 rounds) | 0.9999 (17 rounds) | 0.9987 (15 rounds) | 1.0001 (17 rounds) | 0.9972 (15 rounds) | 1.0041 (17 rounds) | **1.0003** | 1.0041 | 1.0005 | 0.51% |
| musl1336 | 0.9997 (15 rounds) | 0.9973 (15 rounds) | 0.9970 (17 rounds) | 1.0010 (17 rounds) | 0.9982 (17 rounds) | 0.9971 (17 rounds) | 1.0014 (15 rounds) | 1.0023 (15 rounds) | **0.9993** | 1.0023 | 0.9997 | 0.90% |
| ctest220 | 1.0019 (17 rounds) | 0.9999 (17 rounds) | 1.0000 (19 rounds) | 0.9990 (17 rounds) | 0.9996 (17 rounds) | 0.9985 (17 rounds) | 1.0008 (17 rounds) | 1.0021 (19 rounds) | **1.0002** | 1.0021 | 1.0074 | 1.61% |

Within the 1% gate: the slowest placement reads 1.0045.
evidence result speed buster-cc sqlite3 within 1.0025
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0045
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0041
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0023
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0021
evidence input ctest220 0b1828ccf6750458

Compared: base `0805d055f9fbc7f8c52b567434eb54ace3e48cbf` with the tree `2dac8b42c5c65ee6d6799a43cc67e265caa48d1d`, head `704aa2ef219a080e28823767b85a04eec3cbfa89` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`. The manifest `4215d98faed8b29a` has the hashes of what was compared.
evidence base 0805d055f9fbc7f8c52b567434eb54ace3e48cbf 2dac8b42c5c65ee6d6799a43cc67e265caa48d1d
evidence head 704aa2ef219a080e28823767b85a04eec3cbfa89 b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence program base buster-cc+0 d548e8ed717377c9
evidence program base buster-cc+1056 2a29c52ff350dc88
evidence program base buster-cc+1584 6083cdb9c1e6e094
evidence program base buster-cc+2112 9c028824205dff83
evidence program base buster-cc+2640 f4fd82de42b1cc9f
evidence program base buster-cc+3168 efbe010631e3ed77
evidence program base buster-cc+3696 246749922de4bea6
evidence program base buster-cc+528 689ed4d94b898d79
evidence program head buster-cc+0 4f7ee4e93febacb4
evidence program head buster-cc+1056 d8423f6403010c5f
evidence program head buster-cc+1584 7ec986d9c818fb70
evidence program head buster-cc+2112 d1fb42bdd954406c
evidence program head buster-cc+2640 6c6f725a1d576634
evidence program head buster-cc+3168 120c2c269709273e
evidence program head buster-cc+3696 54d9b7f54f43ff1a
evidence program head buster-cc+528 b2a4c32ceec17b3d
evidence end

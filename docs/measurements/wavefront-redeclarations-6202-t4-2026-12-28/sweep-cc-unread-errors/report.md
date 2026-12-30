`buster-cc`, head `c944b513e` over its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cfe55e9b15440e94`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 (17 rounds) | 1.0042 (19 rounds) | 0.9985 (17 rounds) | 1.0020 (17 rounds) | 1.0001 (17 rounds) | 1.0019 (17 rounds) | 0.9996 (17 rounds) | 1.0005 (19 rounds) | **1.0008** | 1.0042 | 1.0009 | 0.89% |
| shell | 1.0049 (19 rounds) | 1.0027 (19 rounds) | 1.0021 (17 rounds) | 1.0013 (19 rounds) | 0.9971 (17 rounds) | 1.0049 (21 rounds) | 1.0013 (17 rounds) | 1.0010 (17 rounds) | **1.0019** | 1.0049 | 1.0052 | 0.96% |
| lua33 | 1.0023 (17 rounds) | 1.0016 (17 rounds) | 0.9986 (17 rounds) | 1.0021 (17 rounds) | 0.9999 (17 rounds) | 0.9998 (15 rounds) | 1.0004 (17 rounds) | 0.9939 (17 rounds) | **0.9998** | 1.0023 | 1.0013 | 0.96% |
| musl1336 | 1.0027 (21 rounds) | 1.0092 | 0.9976 (19 rounds) | 1.0012 (19 rounds) | 0.9975 (19 rounds) | 1.0029 (19 rounds) | 1.0011 (19 rounds) | 0.9993 (19 rounds) | **1.0014** | 1.0092 | 1.0005 | 1.12% |
| ctest220 | 0.9990 (19 rounds) | 1.0017 (19 rounds) | 1.0012 (17 rounds) | 0.9997 (17 rounds) | 0.9986 (19 rounds) | 1.0014 (19 rounds) | 1.0022 (19 rounds) | 0.9982 (19 rounds) | **1.0003** | 1.0022 | 1.0113 | 2.30% |

Within the 1% gate: the slowest placement reads 1.0092.
evidence result speed buster-cc sqlite3 within 1.0042
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0049
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0023
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0092
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0022
evidence input ctest220 0b1828ccf6750458

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `c944b513e8f0b8d801bfd9d68612b54b4352b175` with the tree `c2e51e0b49eb6fc55371eee9b058f917eb8a1a38`. The manifest `cfe55e9b15440e94` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head c944b513e8f0b8d801bfd9d68612b54b4352b175 c2e51e0b49eb6fc55371eee9b058f917eb8a1a38
evidence program base buster-cc+0 4f7ee4e93febacb4
evidence program base buster-cc+1056 d8423f6403010c5f
evidence program base buster-cc+1584 7ec986d9c818fb70
evidence program base buster-cc+2112 d1fb42bdd954406c
evidence program base buster-cc+2640 6c6f725a1d576634
evidence program base buster-cc+3168 120c2c269709273e
evidence program base buster-cc+3696 54d9b7f54f43ff1a
evidence program base buster-cc+528 b2a4c32ceec17b3d
evidence program head buster-cc+0 7a1bdafbd24702a9
evidence program head buster-cc+1056 5b77efd6e0bf8e79
evidence program head buster-cc+1584 f7b912de97f0fb65
evidence program head buster-cc+2112 be88e303dfb14ac4
evidence program head buster-cc+2640 b2e5962bb32454a3
evidence program head buster-cc+3168 16d18907d58f0a11
evidence program head buster-cc+3696 aeaf862b43c796fd
evidence program head buster-cc+528 2fa538575c57432b
evidence end

`buster-cc`, head `0805d055f` over its base `1c5587696` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `15876dde74089623`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (17 rounds) | 0.9994 (19 rounds) | 0.9986 (17 rounds) | 1.0019 (17 rounds) | 0.9996 (17 rounds) | 0.9982 (17 rounds) | 0.9969 (17 rounds) | 1.0052 (21 rounds) | **1.0000** | 1.0052 | 1.0016 | 1.38% |
| shell | 1.0002 (17 rounds) | 0.9980 (17 rounds) | 1.0004 (15 rounds) | 1.0043 (19 rounds) | 0.9966 (19 rounds) | 0.9999 (17 rounds) | 0.9992 (17 rounds) | 1.0019 (17 rounds) | **1.0001** | 1.0043 | 1.0032 | 0.92% |
| lua33 | 1.0004 (15 rounds) | 0.9961 (17 rounds) | 1.0003 (15 rounds) | 0.9998 (17 rounds) | 1.0047 (17 rounds) | 1.0008 (15 rounds) | 1.0003 (15 rounds) | 0.9994 (15 rounds) | **1.0002** | 1.0047 | 1.0016 | 0.70% |
| musl1336 | 1.0018 (15 rounds) | 1.0014 (15 rounds) | 1.0054 (17 rounds) | 1.0022 (15 rounds) | 0.9997 (15 rounds) | 1.0006 (15 rounds) | 1.0019 (15 rounds) | 0.9975 (15 rounds) | **1.0013** | 1.0054 | 0.9999 | 0.72% |
| ctest220 | 0.9964 (17 rounds) | 0.9967 (17 rounds) | 0.9991 (17 rounds) | 1.0011 (17 rounds) | 0.9982 (17 rounds) | 0.9976 (17 rounds) | 0.9997 (17 rounds) | 0.9979 (17 rounds) | **0.9983** | 1.0011 | 1.0087 | 1.47% |

Within the 1% gate: the slowest placement reads 1.0054.
evidence result speed buster-cc sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0043
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0047
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0054
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0011
evidence input ctest220 0b1828ccf6750458

Compared: base `1c55876969719d3eedacc71ac22f4bda737e7f53` with the tree `836a8a58ed59c5cc70afc32403f6b1513d09af21`, head `0805d055f9fbc7f8c52b567434eb54ace3e48cbf` with the tree `2dac8b42c5c65ee6d6799a43cc67e265caa48d1d`. The manifest `15876dde74089623` has the hashes of what was compared.
evidence base 1c55876969719d3eedacc71ac22f4bda737e7f53 836a8a58ed59c5cc70afc32403f6b1513d09af21
evidence head 0805d055f9fbc7f8c52b567434eb54ace3e48cbf 2dac8b42c5c65ee6d6799a43cc67e265caa48d1d
evidence program base buster-cc+0 a03323f53bd2297e
evidence program base buster-cc+1056 9c20b7e9ace58954
evidence program base buster-cc+1584 6d8f4630dacd8e9e
evidence program base buster-cc+2112 10943cbd960498e2
evidence program base buster-cc+2640 8ebb18124e3c8e6b
evidence program base buster-cc+3168 b52cf4a374b4684c
evidence program base buster-cc+3696 fd9c6eedeab3f6d0
evidence program base buster-cc+528 ef85ce747fbceb4b
evidence program head buster-cc+0 d548e8ed717377c9
evidence program head buster-cc+1056 2a29c52ff350dc88
evidence program head buster-cc+1584 6083cdb9c1e6e094
evidence program head buster-cc+2112 9c028824205dff83
evidence program head buster-cc+2640 f4fd82de42b1cc9f
evidence program head buster-cc+3168 efbe010631e3ed77
evidence program head buster-cc+3696 246749922de4bea6
evidence program head buster-cc+528 689ed4d94b898d79
evidence end

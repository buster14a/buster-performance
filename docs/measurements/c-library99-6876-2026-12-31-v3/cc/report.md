`buster-cc`, head `894c4afb1` over its base `d49b4c67c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0ff251527dd7bf02`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9950 (17 rounds) | 0.9993 (15 rounds) | 0.9999 (17 rounds) | 0.9983 (17 rounds) | 1.0000 (17 rounds) | 0.9999 (17 rounds) | 1.0011 (17 rounds) | 1.0002 (17 rounds) | **0.9992** | 1.0011 | 1.0021 | 2.27% |
| shell | 0.9979 (17 rounds) | 1.0000 (15 rounds) | 0.9997 (15 rounds) | 0.9963 (15 rounds) | 1.0013 (17 rounds) | 1.0001 (17 rounds) | 1.0023 (15 rounds) | 1.0006 (15 rounds) | **0.9998** | 1.0023 | 0.9997 | 1.96% |
| lua33 | 0.9979 (15 rounds) | 0.9984 (15 rounds) | 0.9958 (15 rounds) | 0.9982 (15 rounds) | 0.9957 (15 rounds) | 1.0035 (15 rounds) | 1.0008 (15 rounds) | 1.0005 (17 rounds) | **0.9989** | 1.0035 | 1.0010 | 1.42% |
| musl1336 | 1.0006 (15 rounds) | 1.0009 (15 rounds) | 0.9996 (15 rounds) | 1.0020 (15 rounds) | 0.9990 (15 rounds) | 1.0028 (17 rounds) | 1.0015 (15 rounds) | 1.0016 (15 rounds) | **1.0010** | 1.0028 | 1.0004 | 0.95% |
| ctest220 | 1.0000 (21 rounds) | 0.9986 (19 rounds) | 1.0028 (21 rounds) | 0.9984 (19 rounds) | 0.9971 (21 rounds) | 0.9991 (21 rounds) | 1.0016 (19 rounds) | 0.9984 (21 rounds) | **0.9995** | 1.0028 | 0.9999 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0035.
evidence result speed buster-cc sqlite3 within 1.0011
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0023
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0035
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0028
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0028
evidence input ctest220 0b1828ccf6750458

Compared: base `d49b4c67ccd71635eb22c2e81bf0d250dbf24956` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`, head `894c4afb1542bb05930caf8bba98853d861f07c9` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`. The manifest `0ff251527dd7bf02` has the hashes of what was compared.
evidence base d49b4c67ccd71635eb22c2e81bf0d250dbf24956 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence head 894c4afb1542bb05930caf8bba98853d861f07c9 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence program base buster-cc+0 9472b865a8cb8d17
evidence program base buster-cc+1056 6fd9d4cd58ed2958
evidence program base buster-cc+1584 e96ba9b8052831d3
evidence program base buster-cc+2112 3f85d2db763cb9b4
evidence program base buster-cc+2640 d576882ee23375d9
evidence program base buster-cc+3168 a523028215ca3f86
evidence program base buster-cc+3696 f041e5798901dcbd
evidence program base buster-cc+528 ea6b49fe61109bb4
evidence program head buster-cc+0 9f0f4c5be51ea721
evidence program head buster-cc+1056 64f4e557037edc5c
evidence program head buster-cc+1584 9c38f77e154c5f0e
evidence program head buster-cc+2112 a6071ad52845f385
evidence program head buster-cc+2640 71ac02721d493afe
evidence program head buster-cc+3168 0a38832e3fc315b5
evidence program head buster-cc+3696 d2d502b5ced1dd50
evidence program head buster-cc+528 07ffe43ff8d52975
evidence end

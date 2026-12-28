`buster-cc`, head `34ece8de2` over its base `5f6794715` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4f9792ad80705ef6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0042 (17 rounds) | 0.9989 (15 rounds) | 1.0017 (15 rounds) | 1.0021 (21 rounds) | 1.0061 (21 rounds) | 1.0017 (15 rounds) | 1.0025 (17 rounds) | 0.9979 (first 1.0131) | **1.0019** | 1.0061 | 1.0001 | 0.45% |
| shell | 1.0098 | 1.0044 (19 rounds) | 0.9990 (17 rounds) | 0.9969 (15 rounds) | 1.0038 (17 rounds) | 1.0040 (19 rounds) | 1.0006 (17 rounds) | 1.0013 (17 rounds) | **1.0025** | 1.0098 | 1.0011 | 0.70% |
| lua33 | 1.0033 (15 rounds) | 0.9998 (17 rounds) | 0.9986 (15 rounds) | 0.9974 (15 rounds) | 0.9991 (17 rounds) | 0.9975 (15 rounds) | 0.9997 (15 rounds) | 1.0018 (15 rounds) | **0.9997** | 1.0033 | 1.0003 | 0.82% |
| musl1336 | 0.9974 (15 rounds) | 0.9976 (15 rounds) | 0.9935 (15 rounds) | 0.9941 (15 rounds) | 1.0012 (15 rounds) | 0.9959 (15 rounds) | 0.9996 (15 rounds) | 1.0026 (15 rounds) | **0.9977** | 1.0026 | 1.0007 | 1.07% |
| ctest220 | 1.0022 (15 rounds) | 1.0034 (17 rounds) | 0.9976 (15 rounds) | 0.9991 (21 rounds) | 0.9923 (23 rounds) | 0.9982 (19 rounds) | 1.0031 (17 rounds) | 1.0026 (19 rounds) | **0.9998** | 1.0034 | 1.0073 | 2.30% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p3696 | 0.9979 | 1.0001 | 1.64% |

Within the 1% gate: the slowest placement reads 1.0098.
evidence result speed buster-cc sqlite3 within 1.0061
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0098
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0033
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0026
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0034
evidence input ctest220 0b1828ccf6750458

Compared: base `5f6794715eb6b8986384b1de8f17ccb9046aaa60` with the tree `e4c856f46237838cd56b3e0234ac8ccacf1df34a`, head `34ece8de236bfbc1de724822c8d9ba4ebda0f29a` with the tree `877de431ba9f6b35c506511c44fe7f29f95c849b`. The manifest `4f9792ad80705ef6` has the hashes of what was compared.
evidence base 5f6794715eb6b8986384b1de8f17ccb9046aaa60 e4c856f46237838cd56b3e0234ac8ccacf1df34a
evidence head 34ece8de236bfbc1de724822c8d9ba4ebda0f29a 877de431ba9f6b35c506511c44fe7f29f95c849b
evidence program base buster-cc+0 d669a660e11f4f8e
evidence program base buster-cc+1056 e00026894365c7b0
evidence program base buster-cc+1584 d8348d56571f9b3a
evidence program base buster-cc+2112 441111fb3fb7f44b
evidence program base buster-cc+2640 4a6740a2f978e968
evidence program base buster-cc+3168 c4f0ca5897b968ee
evidence program base buster-cc+3696 6e2cff8fbecb051b
evidence program base buster-cc+528 243ecfa85a840624
evidence program head buster-cc+0 6bb139d72e351fa9
evidence program head buster-cc+1056 23d4bf159fb09910
evidence program head buster-cc+1584 831d289e92a42650
evidence program head buster-cc+2112 8660817ad11127b1
evidence program head buster-cc+2640 ed90857e390d202b
evidence program head buster-cc+3168 e824b7340293f483
evidence program head buster-cc+3696 3d584ca6974218f2
evidence program head buster-cc+528 d55fbb311501839b
evidence end

`buster-opt -O2`, head `34ece8de2` over its base `5f6794715` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `deb3b95a8872aae1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0037 (17 rounds) | 0.9982 (17 rounds) | 1.0041 (15 rounds) | 1.0022 (15 rounds) | 0.9976 (17 rounds) | 1.0017 (15 rounds) | 0.9998 (15 rounds) | 1.0031 (17 rounds) | **1.0013** | 1.0041 | 1.0018 | 0.64% |
| shell | 1.0026 (19 rounds) | 0.9990 (17 rounds) | 1.0065 (23 rounds) | 0.9978 (15 rounds) | 0.9991 (17 rounds) | 1.0006 (15 rounds) | 1.0007 (17 rounds) | 0.9955 (19 rounds) | **1.0002** | 1.0065 | 0.9994 | 0.73% |
| lua33 | 1.0046 (15 rounds) | 1.0034 (19 rounds) | 1.0065 (21 rounds) | 1.0026 (15 rounds) | 1.0001 (17 rounds) | 1.0031 (15 rounds) | 1.0010 (15 rounds) | 1.0007 (17 rounds) | **1.0027** | 1.0065 | 0.9993 | 0.64% |
| musl1336 | 1.0020 (17 rounds) | 1.0039 (19 rounds) | 1.0092 | 0.9981 (17 rounds) | 1.0022 (17 rounds) | 1.0075 | 0.9972 (17 rounds) | 0.9990 (17 rounds) | **1.0024** | 1.0092 | 0.9975 | 1.50% |
| ctest220 | 1.0049 (19 rounds) | 1.0006 (19 rounds) | 0.9986 (19 rounds) | 0.9988 (19 rounds) | 0.9967 (19 rounds) | 1.0007 (19 rounds) | 1.0031 (21 rounds) | 0.9941 (19 rounds) | **0.9997** | 1.0049 | 1.0004 | 1.03% |

Within the 1% gate: the slowest placement reads 1.0092.
evidence result speed buster-opt sqlite3 within 1.0041
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0065
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0065
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0092
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0049
evidence input ctest220 0b1828ccf6750458

Compared: base `5f6794715eb6b8986384b1de8f17ccb9046aaa60` with the tree `e4c856f46237838cd56b3e0234ac8ccacf1df34a`, head `34ece8de236bfbc1de724822c8d9ba4ebda0f29a` with the tree `877de431ba9f6b35c506511c44fe7f29f95c849b`. The manifest `deb3b95a8872aae1` has the hashes of what was compared.
evidence base 5f6794715eb6b8986384b1de8f17ccb9046aaa60 e4c856f46237838cd56b3e0234ac8ccacf1df34a
evidence head 34ece8de236bfbc1de724822c8d9ba4ebda0f29a 877de431ba9f6b35c506511c44fe7f29f95c849b
evidence program base buster-opt+0 66f36ef5b958eac9
evidence program base buster-opt+1056 c253985115ca6b64
evidence program base buster-opt+1584 8a53f2d4795b3eb6
evidence program base buster-opt+2112 26c7c95865d21cec
evidence program base buster-opt+2640 dea3d0fec74980e8
evidence program base buster-opt+3168 95b028e00c5c19e8
evidence program base buster-opt+3696 55b3c284637509f7
evidence program base buster-opt+528 94fee24a940f0e35
evidence program head buster-opt+0 783a3653729fc0a5
evidence program head buster-opt+1056 3566d548a0b2b98c
evidence program head buster-opt+1584 52a4a658ceb14138
evidence program head buster-opt+2112 8f0eafc336cce695
evidence program head buster-opt+2640 38afd86882c2eb31
evidence program head buster-opt+3168 e4f6b14e22828ecd
evidence program head buster-opt+3696 f2a3241589e53ebe
evidence program head buster-opt+528 908dbb7560b8964a
evidence end

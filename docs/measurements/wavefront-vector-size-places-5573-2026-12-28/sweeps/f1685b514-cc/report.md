`buster-cc`, head `f1685b514` over its base `dcd5860e2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `54146fafcebaa6e9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9977 (15 rounds) | 1.0039 (17 rounds) | 0.9979 (15 rounds) | 0.9988 (15 rounds) | 0.9974 (15 rounds) | 0.9978 (15 rounds) | 0.9963 (15 rounds) | 1.0008 (15 rounds) | **0.9988** | 1.0039 | 1.0017 | 2.45% |
| shell | 1.0003 (17 rounds) | 1.0056 (19 rounds) | 0.9974 (17 rounds) | 1.0007 (17 rounds) | 1.0002 (17 rounds) | 0.9991 (19 rounds) | 0.9998 (17 rounds) | 1.0013 (17 rounds) | **1.0006** | 1.0056 | 1.0022 | 0.66% |
| lua33 | 0.9931 (15 rounds) | 1.0059 (first 1.0108) | 0.9976 (15 rounds) | 0.9986 (15 rounds) | 0.9965 (17 rounds) | 0.9954 (17 rounds) | 1.0049 (19 rounds) | 0.9994 (17 rounds) | **0.9989** | 1.0059 | 1.0012 | 1.34% |
| musl1336 | 1.0031 (17 rounds) | 1.0024 (15 rounds) | 0.9971 (17 rounds) | 1.0025 (15 rounds) | 0.9980 (19 rounds) | 0.9959 (15 rounds) | 0.9946 (15 rounds) | 1.0044 (17 rounds) | **0.9998** | 1.0044 | 0.9994 | 0.98% |
| ctest220 | 1.0003 (19 rounds) | 1.0027 (19 rounds) | 0.9998 (19 rounds) | 1.0014 (21 rounds) | 0.9975 (19 rounds) | 0.9946 (19 rounds) | 0.9996 (21 rounds) | 0.9999 (21 rounds) | **0.9995** | 1.0027 | 1.0077 | 1.79% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p528 | 1.0059 | 1.0012 | 0.34% |

Within the 1% gate: the slowest placement reads 1.0059.
evidence result speed buster-cc sqlite3 within 1.0039
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0056
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0059
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0044
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0027
evidence input ctest220 0b1828ccf6750458

Compared: base `dcd5860e20eb70346ad65de344049c9fd8840783` with the tree `af2bcfd83db31af537fea55f408b4f4a0f4ed2aa`, head `f1685b51499a5511700d51030e415b2a28b7fc7e` with the tree `3c400ba92b41cc97371599bd4a8dfb0f5096f81e`. The manifest `54146fafcebaa6e9` has the hashes of what was compared.
evidence base dcd5860e20eb70346ad65de344049c9fd8840783 af2bcfd83db31af537fea55f408b4f4a0f4ed2aa
evidence head f1685b51499a5511700d51030e415b2a28b7fc7e 3c400ba92b41cc97371599bd4a8dfb0f5096f81e
evidence program base buster-cc+0 8c0ac0899dc11047
evidence program base buster-cc+1056 c74d30814419897c
evidence program base buster-cc+1584 0660f74370600120
evidence program base buster-cc+2112 eac8cf79961758be
evidence program base buster-cc+2640 6ebd8e3c81d2a8f5
evidence program base buster-cc+3168 2b8d2b98c27c72d2
evidence program base buster-cc+3696 0f24db3476459580
evidence program base buster-cc+528 2b408b98b5d87d94
evidence program head buster-cc+0 49db010473914491
evidence program head buster-cc+1056 ff457a4366267f70
evidence program head buster-cc+1584 01f98056892e0cc8
evidence program head buster-cc+2112 2f6ddd18189b02a7
evidence program head buster-cc+2640 133ba73c904ba427
evidence program head buster-cc+3168 ff9c0ca032c47c75
evidence program head buster-cc+3696 90bfddf5100ef4be
evidence program head buster-cc+528 f2ef68e870841516
evidence end

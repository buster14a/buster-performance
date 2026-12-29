`buster-cc`, head `58ca514e9` over its base `9a58261ad` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7ccf8825ef852179`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0053 (19 rounds) | 1.0034 (15 rounds) | 1.0007 (17 rounds) | 1.0033 (17 rounds) | 1.0020 (17 rounds) | 1.0015 (15 rounds) | 1.0027 (15 rounds) | 1.0055 (19 rounds) | **1.0031** | 1.0055 | 1.0001 | 0.96% |
| shell | 0.9994 (17 rounds) | 1.0064 (23 rounds) | 0.9964 (17 rounds) | 0.9997 (17 rounds) | 1.0041 (17 rounds) | 0.9973 (17 rounds) | 1.0019 (17 rounds) | 1.0035 (17 rounds) | **1.0011** | 1.0064 | 1.0020 | 1.16% |
| lua33 | 1.0037 (17 rounds) | 1.0038 (15 rounds) | 1.0035 (17 rounds) | 1.0084 | 0.9964 (15 rounds) | 0.9966 (15 rounds) | 1.0083 | 1.0116 (first 1.0101) | **1.0040** | 1.0116 | 1.0017 | 0.82% |
| musl1336 | 0.9975 (17 rounds) | 1.0021 (15 rounds) | 1.0001 (17 rounds) | 1.0057 (19 rounds) | 1.0022 (15 rounds) | 1.0003 (15 rounds) | 0.9981 (15 rounds) | 1.0008 (15 rounds) | **1.0009** | 1.0057 | 1.0007 | 0.67% |
| ctest220 | 1.0060 | 1.0056 (21 rounds) | 1.0023 (21 rounds) | 1.0089 | 0.9942 (23 rounds) | 1.0000 (21 rounds) | 1.0069 | 1.0081 | **1.0040** | 1.0089 | 1.0094 | 2.35% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p3696 | 1.0116 | 1.0000 | 0.13% |

**Over the 1% gate**: the slowest placement reads 1.0116.
evidence result speed buster-cc sqlite3 within 1.0055
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0064
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0116
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0057
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0089
evidence input ctest220 0b1828ccf6750458

Compared: base `9a58261adcc03d5161af714c86fc6b428aa9ec4a` with the tree `c03c1f1f9a901c6944f6750791a3bcb9f6e740d5`, head `58ca514e98f009ca51e9e4f412641dd430fe9f38` with the tree `304b219145616b139ad1fca5bafe71a88319f151`. The manifest `7ccf8825ef852179` has the hashes of what was compared.
evidence base 9a58261adcc03d5161af714c86fc6b428aa9ec4a c03c1f1f9a901c6944f6750791a3bcb9f6e740d5
evidence head 58ca514e98f009ca51e9e4f412641dd430fe9f38 304b219145616b139ad1fca5bafe71a88319f151
evidence program base buster-cc+0 a6cd32dcaabaf36f
evidence program base buster-cc+1056 7c92b7338dce1691
evidence program base buster-cc+1584 8508aaa3109812bd
evidence program base buster-cc+2112 47c7ddb9b915347f
evidence program base buster-cc+2640 9807656e3d17843e
evidence program base buster-cc+3168 16c14c6e206000d4
evidence program base buster-cc+3696 19be2dd67d47a842
evidence program base buster-cc+528 6624da0fa52036d9
evidence program head buster-cc+0 bf88068829a704ee
evidence program head buster-cc+1056 6a176fbccbe3e105
evidence program head buster-cc+1584 1047090e0a68b811
evidence program head buster-cc+2112 1c110f17c24cb157
evidence program head buster-cc+2640 08032c91bcb71af8
evidence program head buster-cc+3168 bad3248c5e5364f2
evidence program head buster-cc+3696 377dad843b14d1e9
evidence program head buster-cc+528 f08effa53557cf24
evidence end

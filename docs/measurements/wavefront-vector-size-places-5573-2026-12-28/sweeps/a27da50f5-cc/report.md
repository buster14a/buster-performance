`buster-cc`, head `a27da50f5` over its base `c3bb5d119` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6a754336f631a9b6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0037 (15 rounds) | 1.0029 (17 rounds) | 1.0003 (17 rounds) | 0.9996 (17 rounds) | 1.0021 (15 rounds) | 0.9990 (15 rounds) | 1.0007 (15 rounds) | 1.0001 (17 rounds) | **1.0011** | 1.0037 | 1.0012 | 1.28% |
| shell | 1.0043 (17 rounds) | 1.0043 (19 rounds) | 1.0056 (19 rounds) | 0.9964 (17 rounds) | 1.0046 (19 rounds) | 1.0040 (17 rounds) | 1.0033 (19 rounds) | 1.0022 (17 rounds) | **1.0031** | 1.0056 | 1.0008 | 0.87% |
| lua33 | 1.0061 (23 rounds) | 1.0039 (17 rounds) | 1.0035 (17 rounds) | 0.9985 (15 rounds) | 1.0024 (15 rounds) | 1.0009 (17 rounds) | 0.9963 (15 rounds) | 0.9997 (15 rounds) | **1.0014** | 1.0061 | 1.0022 | 1.17% |
| musl1336 | 1.0061 (23 rounds) | 1.0012 (19 rounds) | 1.0049 (17 rounds) | 1.0022 (17 rounds) | 1.0063 (23 rounds) | 1.0029 (19 rounds) | 1.0029 (15 rounds) | 1.0060 (21 rounds) | **1.0041** | 1.0063 | 1.0001 | 0.60% |
| ctest220 | 1.0022 (19 rounds) | 1.0027 (17 rounds) | 1.0048 (21 rounds) | 1.0036 (19 rounds) | 1.0002 (17 rounds) | 1.0003 (19 rounds) | 1.0030 (23 rounds) | 1.0015 (19 rounds) | **1.0023** | 1.0048 | 1.0034 | 0.96% |

Within the 1% gate: the slowest placement reads 1.0063.
evidence result speed buster-cc sqlite3 within 1.0037
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0056
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0061
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0063
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0048
evidence input ctest220 0b1828ccf6750458

Compared: base `c3bb5d119b691d101f125f9ce1a8394db39a2d6a` with the tree `94e85d3216f8c43e7610467ce7350fbba38ca595`, head `a27da50f5a4ca302221c4e48c4901463227df405` with the tree `1b2416e6635a9957db68695b0c876a199075274e`. The manifest `6a754336f631a9b6` has the hashes of what was compared.
evidence base c3bb5d119b691d101f125f9ce1a8394db39a2d6a 94e85d3216f8c43e7610467ce7350fbba38ca595
evidence head a27da50f5a4ca302221c4e48c4901463227df405 1b2416e6635a9957db68695b0c876a199075274e
evidence program base buster-cc+0 f0d328c5e2f01e49
evidence program base buster-cc+1056 56cde066560b70b6
evidence program base buster-cc+1584 4676374971af63e1
evidence program base buster-cc+2112 797acaf83c4c18e5
evidence program base buster-cc+2640 03ae3e49a5fcdbca
evidence program base buster-cc+3168 cf656cbd18113234
evidence program base buster-cc+3696 ddccd13fc6a0bcfa
evidence program base buster-cc+528 2ad6ca471fda710a
evidence program head buster-cc+0 0a3c5653bd0dd89c
evidence program head buster-cc+1056 726fbfb189382404
evidence program head buster-cc+1584 fd02b40f84c84e8d
evidence program head buster-cc+2112 ce7f14489c90c56a
evidence program head buster-cc+2640 a377be40e0e51f8a
evidence program head buster-cc+3168 3b655b10be69c04d
evidence program head buster-cc+3696 6defdae04cf56dba
evidence program head buster-cc+528 b2bc2b5be3fe014f
evidence end

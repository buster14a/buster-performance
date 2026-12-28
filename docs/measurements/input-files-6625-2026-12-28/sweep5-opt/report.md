`buster-opt -O2`, head `8307a938c` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ab0359242e5a7b6d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0074 | 0.9976 (15 rounds) | 0.9977 (15 rounds) | 1.0038 (15 rounds) | 1.0005 (13 rounds) | 0.9981 (15 rounds) | 1.0010 (15 rounds) | 1.0019 (15 rounds) | **1.0010** | 1.0074 | 1.0006 | 1.35% |
| shell | 1.0043 (19 rounds) | 0.9966 (15 rounds) | 0.9991 (15 rounds) | 0.9989 (15 rounds) | 0.9960 (15 rounds) | 0.9969 (17 rounds) | 1.0010 (15 rounds) | 0.9977 (15 rounds) | **0.9988** | 1.0043 | 0.9986 | 1.00% |
| lua33 | 1.0008 (17 rounds) | 0.9995 (15 rounds) | 0.9980 (15 rounds) | 1.0001 (15 rounds) | 1.0001 (15 rounds) | 1.0002 (17 rounds) | 1.0021 (15 rounds) | 0.9988 (15 rounds) | **0.9999** | 1.0021 | 1.0011 | 1.17% |
| musl1336 | 1.0020 (15 rounds) | 0.9974 (17 rounds) | 1.0088 | 0.9978 (17 rounds) | 1.0017 (15 rounds) | 0.9921 (17 rounds) | 1.0041 (17 rounds) | 0.9978 (15 rounds) | **1.0002** | 1.0088 | 0.9964 | 4.80% |
| ctest220 | 0.9975 (21 rounds) | 0.9962 (21 rounds) | 1.0035 (19 rounds) | 1.0189 (first 1.0150) | 1.0012 (19 rounds) | 0.9976 (first 1.0102) | 0.9997 (17 rounds) | 1.0020 (17 rounds) | **1.0021** | 1.0189 | 1.0026 | 1.63% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p1584 | 1.0189 | 1.0041 | 0.61% |
| ctest220 at p2640 | 0.9976 | 1.0075 | 2.80% |

**Over the 1% gate**: the slowest placement reads 1.0189.
evidence result speed buster-opt sqlite3 within 1.0074
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0043
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0021
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0088
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 over 1.0189
evidence input ctest220 0b1828ccf6750458

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `8307a938c5c1987852edd2444734fb769fd9175f` with the tree `223108410bc9020d6ecc6dcaebbc911f070dbeeb`. The manifest `ab0359242e5a7b6d` has the hashes of what was compared.
evidence base 1c4e6c05de1031a2c9f0b822fff075fa416a6d90 3db1edd385ffb36ab708ee0e2db9ad3453b1a14d
evidence head 8307a938c5c1987852edd2444734fb769fd9175f 223108410bc9020d6ecc6dcaebbc911f070dbeeb
evidence program base buster-opt+0 f1e72c9de0891c4e
evidence program base buster-opt+1056 3ce4d4bf20be9f71
evidence program base buster-opt+1584 ce31222986ac920a
evidence program base buster-opt+2112 099e59bc202e7952
evidence program base buster-opt+2640 8689954f2d47e50e
evidence program base buster-opt+3168 5c1520ad2f3ab6ba
evidence program base buster-opt+3696 f217fd07789e38b9
evidence program base buster-opt+528 a1926d497caeef88
evidence program head buster-opt+0 0115b19e46be3f13
evidence program head buster-opt+1056 324aad1d9351a617
evidence program head buster-opt+1584 d8abb54308643b69
evidence program head buster-opt+2112 606caf61ca88343a
evidence program head buster-opt+2640 54aa5c0dda8cd973
evidence program head buster-opt+3168 814850dc0117a2b2
evidence program head buster-opt+3696 69457bc6120f97ce
evidence program head buster-opt+528 40472bd1a01b8936
evidence end

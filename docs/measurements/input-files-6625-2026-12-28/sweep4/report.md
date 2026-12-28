`buster-cc`, head `8307a938c` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f77592adb271e735`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0013 (17 rounds) | 0.9974 (17 rounds) | 1.0012 (19 rounds) | 1.0034 (17 rounds) | 1.0018 (19 rounds) | 1.0059 (23 rounds) | 0.9993 (15 rounds) | 0.9981 (15 rounds) | **1.0010** | 1.0059 | 1.0001 | 0.50% |
| shell | 1.0010 (17 rounds) | 0.9977 (17 rounds) | 1.0028 (19 rounds) | 0.9989 (19 rounds) | 0.9996 (17 rounds) | 0.9992 (19 rounds) | 1.0006 (17 rounds) | 1.0080 | **1.0010** | 1.0080 | 1.0024 | 1.02% |
| lua33 | 0.9956 (15 rounds) | 1.0024 (15 rounds) | 1.0101 (first 1.0113) | 0.9962 (17 rounds) | 1.0048 (19 rounds) | 1.0010 (17 rounds) | 1.0026 (15 rounds) | 0.9994 (15 rounds) | **1.0015** | 1.0101 | 1.0010 | 0.96% |
| musl1336 | 1.0096 | 1.0068 (23 rounds) | 1.0141 (first 1.0124) | 1.0034 (17 rounds) | 1.0059 (23 rounds) | 1.0057 (19 rounds) | 1.0028 (17 rounds) | 1.0046 (17 rounds) | **1.0066** | 1.0141 | 1.0000 | 1.26% |
| ctest220 | 1.0077 | 1.0023 (19 rounds) | 1.0029 (21 rounds) | 1.0017 (21 rounds) | 1.0036 (21 rounds) | 1.0096 | 1.0072 | 1.0069 | **1.0052** | 1.0096 | 1.0046 | 0.86% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p1056 | 1.0101 | 1.0006 | 0.58% |
| musl1336 at p1056 | 1.0141 | 1.0011 | 0.79% |

**Over the 1% gate**: the slowest placement reads 1.0141.
evidence result speed buster-cc sqlite3 within 1.0059
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0080
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0101
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 over 1.0141
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0096
evidence input ctest220 0b1828ccf6750458

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `8307a938c5c1987852edd2444734fb769fd9175f` with the tree `223108410bc9020d6ecc6dcaebbc911f070dbeeb`. The manifest `f77592adb271e735` has the hashes of what was compared.
evidence base 1c4e6c05de1031a2c9f0b822fff075fa416a6d90 3db1edd385ffb36ab708ee0e2db9ad3453b1a14d
evidence head 8307a938c5c1987852edd2444734fb769fd9175f 223108410bc9020d6ecc6dcaebbc911f070dbeeb
evidence program base buster-cc+0 1cdeb758f3e47b4e
evidence program base buster-cc+1056 bf740a13c469fece
evidence program base buster-cc+1584 0b4afe1b7857f003
evidence program base buster-cc+2112 ea5fd052f52d3d22
evidence program base buster-cc+2640 ac6392ea6888fa29
evidence program base buster-cc+3168 6bb7a994cd36a3c8
evidence program base buster-cc+3696 c6348c7fbee034a3
evidence program base buster-cc+528 34dc457557b4e3d4
evidence program head buster-cc+0 ead969deb2afc48d
evidence program head buster-cc+1056 7c1bb4bd37f891f5
evidence program head buster-cc+1584 7aea3781f2a1f73b
evidence program head buster-cc+2112 37a5bf0670c98401
evidence program head buster-cc+2640 1968a962c41a9e14
evidence program head buster-cc+3168 d0241c4960ac9a3d
evidence program head buster-cc+3696 1ea99607588b5819
evidence program head buster-cc+528 26c556794108c2b4
evidence end

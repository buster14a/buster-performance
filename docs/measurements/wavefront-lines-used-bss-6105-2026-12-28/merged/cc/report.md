`buster-cc`, head `f2ad19dd8` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2078049373f20739`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0029 (17 rounds) | 0.9995 (19 rounds) | 1.0014 (17 rounds) | 0.9979 (17 rounds) | 1.0037 (17 rounds) | 1.0078 | 0.9999 (15 rounds) | 1.0016 (15 rounds) | **1.0018** | 1.0078 | 1.0001 | 1.73% |
| shell | 0.9955 (19 rounds) | 0.9996 (23 rounds) | 1.0008 (17 rounds) | 1.0023 (17 rounds) | 0.9971 (17 rounds) | 1.0028 (17 rounds) | 0.9984 (17 rounds) | 1.0022 (17 rounds) | **0.9998** | 1.0028 | 1.0011 | 1.56% |
| lua33 | 1.0018 (21 rounds) | 1.0031 (15 rounds) | 1.0003 (15 rounds) | 0.9995 (15 rounds) | 1.0058 (21 rounds) | 1.0064 (23 rounds) | 1.0019 (15 rounds) | 0.9997 (15 rounds) | **1.0023** | 1.0064 | 1.0014 | 0.71% |
| musl1336 | 0.9991 (17 rounds) | 0.9966 (15 rounds) | 1.0019 (15 rounds) | 1.0027 (15 rounds) | 1.0027 (17 rounds) | 1.0045 (17 rounds) | 0.9995 (17 rounds) | 1.0017 (15 rounds) | **1.0011** | 1.0045 | 0.9997 | 0.71% |
| ctest220 | 1.0002 (19 rounds) | 0.9976 (19 rounds) | 0.9972 (19 rounds) | 1.0019 (19 rounds) | 1.0011 (19 rounds) | 1.0042 (23 rounds) | 1.0015 (21 rounds) | 0.9982 (17 rounds) | **1.0002** | 1.0042 | 1.0058 | 1.01% |

Within the 1% gate: the slowest placement reads 1.0078.
evidence result speed buster-cc sqlite3 within 1.0078
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0028
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0064
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0045
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0042
evidence input ctest220 0b1828ccf6750458

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `f2ad19dd8d7e356d8528b8e54bc98285ef79185e` with the tree `58c3d6e2b7f06c1fcab3f3ec95405e77b54c9c08`. The manifest `2078049373f20739` has the hashes of what was compared.
evidence base 1c4e6c05de1031a2c9f0b822fff075fa416a6d90 3db1edd385ffb36ab708ee0e2db9ad3453b1a14d
evidence head f2ad19dd8d7e356d8528b8e54bc98285ef79185e 58c3d6e2b7f06c1fcab3f3ec95405e77b54c9c08
evidence program base buster-cc+0 1cdeb758f3e47b4e
evidence program base buster-cc+1056 bf740a13c469fece
evidence program base buster-cc+1584 0b4afe1b7857f003
evidence program base buster-cc+2112 ea5fd052f52d3d22
evidence program base buster-cc+2640 ac6392ea6888fa29
evidence program base buster-cc+3168 6bb7a994cd36a3c8
evidence program base buster-cc+3696 c6348c7fbee034a3
evidence program base buster-cc+528 34dc457557b4e3d4
evidence program head buster-cc+0 edcd018c25bd2fe5
evidence program head buster-cc+1056 aa121605278e0a72
evidence program head buster-cc+1584 d0132d0daae46748
evidence program head buster-cc+2112 e83952265e0afce8
evidence program head buster-cc+2640 78b9bd4d06d663c4
evidence program head buster-cc+3168 748584978078599c
evidence program head buster-cc+3696 86eca4fbcf4be0a5
evidence program head buster-cc+528 3bb9f85aef6c4c84
evidence end

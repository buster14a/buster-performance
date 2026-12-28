`buster-cc`, head `94f6e1b40` over its base `1bdb438aa` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `771cc16fe634bab0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0039 (17 rounds) | 1.0027 (15 rounds) | 1.0003 (17 rounds) | 1.0007 (19 rounds) | 1.0025 (15 rounds) | 0.9962 (15 rounds) | 1.0001 (15 rounds) | 0.9985 (15 rounds) | **1.0006** | 1.0039 | 0.9996 | 0.93% |
| shell | 1.0032 (17 rounds) | 0.9941 (17 rounds) | 1.0016 (17 rounds) | 1.0015 (19 rounds) | 0.9998 (17 rounds) | 0.9968 (17 rounds) | 0.9987 (17 rounds) | 1.0021 (17 rounds) | **0.9997** | 1.0032 | 1.0007 | 1.07% |
| lua33 | 0.9972 (17 rounds) | 0.9885 (17 rounds) | 1.0092 | 1.0074 | 1.0017 (15 rounds) | 0.9927 (15 rounds) | 1.0033 (15 rounds) | 1.0027 (15 rounds) | **1.0003** | 1.0092 | 1.0006 | 1.04% |
| musl1336 | 1.0090 (first 1.0127) | 1.0012 (19 rounds) | 1.0127 (first 1.0121) | 1.0114 (first 1.0161) | 1.0078 | 1.0059 (23 rounds) | 1.0042 (17 rounds) | 1.0069 (23 rounds) | **1.0074** | 1.0127 | 1.0021 | 1.16% |
| ctest220 | 1.0007 (19 rounds) | 0.9988 (21 rounds) | 1.0055 (23 rounds) | 1.0074 | 1.0057 (23 rounds) | 1.0048 (19 rounds) | 1.0027 (19 rounds) | 1.0074 | **1.0041** | 1.0074 | 1.0044 | 0.79% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p0 | 1.0090 | 0.9981 | 0.63% |
| musl1336 at p1056 | 1.0127 | 1.0006 | 0.66% |
| musl1336 at p1584 | 1.0114 | 1.0015 | 0.50% |

**Over the 1% gate**: the slowest placement reads 1.0127.
evidence result speed buster-cc sqlite3 within 1.0039
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0032
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0092
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 over 1.0127
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0074
evidence input ctest220 0b1828ccf6750458

Compared: base `1bdb438aa7c05f66800de37a23d589bd9cc3a8b2` with the tree `70bf4393951fd5be11a5fb63fb966db1c98494a4`, head `94f6e1b40054cd691997c5c47eb2a8da3d2c9635` with the tree `f9f3f36617356fd3b7ce5933ff73e2d9def10113`. The manifest `771cc16fe634bab0` has the hashes of what was compared.
evidence base 1bdb438aa7c05f66800de37a23d589bd9cc3a8b2 70bf4393951fd5be11a5fb63fb966db1c98494a4
evidence head 94f6e1b40054cd691997c5c47eb2a8da3d2c9635 f9f3f36617356fd3b7ce5933ff73e2d9def10113
evidence program base buster-cc+0 4898c3395c045a91
evidence program base buster-cc+1056 485cd4bbe770c76a
evidence program base buster-cc+1584 5a526e89ca16b093
evidence program base buster-cc+2112 5016f69c49bc851c
evidence program base buster-cc+2640 47efe49dc5e8a5c2
evidence program base buster-cc+3168 aa99414ad001cde6
evidence program base buster-cc+3696 32df5efaea8b24eb
evidence program base buster-cc+528 fb412eb2959b7384
evidence program head buster-cc+0 bc6e56860c76d69d
evidence program head buster-cc+1056 a9680e4f79911678
evidence program head buster-cc+1584 5ff2d48842f46334
evidence program head buster-cc+2112 6e0223502be4b1e1
evidence program head buster-cc+2640 381f1c11ffad6e72
evidence program head buster-cc+3168 5fc8024169a90bf7
evidence program head buster-cc+3696 47fbbc4e13681adb
evidence program head buster-cc+528 95b7df9c0e6e32d3
evidence end

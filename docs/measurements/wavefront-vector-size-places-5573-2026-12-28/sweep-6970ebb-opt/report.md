`buster-opt -O2`, head `6970ebb63` over its base `7ea5acc44` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `953a6f2f032fad38`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0028 (21 rounds) | 1.0055 (19 rounds) | 1.0039 (17 rounds) | 1.0002 (17 rounds) | 1.0022 (15 rounds) | 0.9962 (17 rounds) | 0.9998 (15 rounds) | 0.9999 (15 rounds) | **1.0013** | 1.0055 | 0.9996 | 0.75% |
| shell | 1.0035 (21 rounds) | 1.0012 (17 rounds) | 1.0050 (19 rounds) | 1.0028 (17 rounds) | 1.0014 (17 rounds) | 0.9981 (15 rounds) | 1.0053 (17 rounds) | 1.0007 (15 rounds) | **1.0022** | 1.0053 | 0.9999 | 0.81% |
| lua33 | 1.0041 (19 rounds) | 1.0009 (17 rounds) | 1.0027 (13 rounds) | 1.0007 (15 rounds) | 1.0027 (15 rounds) | 1.0010 (17 rounds) | 0.9998 (15 rounds) | 1.0016 (15 rounds) | **1.0017** | 1.0041 | 0.9994 | 0.91% |
| musl1336 | 1.0067 | 1.0044 (19 rounds) | 1.0118 (first 1.0128) | 1.0046 (19 rounds) | 1.0087 | 1.0052 (19 rounds) | 0.9977 (17 rounds) | 0.9982 (17 rounds) | **1.0046** | 1.0118 | 0.9990 | 1.09% |
| ctest220 | 0.9968 (19 rounds) | 1.0036 (19 rounds) | 1.0018 (17 rounds) | 1.0034 (19 rounds) | 1.0014 (21 rounds) | 1.0091 | 1.0087 | 1.0044 (23 rounds) | **1.0036** | 1.0091 | 1.0019 | 3.12% |
| raddbg | 1.0008 (15 rounds) | 1.0034 (17 rounds) | 1.0031 (15 rounds) | 1.0003 (17 rounds) | 1.0002 (23 rounds) | 1.0028 (15 rounds) | 1.0049 (21 rounds) | 1.0045 (21 rounds) | **1.0025** | 1.0049 | 1.0003 | 0.71% |
| radbin | 1.0014 (17 rounds) | 1.0016 (15 rounds) | 1.0038 (17 rounds) | 1.0059 | 1.0046 (21 rounds) | 1.0030 (15 rounds) | 1.0097 (first 1.0105) | 1.0052 (21 rounds) | **1.0044** | 1.0097 | 1.0001 | 0.39% |
| lnk | 1.0016 (15 rounds) | 1.0037 (15 rounds) | 1.0024 (15 rounds) | 1.0040 (17 rounds) | 1.0028 (15 rounds) | 1.0016 (15 rounds) | 1.0085 | 1.0017 (15 rounds) | **1.0033** | 1.0085 | 1.0014 | 0.67% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p1056 | 1.0118 | 1.0006 | 1.19% |
| radbin at p3168 | 1.0097 | 1.0009 | 0.63% |

**Over the 1% gate**: the slowest placement reads 1.0118.
evidence result speed buster-opt sqlite3 within 1.0055
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0053
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0041
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 over 1.0118
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0091
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0049
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0097
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0085
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `7ea5acc44a26b14f7474ae27ca917bbec3783b86` with the tree `46d4eccc2d6e9d69ee8efe3b15157b26193f9d90`, head `6970ebb63c7adb4e7deeac420a2c89bc92537cbf` with the tree `c8cbcf4207329c341ee8f2e9853537f0cfae91ce`. The manifest `953a6f2f032fad38` has the hashes of what was compared.
evidence base 7ea5acc44a26b14f7474ae27ca917bbec3783b86 46d4eccc2d6e9d69ee8efe3b15157b26193f9d90
evidence head 6970ebb63c7adb4e7deeac420a2c89bc92537cbf c8cbcf4207329c341ee8f2e9853537f0cfae91ce
evidence program base buster-opt+0 fe7d154a178d7812
evidence program base buster-opt+1056 bf375f964016d39b
evidence program base buster-opt+1584 2299c5949ccd9fd0
evidence program base buster-opt+2112 94386e3946cb253e
evidence program base buster-opt+2640 43d4429e36cbb580
evidence program base buster-opt+3168 8f322ab03c120792
evidence program base buster-opt+3696 b44f2a7deeb644f5
evidence program base buster-opt+528 ca0633090925142f
evidence program head buster-opt+0 0e1bb4764fac8b12
evidence program head buster-opt+1056 5bd3b09c1a5d7b44
evidence program head buster-opt+1584 15b60179fe0e79b1
evidence program head buster-opt+2112 e468bf856267c3e0
evidence program head buster-opt+2640 4281b2c81140dc8a
evidence program head buster-opt+3168 f8fcbc580d51f664
evidence program head buster-opt+3696 dd0a1b519210a21d
evidence program head buster-opt+528 e78774771ddfe64e
evidence end

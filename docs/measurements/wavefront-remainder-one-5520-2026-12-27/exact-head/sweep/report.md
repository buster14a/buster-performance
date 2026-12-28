`buster-opt -O2`, head `64bedf7b9` over its base `703deb72c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7125a261fbb1da3a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9985 (15 rounds) | 0.9981 (13 rounds) | 0.9993 (15 rounds) | 1.0019 (15 rounds) | 0.9990 (15 rounds) | 0.9993 (13 rounds) | 0.9974 (15 rounds) | 1.0013 (15 rounds) | **0.9993** | 1.0019 | 0.9995 | 0.72% |
| shell | 0.9991 (17 rounds) | 0.9984 (15 rounds) | 0.9972 (17 rounds) | 1.0022 (15 rounds) | 0.9998 (15 rounds) | 0.9997 (15 rounds) | 0.9989 (15 rounds) | 0.9977 (15 rounds) | **0.9991** | 1.0022 | 1.0000 | 0.78% |
| lua33 | 0.9984 (15 rounds) | 0.9976 (15 rounds) | 0.9993 (17 rounds) | 1.0011 (15 rounds) | 1.0041 (15 rounds) | 1.0001 (15 rounds) | 0.9987 (15 rounds) | 0.9990 (15 rounds) | **0.9998** | 1.0041 | 0.9997 | 0.77% |
| musl1336 | 0.9986 (19 rounds) | 0.9994 (17 rounds) | 1.0020 (17 rounds) | 1.0011 (15 rounds) | 1.0012 (17 rounds) | 0.9982 (17 rounds) | 0.9986 (17 rounds) | 1.0010 (17 rounds) | **1.0000** | 1.0020 | 1.0001 | 0.88% |
| ctest220 | 0.9990 (17 rounds) | 1.0003 (17 rounds) | 0.9987 (17 rounds) | 1.0014 (19 rounds) | 1.0015 (19 rounds) | 0.9975 (17 rounds) | 0.9988 (19 rounds) | 1.0075 | **1.0006** | 1.0075 | 1.0012 | 0.96% |
| raddbg | 0.9979 (15 rounds) | 1.0005 (15 rounds) | 0.9991 (15 rounds) | 0.9988 (15 rounds) | 1.0010 (17 rounds) | 0.9968 (17 rounds) | 0.9978 (15 rounds) | 1.0010 (17 rounds) | **0.9991** | 1.0010 | 0.9997 | 0.45% |
| radbin | 1.0008 (15 rounds) | 1.0005 (23 rounds) | 1.0006 (19 rounds) | 1.0004 (17 rounds) | 1.0019 (15 rounds) | 1.0009 (15 rounds) | 0.9998 (15 rounds) | 0.9937 (15 rounds) | **0.9998** | 1.0019 | 1.0000 | 0.61% |
| lnk | 1.0004 (15 rounds) | 0.9995 (17 rounds) | 0.9992 (17 rounds) | 0.9972 (21 rounds) | 1.0014 (15 rounds) | 0.9999 (17 rounds) | 1.0003 (15 rounds) | 0.9978 (15 rounds) | **0.9995** | 1.0014 | 1.0007 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0075.
evidence result speed buster-opt sqlite3 within 1.0019
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0022
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0041
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0020
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0075
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0010
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0019
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0014
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `703deb72c2ab403a902c382efd7ca4311764371c` with the tree `b98d102ad1cef04d5934240ad3f4c5b8fb0e51da`, head `64bedf7b947008d5beee6ff3f0258ef955496ad4` with the tree `c0859393ea9e7e28c541fbf66ca58dea1c6d2021`. The manifest `7125a261fbb1da3a` has the hashes of what was compared.
evidence base 703deb72c2ab403a902c382efd7ca4311764371c b98d102ad1cef04d5934240ad3f4c5b8fb0e51da
evidence head 64bedf7b947008d5beee6ff3f0258ef955496ad4 c0859393ea9e7e28c541fbf66ca58dea1c6d2021
evidence program base buster-opt+0 e5f377f13fbaf52e
evidence program base buster-opt+1056 0247c47b66c40f46
evidence program base buster-opt+1584 83f5baea84d58967
evidence program base buster-opt+2112 51321dea8388f940
evidence program base buster-opt+2640 edf9c47dc85abac3
evidence program base buster-opt+3168 c727372fb08fdbf5
evidence program base buster-opt+3696 0c3c6957d68b6dda
evidence program base buster-opt+528 3434111a5ea2c948
evidence program head buster-opt+0 0ec78a371d3a12af
evidence program head buster-opt+1056 0a0f376c369b00ed
evidence program head buster-opt+1584 2c69655f06d41fd2
evidence program head buster-opt+2112 e35b0c925711192e
evidence program head buster-opt+2640 885bf1f6cc612ce4
evidence program head buster-opt+3168 b920c0e8b3926c2d
evidence program head buster-opt+3696 5caa31369651ab73
evidence program head buster-opt+528 178e157ce7b916fe
evidence end

`buster-opt -O2`, head `f226b1e70` over its base `703deb72c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `42b53d3f25fa3588`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 (17 rounds) | 0.9992 (15 rounds) | 1.0025 (15 rounds) | 1.0030 (15 rounds) | 1.0017 (15 rounds) | 0.9981 (15 rounds) | 1.0016 (15 rounds) | 0.9984 (15 rounds) | **1.0005** | 1.0030 | 1.0015 | 1.19% |
| shell | 0.9998 (19 rounds) | 0.9988 (19 rounds) | 1.0028 (17 rounds) | 1.0014 (17 rounds) | 1.0033 (17 rounds) | 0.9980 (15 rounds) | 1.0010 (15 rounds) | 1.0018 (15 rounds) | **1.0009** | 1.0033 | 1.0005 | 0.69% |
| lua33 | 1.0013 (17 rounds) | 1.0013 (17 rounds) | 1.0022 (15 rounds) | 1.0017 (13 rounds) | 1.0029 (15 rounds) | 0.9998 (15 rounds) | 1.0015 (15 rounds) | 0.9984 (15 rounds) | **1.0011** | 1.0029 | 1.0002 | 0.49% |
| musl1336 | 1.0031 (17 rounds) | 0.9945 (17 rounds) | 0.9992 (17 rounds) | 1.0016 (17 rounds) | 1.0027 (17 rounds) | 1.0010 (15 rounds) | 1.0011 (17 rounds) | 1.0000 (17 rounds) | **1.0004** | 1.0031 | 1.0011 | 1.36% |
| ctest220 | 0.9995 (19 rounds) | 0.9995 (21 rounds) | 0.9988 (17 rounds) | 1.0020 (17 rounds) | 0.9980 (17 rounds) | 1.0009 (17 rounds) | 0.9972 (17 rounds) | 1.0048 (19 rounds) | **1.0001** | 1.0048 | 1.0007 | 1.08% |
| raddbg | 1.0006 (15 rounds) | 1.0000 (17 rounds) | 0.9995 (15 rounds) | 0.9995 (19 rounds) | 1.0045 (17 rounds) | 0.9987 (17 rounds) | 0.9988 (17 rounds) | 1.0001 (17 rounds) | **1.0002** | 1.0045 | 0.9999 | 0.67% |
| radbin | 1.0008 (17 rounds) | 1.0017 (19 rounds) | 0.9981 (15 rounds) | 1.0011 (15 rounds) | 1.0044 | 1.0019 (15 rounds) | 0.9978 (15 rounds) | 1.0043 (19 rounds) | **1.0013** | 1.0044 | 0.9993 | 0.62% |
| lnk | 1.0013 (15 rounds) | 0.9998 (17 rounds) | 0.9987 (15 rounds) | 1.0021 (15 rounds) | 1.0046 (15 rounds) | 0.9997 (13 rounds) | 0.9996 (15 rounds) | 1.0018 (15 rounds) | **1.0009** | 1.0046 | 0.9999 | 0.35% |

Within the 1% gate: the slowest placement reads 1.0048.
evidence result speed buster-opt sqlite3 within 1.0030
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0033
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0029
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0031
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0048
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0045
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0044
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0046
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `703deb72c2ab403a902c382efd7ca4311764371c` with the tree `b98d102ad1cef04d5934240ad3f4c5b8fb0e51da`, head `f226b1e70b75f429ded5d321640ea4f3afa18061` with the tree `379e449404d202ccea1fba7f6d9c02f27a2250a0`. The manifest `42b53d3f25fa3588` has the hashes of what was compared.
evidence base 703deb72c2ab403a902c382efd7ca4311764371c b98d102ad1cef04d5934240ad3f4c5b8fb0e51da
evidence head f226b1e70b75f429ded5d321640ea4f3afa18061 379e449404d202ccea1fba7f6d9c02f27a2250a0
evidence program base buster-opt+0 e5f377f13fbaf52e
evidence program base buster-opt+1056 0247c47b66c40f46
evidence program base buster-opt+1584 83f5baea84d58967
evidence program base buster-opt+2112 51321dea8388f940
evidence program base buster-opt+2640 edf9c47dc85abac3
evidence program base buster-opt+3168 c727372fb08fdbf5
evidence program base buster-opt+3696 0c3c6957d68b6dda
evidence program base buster-opt+528 3434111a5ea2c948
evidence program head buster-opt+0 a85c4f828b7294fe
evidence program head buster-opt+1056 0e5c38b009e6fb54
evidence program head buster-opt+1584 c446f0803f4fff1e
evidence program head buster-opt+2112 ee9d7e0aafc40562
evidence program head buster-opt+2640 02ad9cca214de2fb
evidence program head buster-opt+3168 f4cf208be1fda238
evidence program head buster-opt+3696 bb048ab7b231905d
evidence program head buster-opt+528 9fcbb19021e0f533
evidence end

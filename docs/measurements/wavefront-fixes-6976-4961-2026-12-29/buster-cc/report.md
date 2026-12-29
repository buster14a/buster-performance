`buster-cc`, head `41cd6fc2f` over its base `e0ea14e56` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d2b67233db61d35f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9939 (15 rounds) | 1.0007 (15 rounds) | 0.9995 (17 rounds) | 1.0000 (17 rounds) | 1.0058 (21 rounds) | 0.9990 (17 rounds) | 0.9977 (17 rounds) | 1.0013 (15 rounds) | **0.9997** | 1.0058 | 1.0001 | 2.65% |
| shell | 1.0049 (21 rounds) | 1.0010 (19 rounds) | 1.0002 (19 rounds) | 0.9972 (17 rounds) | 0.9986 (17 rounds) | 0.9978 (19 rounds) | 0.9980 (17 rounds) | 1.0006 (17 rounds) | **0.9998** | 1.0049 | 0.9996 | 1.07% |
| lua33 | 1.0034 (17 rounds) | 0.9977 (17 rounds) | 1.0033 (17 rounds) | 1.0009 (17 rounds) | 1.0025 (17 rounds) | 1.0015 (17 rounds) | 1.0004 (15 rounds) | 1.0035 (19 rounds) | **1.0017** | 1.0035 | 0.9999 | 0.73% |
| musl1336 | 1.0015 (17 rounds) | 0.9972 (17 rounds) | 1.0034 (19 rounds) | 0.9994 (17 rounds) | 0.9996 (19 rounds) | 0.9999 (17 rounds) | 1.0022 (19 rounds) | 1.0063 (21 rounds) | **1.0012** | 1.0063 | 1.0018 | 0.67% |
| ctest220 | 1.0000 (17 rounds) | 0.9971 (19 rounds) | 0.9974 (17 rounds) | 1.0011 (19 rounds) | 0.9979 (19 rounds) | 0.9997 (19 rounds) | 0.9953 (19 rounds) | 1.0036 (19 rounds) | **0.9990** | 1.0036 | 1.0045 | 1.10% |

Within the 1% gate: the slowest placement reads 1.0063.
evidence result speed buster-cc sqlite3 within 1.0058
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0049
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0035
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0063
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0036
evidence input ctest220 0b1828ccf6750458

Compared: base `e0ea14e56801a059f111fd971956f3f043db1573` with the tree `c0725915a907ef9adc96ece117f74fa3424960b9`, head `41cd6fc2fd00d76da51ae21e4735444627bededd` with the tree `24e2a1c5bef679af3421555293799f7ee412ad83`. The manifest `d2b67233db61d35f` has the hashes of what was compared.
evidence base e0ea14e56801a059f111fd971956f3f043db1573 c0725915a907ef9adc96ece117f74fa3424960b9
evidence head 41cd6fc2fd00d76da51ae21e4735444627bededd 24e2a1c5bef679af3421555293799f7ee412ad83
evidence program base buster-cc+0 ced6a04cb2198747
evidence program base buster-cc+1056 2c644702c3484d9b
evidence program base buster-cc+1584 9f6c57daa3e22f84
evidence program base buster-cc+2112 e31f285b1d9256b0
evidence program base buster-cc+2640 be9dd624800b7025
evidence program base buster-cc+3168 54576ef962e3502b
evidence program base buster-cc+3696 2c888bcf59378b72
evidence program base buster-cc+528 cf6935b7db86252c
evidence program head buster-cc+0 5ea7c6eefc3bf463
evidence program head buster-cc+1056 c3df1c318029c083
evidence program head buster-cc+1584 1d96e6238fe4dfef
evidence program head buster-cc+2112 d21417ffab6d0ba6
evidence program head buster-cc+2640 1159f0fdd681314a
evidence program head buster-cc+3168 e823a1d6b21451a2
evidence program head buster-cc+3696 6a0daa042cf37712
evidence program head buster-cc+528 f899ef6920adb969
evidence end

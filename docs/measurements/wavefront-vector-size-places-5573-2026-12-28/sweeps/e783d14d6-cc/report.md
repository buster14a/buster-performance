`buster-cc`, head `e783d14d6` over its base `9f68e5fcd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `248d0545a76b5075`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0002 (19 rounds) | 1.0015 (17 rounds) | 0.9971 (19 rounds) | 0.9995 (19 rounds) | 0.9997 (17 rounds) | 1.0025 (19 rounds) | 1.0024 (17 rounds) | 0.9979 (19 rounds) | **1.0001** | 1.0025 | 1.0024 | 1.68% |
| shell | 1.0006 (19 rounds) | 1.0032 (19 rounds) | 1.0007 (21 rounds) | 1.0007 (19 rounds) | 0.9995 (19 rounds) | 1.0022 (17 rounds) | 0.9995 (19 rounds) | 0.9990 (17 rounds) | **1.0007** | 1.0032 | 1.0027 | 1.03% |
| lua33 | 0.9967 (17 rounds) | 1.0034 (19 rounds) | 0.9991 (19 rounds) | 1.0004 (19 rounds) | 0.9968 (17 rounds) | 1.0007 (17 rounds) | 1.0129 (first 1.0165) | 1.0032 (17 rounds) | **1.0016** | 1.0129 | 1.0020 | 0.65% |
| musl1336 | 0.9974 (19 rounds) | 1.0062 (23 rounds) | 1.0001 (19 rounds) | 1.0034 (21 rounds) | 1.0045 (23 rounds) | 0.9996 (21 rounds) | 1.0076 (first 1.0120) | 1.0039 (21 rounds) | **1.0028** | 1.0076 | 1.0018 | 1.05% |
| ctest220 | 1.0046 (21 rounds) | 1.0042 (23 rounds) | 1.0025 (21 rounds) | 0.9980 (19 rounds) | 0.9997 (19 rounds) | 1.0001 (19 rounds) | 1.0048 (19 rounds) | 1.0019 (19 rounds) | **1.0020** | 1.0048 | 1.0073 | 1.31% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p3168 | 1.0129 | 1.0005 | 0.20% |
| musl1336 at p3168 | 1.0076 | 1.0016 | 0.48% |

**Over the 1% gate**: the slowest placement reads 1.0129.
evidence result speed buster-cc sqlite3 within 1.0025
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0032
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0129
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0076
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0048
evidence input ctest220 0b1828ccf6750458

Compared: base `9f68e5fcdeff7c15c27aca71ddc12e37cec4c854` with the tree `a2e0a19ba6a9e8dff733d88b8827107545072b05`, head `e783d14d6ecbcc3f3918427a22c7531d0e00de88` with the tree `15b612ecf6da3dcfc3a78432a306db945cc79c9d`. The manifest `248d0545a76b5075` has the hashes of what was compared.
evidence base 9f68e5fcdeff7c15c27aca71ddc12e37cec4c854 a2e0a19ba6a9e8dff733d88b8827107545072b05
evidence head e783d14d6ecbcc3f3918427a22c7531d0e00de88 15b612ecf6da3dcfc3a78432a306db945cc79c9d
evidence program base buster-cc+0 9e86b38ad2759298
evidence program base buster-cc+1056 912042fb38e33016
evidence program base buster-cc+1584 06709392793bf5ba
evidence program base buster-cc+2112 a2048b73cfdb4e05
evidence program base buster-cc+2640 042429f813cac859
evidence program base buster-cc+3168 2b2d33056bd8d555
evidence program base buster-cc+3696 14f2de9892fa9fea
evidence program base buster-cc+528 783f7849374d433f
evidence program head buster-cc+0 9b258ea44dcd9a83
evidence program head buster-cc+1056 c0d670174e8b945f
evidence program head buster-cc+1584 65b611591f8f2676
evidence program head buster-cc+2112 693bb3865697f9ae
evidence program head buster-cc+2640 716b94b297e71c9b
evidence program head buster-cc+3168 51b050dddda90a40
evidence program head buster-cc+3696 0b0f16b4a73e40b0
evidence program head buster-cc+528 cdb8863b1745040a
evidence end

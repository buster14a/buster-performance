`buster-cc`, head `050e9117b` over its base `98cde024a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2dd410f44bd4c6ae`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0033 (17 rounds) | 1.0040 (19 rounds) | 1.0036 (19 rounds) | 1.0052 (21 rounds) | 1.0044 (19 rounds) | 1.0030 (17 rounds) | 1.0021 (17 rounds) | 1.0034 (19 rounds) | **1.0036** | 1.0052 | 0.9995 | 1.71% |
| shell | 1.0066 (21 rounds) | 1.0022 (15 rounds) | 1.0050 (21 rounds) | 1.0033 (15 rounds) | 1.0078 | 1.0061 (19 rounds) | 1.0026 (17 rounds) | 1.0052 (21 rounds) | **1.0049** | 1.0078 | 1.0043 | 0.95% |
| lua33 | 1.0000 (15 rounds) | 1.0013 (15 rounds) | 1.0042 (17 rounds) | 1.0016 (15 rounds) | 1.0044 (19 rounds) | 1.0057 (21 rounds) | 1.0096 | 1.0041 (17 rounds) | **1.0039** | 1.0096 | 1.0012 | 0.94% |
| musl1336 | 1.0024 (15 rounds) | 1.0073 | 1.0041 (first 1.0111) | 1.0050 (19 rounds) | 1.0057 (21 rounds) | 0.9999 (15 rounds) | 1.0077 | 1.0039 (15 rounds) | **1.0045** | 1.0077 | 0.9998 | 0.64% |
| ctest220 | 1.0021 (19 rounds) | 1.0025 (19 rounds) | 1.0007 (19 rounds) | 1.0006 (19 rounds) | 1.0021 (19 rounds) | 1.0000 (21 rounds) | 1.0048 (23 rounds) | 1.0019 (19 rounds) | **1.0018** | 1.0048 | 1.0091 | 1.54% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p1056 | 1.0041 | 1.0052 | 1.13% |

Within the 1% gate: the slowest placement reads 1.0096.
evidence result speed buster-cc sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0078
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0096
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0077
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0048
evidence input ctest220 0b1828ccf6750458

Compared: base `98cde024a89ee319d89537cbf228a6869e1f7ff1` with the tree `91ce32e4ec7dbb668f881a8994aaf85789560884`, head `050e9117b9cfe11fd044aa13e3459f9e8c08a0a6` with the tree `030c3f735af42de8855f889c37c5599ec794623b`. The manifest `2dd410f44bd4c6ae` has the hashes of what was compared.
evidence base 98cde024a89ee319d89537cbf228a6869e1f7ff1 91ce32e4ec7dbb668f881a8994aaf85789560884
evidence head 050e9117b9cfe11fd044aa13e3459f9e8c08a0a6 030c3f735af42de8855f889c37c5599ec794623b
evidence program base buster-cc+0 9033b2fc0288d5b0
evidence program base buster-cc+1056 e47de3546b3c1581
evidence program base buster-cc+1584 eb4e1b886f19f390
evidence program base buster-cc+2112 148ddb658772f3a8
evidence program base buster-cc+2640 838836404cfc0db0
evidence program base buster-cc+3168 9be19dc275c9fa0c
evidence program base buster-cc+3696 aee8594709aa932d
evidence program base buster-cc+528 8691bd43e61189d9
evidence program head buster-cc+0 fa593b8cb2be8383
evidence program head buster-cc+1056 110f4e49a038f406
evidence program head buster-cc+1584 79638177a1be3c2a
evidence program head buster-cc+2112 b3af9034fad3d1d1
evidence program head buster-cc+2640 1478f05706748b09
evidence program head buster-cc+3168 378cc8ffbc581aa1
evidence program head buster-cc+3696 e2032e9ce11d7551
evidence program head buster-cc+528 d56554617111b3ec
evidence end

`buster-cc`, head `214e4f725` over its base `0800396d6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9c9b7e2bd19251cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0051 (19 rounds) | 1.0041 (19 rounds) | 0.9998 (15 rounds) | 1.0057 (19 rounds) | 1.0031 (17 rounds) | 1.0011 (15 rounds) | 1.0004 (15 rounds) | 1.0083 | **1.0034** | 1.0083 | 1.0004 | 0.87% |
| shell | 1.0044 (17 rounds) | 1.0012 (15 rounds) | 1.0016 (17 rounds) | 1.0026 (17 rounds) | 1.0060 (21 rounds) | 0.9989 (17 rounds) | 0.9988 (19 rounds) | 1.0004 (17 rounds) | **1.0017** | 1.0060 | 1.0030 | 1.09% |
| lua33 | 0.9962 (15 rounds) | 1.0028 (15 rounds) | 0.9979 (15 rounds) | 1.0021 (15 rounds) | 1.0006 (17 rounds) | 0.9956 (15 rounds) | 0.9996 (17 rounds) | 0.9977 (15 rounds) | **0.9991** | 1.0028 | 1.0001 | 0.88% |
| musl1336 | 0.9963 (15 rounds) | 0.9988 (15 rounds) | 0.9991 (17 rounds) | 1.0010 (15 rounds) | 1.0002 (17 rounds) | 0.9979 (17 rounds) | 0.9947 (17 rounds) | 0.9983 (15 rounds) | **0.9983** | 1.0010 | 1.0001 | 0.62% |
| ctest220 | 1.0012 (19 rounds) | 1.0051 (21 rounds) | 1.0024 (21 rounds) | 1.0013 (19 rounds) | 0.9948 (19 rounds) | 1.0028 (19 rounds) | 1.0002 (17 rounds) | 0.9979 (21 rounds) | **1.0007** | 1.0051 | 1.0029 | 1.74% |
| raddbg | 0.9982 (15 rounds) | 1.0038 (15 rounds) | 1.0021 (13 rounds) | 0.9992 (15 rounds) | 1.0031 (15 rounds) | 0.9983 (15 rounds) | 1.0013 (15 rounds) | 1.0032 (17 rounds) | **1.0012** | 1.0038 | 0.9999 | 0.49% |
| radbin | 1.0014 (21 rounds) | 1.0026 (19 rounds) | 1.0035 (17 rounds) | 1.0020 (17 rounds) | 1.0051 (19 rounds) | 0.9974 (17 rounds) | 1.0017 (17 rounds) | 1.0051 (21 rounds) | **1.0024** | 1.0051 | 1.0007 | 0.74% |
| lnk | 1.0038 (17 rounds) | 1.0016 (15 rounds) | 1.0082 | 1.0037 (19 rounds) | 1.0074 | 1.0022 (15 rounds) | 1.0037 (15 rounds) | 1.0070 | **1.0047** | 1.0082 | 0.9999 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0083.
evidence result speed buster-cc sqlite3 within 1.0083
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0060
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0028
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0010
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0051
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0038
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0051
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0082
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `0800396d67240272638ae0c0e5b7d95c96e309ba` with the tree `1690addbc3cdfdb2425fc83a9c40d19c5f002141`, head `214e4f725e7b9532b7b05caefb4d1026b072fa18` with the tree `77b60d2ad0a4ebdde958faeaea4124be5e0c0c55`. The manifest `9c9b7e2bd19251cc` has the hashes of what was compared.
evidence base 0800396d67240272638ae0c0e5b7d95c96e309ba 1690addbc3cdfdb2425fc83a9c40d19c5f002141
evidence head 214e4f725e7b9532b7b05caefb4d1026b072fa18 77b60d2ad0a4ebdde958faeaea4124be5e0c0c55
evidence program base buster-cc+0 366338d9574394a5
evidence program base buster-cc+1056 87396447d7a80339
evidence program base buster-cc+1584 f87b7ef943b28d87
evidence program base buster-cc+2112 a5c8743d4e787a59
evidence program base buster-cc+2640 8ce7cf1c686589ad
evidence program base buster-cc+3168 d28182f1bc6c9560
evidence program base buster-cc+3696 490e2731efd3c760
evidence program base buster-cc+528 6f5092ed304ac5a6
evidence program head buster-cc+0 e289dc3405516685
evidence program head buster-cc+1056 37035a98c60d22ac
evidence program head buster-cc+1584 70d021cd45f36bba
evidence program head buster-cc+2112 da2686f5479ee1ac
evidence program head buster-cc+2640 62552ff8edefc586
evidence program head buster-cc+3168 8108ca2466ed846b
evidence program head buster-cc+3696 e9b3cde91f0e70a8
evidence program head buster-cc+528 0c5badb698ec48cc
evidence end

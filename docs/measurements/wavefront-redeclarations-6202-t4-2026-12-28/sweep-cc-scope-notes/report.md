`buster-cc`, head `f82b11f3b` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `75aa22b63fb6b909`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9935 (17 rounds) | 1.0052 (21 rounds) | 1.0006 (17 rounds) | 1.0005 (15 rounds) | 0.9976 (17 rounds) | 1.0005 (17 rounds) | 0.9989 (17 rounds) | 0.9999 (17 rounds) | **0.9996** | 1.0052 | 1.0010 | 0.96% |
| shell | 0.9983 (17 rounds) | 1.0005 (17 rounds) | 0.9977 (15 rounds) | 1.0001 (17 rounds) | 0.9997 (15 rounds) | 1.0042 (17 rounds) | 1.0015 (17 rounds) | 1.0004 (17 rounds) | **1.0003** | 1.0042 | 1.0032 | 0.98% |
| lua33 | 1.0028 (17 rounds) | 1.0020 (17 rounds) | 1.0039 (17 rounds) | 1.0045 (17 rounds) | 0.9981 (15 rounds) | 1.0017 (15 rounds) | 1.0057 (19 rounds) | 0.9989 (15 rounds) | **1.0022** | 1.0057 | 1.0018 | 0.82% |
| musl1336 | 0.9979 (15 rounds) | 0.9982 (15 rounds) | 1.0006 (15 rounds) | 1.0037 (17 rounds) | 0.9967 (15 rounds) | 1.0038 (15 rounds) | 1.0018 (15 rounds) | 0.9994 (15 rounds) | **1.0003** | 1.0038 | 1.0006 | 0.67% |
| ctest220 | 0.9997 (19 rounds) | 1.0028 (19 rounds) | 1.0005 (17 rounds) | 0.9971 (17 rounds) | 0.9972 (17 rounds) | 1.0015 (17 rounds) | 1.0009 (17 rounds) | 0.9972 (17 rounds) | **0.9996** | 1.0028 | 1.0100 | 1.80% |
| raddbg | 0.9996 (15 rounds) | 1.0021 (15 rounds) | 1.0015 (15 rounds) | 1.0026 (15 rounds) | 1.0041 (15 rounds) | 1.0015 (15 rounds) | 0.9996 (15 rounds) | 1.0010 (15 rounds) | **1.0015** | 1.0041 | 1.0010 | 0.68% |
| radbin | 0.9993 (15 rounds) | 1.0021 (15 rounds) | 1.0008 (15 rounds) | 0.9990 (15 rounds) | 1.0022 (17 rounds) | 1.0027 (15 rounds) | 1.0025 (15 rounds) | 1.0033 (15 rounds) | **1.0015** | 1.0033 | 0.9999 | 0.57% |
| lnk | 0.9930 (15 rounds) | 1.0006 (15 rounds) | 1.0005 (17 rounds) | 0.9994 (17 rounds) | 1.0007 (15 rounds) | 1.0032 (15 rounds) | 0.9965 (15 rounds) | 1.0017 (17 rounds) | **0.9994** | 1.0032 | 0.9984 | 1.06% |

Within the 1% gate: the slowest placement reads 1.0057.
evidence result speed buster-cc sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0042
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0057
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0038
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0028
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0041
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0033
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0032
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `f82b11f3b152f214b823536800fee3c3b1013b32` with the tree `e250cb1b7a24abf8ac422a9715081d59ecc3fefb`. The manifest `75aa22b63fb6b909` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head f82b11f3b152f214b823536800fee3c3b1013b32 e250cb1b7a24abf8ac422a9715081d59ecc3fefb
evidence program base buster-cc+0 65706d7cceda1d9e
evidence program base buster-cc+1056 bbe2bf31b3b8af1b
evidence program base buster-cc+1584 ffb3aa6780d892d5
evidence program base buster-cc+2112 565a3923da91f0ed
evidence program base buster-cc+2640 75baa18714140b1d
evidence program base buster-cc+3168 d74256efc3f755aa
evidence program base buster-cc+3696 e929403945ba12c4
evidence program base buster-cc+528 94b37d3c27ae41ba
evidence program head buster-cc+0 e233cb11dc7e29e7
evidence program head buster-cc+1056 fe35901ce036e521
evidence program head buster-cc+1584 6fd2a8bcf10ed1ca
evidence program head buster-cc+2112 9643126c765db960
evidence program head buster-cc+2640 fe59940c8318fa39
evidence program head buster-cc+3168 f105d96b1e654a90
evidence program head buster-cc+3696 4185cd5dbb8b4121
evidence program head buster-cc+528 79afc0b5efd6e32c
evidence end

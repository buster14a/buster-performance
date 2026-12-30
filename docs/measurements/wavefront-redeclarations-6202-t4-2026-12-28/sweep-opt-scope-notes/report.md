`buster-opt -O2`, head `f82b11f3b` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a42cf728c30727ad`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0015 (15 rounds) | 0.9994 (15 rounds) | 0.9997 (15 rounds) | 0.9992 (19 rounds) | 0.9984 (15 rounds) | 0.9999 (15 rounds) | 1.0022 (15 rounds) | 1.0007 (15 rounds) | **1.0001** | 1.0022 | 1.0001 | 0.90% |
| shell | 0.9992 (17 rounds) | 0.9921 (15 rounds) | 1.0028 (15 rounds) | 0.9981 (19 rounds) | 1.0032 (15 rounds) | 0.9980 (15 rounds) | 1.0047 (19 rounds) | 1.0039 (17 rounds) | **1.0002** | 1.0047 | 1.0006 | 1.82% |
| lua33 | 1.0013 (15 rounds) | 0.9943 (15 rounds) | 1.0014 (15 rounds) | 0.9993 (17 rounds) | 1.0014 (15 rounds) | 0.9981 (15 rounds) | 1.0040 (15 rounds) | 1.0006 (15 rounds) | **1.0001** | 1.0040 | 0.9995 | 0.80% |
| musl1336 | 0.9944 (17 rounds) | 0.9905 (17 rounds) | 1.0055 (19 rounds) | 0.9996 (17 rounds) | 0.9985 (17 rounds) | 0.9965 (15 rounds) | 0.9968 (15 rounds) | 1.0004 (15 rounds) | **0.9978** | 1.0055 | 0.9993 | 1.23% |
| ctest220 | 1.0009 (17 rounds) | 0.9929 (17 rounds) | 1.0025 (17 rounds) | 1.0003 (19 rounds) | 0.9991 (19 rounds) | 0.9951 (19 rounds) | 1.0044 (19 rounds) | 0.9974 (17 rounds) | **0.9991** | 1.0044 | 1.0019 | 1.01% |
| raddbg | 1.0011 (15 rounds) | 1.0018 (13 rounds) | 1.0029 (19 rounds) | 0.9974 (15 rounds) | 1.0006 (13 rounds) | 1.0035 (15 rounds) | 1.0023 (19 rounds) | 1.0030 (19 rounds) | **1.0016** | 1.0035 | 1.0006 | 0.80% |
| radbin | 0.9972 (17 rounds) | 0.9956 (15 rounds) | 0.9993 (19 rounds) | 0.9960 (17 rounds) | 0.9997 (17 rounds) | 0.9978 (17 rounds) | 0.9991 (15 rounds) | 0.9941 (17 rounds) | **0.9974** | 0.9997 | 0.9999 | 0.63% |
| lnk | 0.9995 (15 rounds) | 0.9966 (15 rounds) | 0.9991 (19 rounds) | 0.9989 (15 rounds) | 1.0025 (15 rounds) | 0.9988 (13 rounds) | 0.9994 (15 rounds) | 0.9994 (15 rounds) | **0.9993** | 1.0025 | 1.0010 | 0.70% |

Within the 1% gate: the slowest placement reads 1.0055.
evidence result speed buster-opt sqlite3 within 1.0022
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0047
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0040
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0055
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0044
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0035
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 0.9997
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0025
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `f82b11f3b152f214b823536800fee3c3b1013b32` with the tree `e250cb1b7a24abf8ac422a9715081d59ecc3fefb`. The manifest `a42cf728c30727ad` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head f82b11f3b152f214b823536800fee3c3b1013b32 e250cb1b7a24abf8ac422a9715081d59ecc3fefb
evidence program base buster-opt+0 57e6bd3a2a8f66fd
evidence program base buster-opt+1056 7459cdf51eaed55d
evidence program base buster-opt+1584 a6666e28239c6639
evidence program base buster-opt+2112 9db615b8ebf99715
evidence program base buster-opt+2640 d46bd122785be58e
evidence program base buster-opt+3168 692ca96154551289
evidence program base buster-opt+3696 f7d617271e64a73c
evidence program base buster-opt+528 4349a859079f682e
evidence program head buster-opt+0 2e132cb28f6a804c
evidence program head buster-opt+1056 b1ae77b4c39e71c9
evidence program head buster-opt+1584 dea88a107a8edb6f
evidence program head buster-opt+2112 8f9e34e30efd04c6
evidence program head buster-opt+2640 7eaf010215b60eb7
evidence program head buster-opt+3168 bc82ba60edd84a3b
evidence program head buster-opt+3696 cb6efff956935206
evidence program head buster-opt+528 ec8518ba268cd572
evidence end

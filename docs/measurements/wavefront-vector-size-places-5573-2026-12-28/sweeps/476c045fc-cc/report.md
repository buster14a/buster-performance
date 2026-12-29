`buster-cc`, head `476c045fc` over its base `3204fc704` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8de56507a710ff83`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9968 (17 rounds) | 1.0001 (17 rounds) | 1.0005 (15 rounds) | 1.0006 (15 rounds) | 0.9984 (17 rounds) | 1.0017 (17 rounds) | 1.0085 | 0.9963 (17 rounds) | **1.0004** | 1.0085 | 1.0004 | 1.82% |
| shell | 1.0010 (19 rounds) | 0.9989 (17 rounds) | 1.0002 (19 rounds) | 1.0014 (17 rounds) | 1.0003 (19 rounds) | 0.9991 (17 rounds) | 1.0008 (17 rounds) | 1.0000 (17 rounds) | **1.0002** | 1.0014 | 1.0010 | 0.58% |
| lua33 | 1.0029 (17 rounds) | 0.9997 (15 rounds) | 1.0023 (15 rounds) | 0.9994 (17 rounds) | 0.9968 (17 rounds) | 0.9984 (15 rounds) | 1.0025 (15 rounds) | 0.9989 (17 rounds) | **1.0001** | 1.0029 | 1.0002 | 0.89% |
| musl1336 | 1.0047 (23 rounds) | 0.9939 (17 rounds) | 0.9996 (17 rounds) | 0.9997 (15 rounds) | 0.9978 (17 rounds) | 1.0014 (17 rounds) | 0.9980 (19 rounds) | 0.9994 (15 rounds) | **0.9993** | 1.0047 | 0.9999 | 1.71% |
| ctest220 | 0.9995 (19 rounds) | 0.9985 (17 rounds) | 0.9988 (17 rounds) | 0.9966 (17 rounds) | 0.9999 (19 rounds) | 0.9987 (23 rounds) | 0.9990 (17 rounds) | 0.9960 (19 rounds) | **0.9984** | 0.9999 | 1.0038 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0085.
evidence result speed buster-cc sqlite3 within 1.0085
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0014
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0029
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0047
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9999
evidence input ctest220 0b1828ccf6750458

Compared: base `3204fc704949d3aaa0a97cb3308b725bf3982b03` with the tree `d45449c519d7ca03d6be34e901143c5157c9ea55`, head `476c045fc3bd1ef8954677469193719718cef206` with the tree `d1d30c48b40b263e21f64e8c3381999c8938fdf0`. The manifest `8de56507a710ff83` has the hashes of what was compared.
evidence base 3204fc704949d3aaa0a97cb3308b725bf3982b03 d45449c519d7ca03d6be34e901143c5157c9ea55
evidence head 476c045fc3bd1ef8954677469193719718cef206 d1d30c48b40b263e21f64e8c3381999c8938fdf0
evidence program base buster-cc+0 61216c5b440206d4
evidence program base buster-cc+1056 3a0627162c260408
evidence program base buster-cc+1584 ff83b147af843325
evidence program base buster-cc+2112 7052e27d5260070e
evidence program base buster-cc+2640 4ff080db8ff69ef3
evidence program base buster-cc+3168 2940a00a9cb4e61a
evidence program base buster-cc+3696 d1c2abb048b38a04
evidence program base buster-cc+528 eea0f655d5c0c123
evidence program head buster-cc+0 451790f253340164
evidence program head buster-cc+1056 5d9a226cfee0c186
evidence program head buster-cc+1584 b1684ed8d0e02140
evidence program head buster-cc+2112 707aa043502d050a
evidence program head buster-cc+2640 2a42cb04c32c1609
evidence program head buster-cc+3168 75c006a5e9604245
evidence program head buster-cc+3696 5622957650357d5e
evidence program head buster-cc+528 ea3698ccadc94cf0
evidence end

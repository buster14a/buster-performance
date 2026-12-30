`buster-cc`, head `82724c2a9` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bffcf6188fbb2d84`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0056 (21 rounds) | 1.0037 (17 rounds) | 0.9983 (17 rounds) | 0.9974 (17 rounds) | 1.0006 (17 rounds) | 1.0018 (17 rounds) | 0.9967 (17 rounds) | 0.9939 (17 rounds) | **0.9998** | 1.0056 | 0.9999 | 2.11% |
| shell | 1.0017 (17 rounds) | 1.0016 (17 rounds) | 1.0002 (15 rounds) | 1.0006 (17 rounds) | 1.0014 (17 rounds) | 1.0025 (17 rounds) | 0.9947 (17 rounds) | 0.9984 (17 rounds) | **1.0001** | 1.0025 | 1.0025 | 1.23% |
| lua33 | 1.0005 (15 rounds) | 0.9976 (15 rounds) | 0.9994 (15 rounds) | 1.0065 (23 rounds) | 1.0007 (15 rounds) | 1.0019 (15 rounds) | 0.9969 (15 rounds) | 0.9983 (15 rounds) | **1.0002** | 1.0065 | 1.0014 | 0.62% |
| musl1336 | 1.0026 (15 rounds) | 0.9960 (15 rounds) | 1.0000 (15 rounds) | 0.9990 (15 rounds) | 1.0008 (15 rounds) | 0.9967 (15 rounds) | 1.0012 (17 rounds) | 0.9992 (15 rounds) | **0.9995** | 1.0026 | 1.0000 | 1.02% |
| ctest220 | 0.9997 (17 rounds) | 0.9993 (17 rounds) | 1.0011 (17 rounds) | 0.9982 (17 rounds) | 1.0021 (17 rounds) | 0.9981 (19 rounds) | 1.0004 (19 rounds) | 1.0008 (17 rounds) | **1.0000** | 1.0021 | 1.0074 | 1.44% |
| raddbg | 1.0001 (15 rounds) | 0.9979 (15 rounds) | 0.9979 (13 rounds) | 1.0019 (13 rounds) | 0.9965 (15 rounds) | 1.0006 (15 rounds) | 1.0000 (15 rounds) | 1.0005 (13 rounds) | **0.9994** | 1.0019 | 0.9999 | 1.30% |
| radbin | 0.9997 (15 rounds) | 0.9990 (15 rounds) | 1.0002 (15 rounds) | 1.0008 (17 rounds) | 1.0001 (17 rounds) | 1.0014 (15 rounds) | 0.9995 (15 rounds) | 1.0012 (17 rounds) | **1.0002** | 1.0014 | 0.9990 | 0.54% |
| lnk | 0.9982 (15 rounds) | 1.0012 (15 rounds) | 1.0001 (15 rounds) | 0.9996 (15 rounds) | 0.9982 (15 rounds) | 1.0013 (15 rounds) | 0.9985 (15 rounds) | 1.0004 (15 rounds) | **0.9997** | 1.0013 | 1.0000 | 0.82% |

Within the 1% gate: the slowest placement reads 1.0065.
evidence result speed buster-cc sqlite3 within 1.0056
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0025
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0065
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0026
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0021
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0019
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0014
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0013
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `82724c2a9959d97ac94555dfcbce5bd6f2abdc39` with the tree `cfc40d00c1196ae712a836a1bbcdee0dd994d439`. The manifest `bffcf6188fbb2d84` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 82724c2a9959d97ac94555dfcbce5bd6f2abdc39 cfc40d00c1196ae712a836a1bbcdee0dd994d439
evidence program base buster-cc+0 65706d7cceda1d9e
evidence program base buster-cc+1056 bbe2bf31b3b8af1b
evidence program base buster-cc+1584 ffb3aa6780d892d5
evidence program base buster-cc+2112 565a3923da91f0ed
evidence program base buster-cc+2640 75baa18714140b1d
evidence program base buster-cc+3168 d74256efc3f755aa
evidence program base buster-cc+3696 e929403945ba12c4
evidence program base buster-cc+528 94b37d3c27ae41ba
evidence program head buster-cc+0 9ef3c0be3c879cd3
evidence program head buster-cc+1056 838b7e8dd541af69
evidence program head buster-cc+1584 fe08c2b92db4d635
evidence program head buster-cc+2112 e3d70addd0cea40c
evidence program head buster-cc+2640 45bef39feb8a8bb4
evidence program head buster-cc+3168 0f8b07b1690dcb89
evidence program head buster-cc+3696 b6cc885999f8be41
evidence program head buster-cc+528 0291ac5448ed1b8d
evidence end

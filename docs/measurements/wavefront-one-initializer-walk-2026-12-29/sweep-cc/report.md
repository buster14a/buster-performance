`buster-cc`, head `f9f7673da` over its base `533335c94` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `db72d88b27819488`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (19 rounds) | 1.0041 (19 rounds) | 0.9995 (19 rounds) | 1.0030 (17 rounds) | 1.0036 (17 rounds) | 1.0010 (15 rounds) | 1.0029 (15 rounds) | 0.9946 (15 rounds) | **1.0012** | 1.0041 | 1.0015 | 1.75% |
| shell | 1.0038 (19 rounds) | 1.0050 (21 rounds) | 0.9992 (17 rounds) | 1.0064 (21 rounds) | 1.0047 (19 rounds) | 1.0040 (17 rounds) | 0.9998 (17 rounds) | 1.0040 (19 rounds) | **1.0034** | 1.0064 | 1.0016 | 1.25% |
| lua33 | 1.0029 (17 rounds) | 1.0068 (23 rounds) | 0.9916 (17 rounds) | 1.0029 (17 rounds) | 0.9991 (17 rounds) | 1.0021 (17 rounds) | 0.9975 (17 rounds) | 0.9924 (17 rounds) | **0.9994** | 1.0068 | 1.0016 | 0.91% |
| musl1336 | 1.0043 (21 rounds) | 1.0078 | 0.9980 (17 rounds) | 1.0007 (19 rounds) | 1.0065 | 1.0014 (17 rounds) | 0.9981 (15 rounds) | 0.9983 (17 rounds) | **1.0019** | 1.0078 | 1.0011 | 0.69% |
| ctest220 | 1.0071 | 1.0029 (19 rounds) | 0.9939 (19 rounds) | 1.0030 (21 rounds) | 1.0002 (19 rounds) | 1.0048 | 0.9976 (19 rounds) | 1.0033 (19 rounds) | **1.0016** | 1.0071 | 1.0056 | 1.08% |
| raddbg | 1.0061 (23 rounds) | 1.0037 (19 rounds) | 1.0039 (17 rounds) | 1.0086 | 1.0064 (21 rounds) | 1.0055 (19 rounds) | 1.0064 (21 rounds) | 1.0046 (23 rounds) | **1.0056** | 1.0086 | 0.9996 | 0.48% |
| lnk | 1.0005 (19 rounds) | 1.0004 (19 rounds) | 1.0015 (17 rounds) | 0.9982 (21 rounds) | 0.9983 (15 rounds) | 0.9979 (15 rounds) | 1.0034 (15 rounds) | 1.0022 (17 rounds) | **1.0003** | 1.0034 | 1.0011 | 0.59% |

Within the 1% gate: the slowest placement reads 1.0086.
evidence result speed buster-cc sqlite3 within 1.0041
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0064
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0068
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0078
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0071
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0086
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc lnk within 1.0034
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `533335c94d269cc582e6cfe1a832c3bf43098853` with the tree `e0caf49d33a3711e15976a049d5390221b90d13b`, head `f9f7673da4869c36595e99429310063bd79193ac` with the tree `24eaf256c9593879fe11eac9275cfab629bcbedb`. The manifest `db72d88b27819488` has the hashes of what was compared.
evidence base 533335c94d269cc582e6cfe1a832c3bf43098853 e0caf49d33a3711e15976a049d5390221b90d13b
evidence head f9f7673da4869c36595e99429310063bd79193ac 24eaf256c9593879fe11eac9275cfab629bcbedb
evidence program base buster-cc+0 be3169ee56ffddf7
evidence program base buster-cc+1056 9010ccfd8daa3320
evidence program base buster-cc+1584 67b672055fe58860
evidence program base buster-cc+2112 4f6e000eed6f0e33
evidence program base buster-cc+2640 acc0480d3974f2ed
evidence program base buster-cc+3168 9ef37ab1039782e6
evidence program base buster-cc+3696 d4462e1eb6732f35
evidence program base buster-cc+528 43f0cb4f0ba89ab5
evidence program head buster-cc+0 ab5fb409547004d2
evidence program head buster-cc+1056 3b3f2c37e1e0fce0
evidence program head buster-cc+1584 97eac14ed313980c
evidence program head buster-cc+2112 8d702b123ed8fc6b
evidence program head buster-cc+2640 57c50d131429cdc6
evidence program head buster-cc+3168 736b713006412d97
evidence program head buster-cc+3696 7485cd9fd1b6c1e8
evidence program head buster-cc+528 54c8266dd76e7d8d
evidence end

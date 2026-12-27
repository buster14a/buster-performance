`buster-cc`, head `8d8f423dd` over its base `afae25a2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `956821c763bd90e3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 (15 rounds) | 1.0011 (15 rounds) | 1.0007 (15 rounds) | 0.9863 (17 rounds) | 0.9987 (15 rounds) | 1.0000 (15 rounds) | 1.0016 (15 rounds) | 0.9981 (15 rounds) | **0.9986** | 1.0023 | 1.0026 | 5.72% |
| shell | 0.9993 (15 rounds) | 1.0041 (17 rounds) | 0.9991 (17 rounds) | 1.0028 (17 rounds) | 1.0020 (17 rounds) | 1.0048 (17 rounds) | 0.9981 (17 rounds) | 1.0034 (17 rounds) | **1.0017** | 1.0048 | 1.0031 | 0.73% |
| lua33 | 0.9945 (15 rounds) | 0.9923 (17 rounds) | 0.9975 (15 rounds) | 1.0002 (15 rounds) | 0.9927 (15 rounds) | 1.0003 (15 rounds) | 1.0014 (15 rounds) | 0.9962 (17 rounds) | **0.9969** | 1.0014 | 1.0002 | 0.66% |
| musl1336 | 0.9989 (15 rounds) | 0.9980 (15 rounds) | 1.0045 (15 rounds) | 0.9997 (17 rounds) | 0.9969 (15 rounds) | 0.9969 (15 rounds) | 0.9963 (15 rounds) | 1.0004 (15 rounds) | **0.9990** | 1.0045 | 1.0013 | 0.91% |
| ctest220 | 1.0022 (23 rounds) | 0.9916 (21 rounds) | 1.0040 (17 rounds) | 1.0012 (17 rounds) | 0.9895 | 1.0024 (21 rounds) | 1.0007 (17 rounds) | 0.9923 (21 rounds) | **0.9980** | 1.0040 | 0.9985 | 1.69% |
| raddbg | 0.9973 (15 rounds) | 0.9971 (15 rounds) | 0.9964 (15 rounds) | 0.9970 (15 rounds) | 0.9982 (15 rounds) | 0.9945 (15 rounds) | 0.9936 (15 rounds) | 0.9972 (15 rounds) | **0.9964** | 0.9982 | 1.0007 | 1.03% |
| radbin | 0.9981 (21 rounds) | 0.9939 (21 rounds) | 0.9958 (21 rounds) | 0.9938 (21 rounds) | 0.9948 (23 rounds) | 0.9960 (21 rounds) | 0.9981 (23 rounds) | 0.9970 (21 rounds) | **0.9959** | 0.9981 | 0.9993 | 0.80% |
| lnk | 1.0039 (21 rounds) | 0.9978 (21 rounds) | 0.9988 (21 rounds) | 1.0015 (19 rounds) | 1.0045 (21 rounds) | 1.0014 (19 rounds) | 0.9996 (21 rounds) | 1.0018 (19 rounds) | **1.0012** | 1.0045 | 0.9986 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0048.
evidence result speed buster-cc sqlite3 within 1.0023
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0048
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0014
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0045
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0040
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 0.9982
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 0.9981
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0045
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `afae25a2cfdcaa8aee6354ef988c7c01085ee021` with the tree `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`, head `8d8f423dd0e92c02635dc1860999a27b465b412f` with the tree `ad929a6338dda2636bdf9610fac0f1253d6ba88c`. The manifest `956821c763bd90e3` has the hashes of what was compared.
evidence base afae25a2cfdcaa8aee6354ef988c7c01085ee021 eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0
evidence head 8d8f423dd0e92c02635dc1860999a27b465b412f ad929a6338dda2636bdf9610fac0f1253d6ba88c
evidence program base buster-cc+0 5530158caae6a694
evidence program base buster-cc+1056 ef2fb2b486f93094
evidence program base buster-cc+1584 7067ee3cfb699375
evidence program base buster-cc+2112 b5197505364d33c3
evidence program base buster-cc+2640 4c1a44a839915dfa
evidence program base buster-cc+3168 def0cc76cbc62f84
evidence program base buster-cc+3696 ad241cee38e949f7
evidence program base buster-cc+528 9b7644869eaca433
evidence program head buster-cc+0 ef39d53281037f9d
evidence program head buster-cc+1056 a8f85733c2f1d09c
evidence program head buster-cc+1584 e41b6cd8b26c4402
evidence program head buster-cc+2112 9ee772c5cd3636c7
evidence program head buster-cc+2640 fe9ca34a1553a917
evidence program head buster-cc+3168 2955027d765310da
evidence program head buster-cc+3696 c27d2a21004cb47b
evidence program head buster-cc+528 4ac55976c9f26d9c
evidence end

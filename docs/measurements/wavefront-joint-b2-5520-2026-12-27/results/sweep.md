`buster-opt -O2`, head `516d643ea` over its base `e03e5b4b8` on the Ryzen 7 9700X (`wf_bench --sweep`, `9533c4e05429b75c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.1371 (first 1.1363) | 1.1287 (first 1.1292) | 1.1396 (first 1.1386) | 1.1376 (first 1.1396) | 1.1365 (first 1.1383) | 1.1320 (first 1.1305) | 1.1387 (first 1.1396) | 1.1342 (first 1.1319) | **1.1356** | 1.1396 | 1.0002 | 0.68% |
| shell | 1.1030 (first 1.1004) | 1.0959 (first 1.0954) | 1.1003 (first 1.1026) | 1.1005 (first 1.1035) | 1.0993 (first 1.0996) | 1.1001 (first 1.0980) | 1.1040 (first 1.1035) | 1.0962 (first 1.0945) | **1.0999** | 1.1040 | 0.9995 | 0.87% |
| lua33 | 1.0210 (first 1.0241) | 1.0166 (first 1.0184) | 1.0216 (first 1.0231) | 1.0263 (first 1.0219) | 1.0182 (first 1.0201) | 1.0192 (first 1.0188) | 1.0229 (first 1.0246) | 1.0168 (first 1.0169) | **1.0203** | 1.0263 | 1.0000 | 0.51% |
| musl1336 | 1.0203 (first 1.0188) | 1.0192 (first 1.0217) | 1.0227 (first 1.0187) | 1.0241 (first 1.0256) | 1.0171 (first 1.0181) | 1.0220 (first 1.0179) | 1.0170 (first 1.0194) | 1.0135 (first 1.0156) | **1.0195** | 1.0241 | 1.0043 | 1.26% |
| ctest220 | 1.0053 (21 rounds) | 1.0039 (19 rounds) | 1.0042 (first 1.0133) | 1.0063 (23 rounds) | 1.0049 (19 rounds) | 1.0073 (first 1.0125) | 1.0098 | 1.0055 (23 rounds) | **1.0059** | 1.0098 | 1.0009 | 0.80% |
| raddbg | 1.1527 (first 1.1534) | 1.1541 (first 1.1566) | 1.1537 (first 1.1548) | 1.1526 (first 1.1527) | 1.1538 (first 1.1510) | 1.1527 (first 1.1506) | 1.1509 (first 1.1534) | 1.1424 (first 1.1468) | **1.1516** | 1.1541 | 1.0003 | 1.08% |
| radbin | 1.1161 (first 1.1160) | 1.1190 (first 1.1227) | 1.1146 (first 1.1152) | 1.1101 (first 1.1139) | 1.1144 (first 1.1157) | 1.1179 (first 1.1161) | 1.1150 (first 1.1128) | 1.1084 (first 1.1099) | **1.1144** | 1.1190 | 0.9992 | 0.89% |
| lnk | 1.1447 (first 1.1443) | 1.1409 (first 1.1410) | 1.1450 (first 1.1449) | 1.1394 (first 1.1412) | 1.1487 (first 1.1439) | 1.1389 (first 1.1400) | 1.1430 (first 1.1406) | 1.1356 (first 1.1330) | **1.1420** | 1.1487 | 0.9997 | 0.51% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p0 | 1.1371 | 0.9993 | 0.68% |
| sqlite3 at p528 | 1.1287 | 0.9974 | 1.59% |
| sqlite3 at p1056 | 1.1396 | 0.9977 | 0.81% |
| sqlite3 at p1584 | 1.1376 | 1.0021 | 1.20% |
| sqlite3 at p2112 | 1.1365 | 1.0034 | 0.68% |
| sqlite3 at p2640 | 1.1320 | 0.9994 | 0.41% |
| sqlite3 at p3168 | 1.1387 | 0.9991 | 0.45% |
| sqlite3 at p3696 | 1.1342 | 1.0015 | 0.58% |
| shell at p0 | 1.1030 | 1.0017 | 0.46% |
| shell at p528 | 1.0959 | 1.0016 | 0.47% |
| shell at p1056 | 1.1003 | 0.9979 | 1.19% |
| shell at p1584 | 1.1005 | 1.0021 | 0.58% |
| shell at p2112 | 1.0993 | 1.0019 | 0.64% |
| shell at p2640 | 1.1001 | 1.0005 | 0.27% |
| shell at p3168 | 1.1040 | 1.0009 | 0.54% |
| shell at p3696 | 1.0962 | 1.0006 | 1.06% |
| lua33 at p0 | 1.0210 | 1.0004 | 0.25% |
| lua33 at p528 | 1.0166 | 0.9996 | 0.33% |
| lua33 at p1056 | 1.0216 | 0.9999 | 0.64% |
| lua33 at p1584 | 1.0263 | 1.0010 | 0.39% |
| lua33 at p2112 | 1.0182 | 0.9966 | 1.76% |
| lua33 at p2640 | 1.0192 | 1.0003 | 0.36% |
| lua33 at p3168 | 1.0229 | 1.0002 | 0.57% |
| lua33 at p3696 | 1.0168 | 1.0030 | 0.89% |
| musl1336 at p0 | 1.0203 | 1.0025 | 1.38% |
| musl1336 at p528 | 1.0192 | 1.0016 | 1.04% |
| musl1336 at p1056 | 1.0227 | 1.0011 | 0.78% |
| musl1336 at p1584 | 1.0241 | 0.9939 | 1.88% |
| musl1336 at p2112 | 1.0171 | 1.0028 | 1.49% |
| musl1336 at p2640 | 1.0220 | 0.9983 | 0.92% |
| musl1336 at p3168 | 1.0170 | 1.0037 | 1.16% |
| musl1336 at p3696 | 1.0135 | 0.9942 | 1.12% |
| ctest220 at p1056 | 1.0042 | 0.9996 | 0.69% |
| ctest220 at p2640 | 1.0073 | 1.0014 | 0.63% |
| raddbg at p0 | 1.1527 | 0.9999 | 0.49% |
| raddbg at p528 | 1.1541 | 1.0000 | 0.25% |
| raddbg at p1056 | 1.1537 | 1.0007 | 0.67% |
| raddbg at p1584 | 1.1526 | 0.9997 | 0.23% |
| raddbg at p2112 | 1.1538 | 0.9990 | 0.55% |
| raddbg at p2640 | 1.1527 | 0.9997 | 0.26% |
| raddbg at p3168 | 1.1509 | 0.9983 | 0.50% |
| raddbg at p3696 | 1.1424 | 1.0001 | 0.91% |
| radbin at p0 | 1.1161 | 0.9968 | 0.90% |
| radbin at p528 | 1.1190 | 0.9997 | 0.19% |
| radbin at p1056 | 1.1146 | 1.0008 | 0.53% |
| radbin at p1584 | 1.1101 | 1.0013 | 0.58% |
| radbin at p2112 | 1.1144 | 0.9997 | 0.36% |
| radbin at p2640 | 1.1179 | 1.0000 | 0.63% |
| radbin at p3168 | 1.1150 | 1.0007 | 0.41% |
| radbin at p3696 | 1.1084 | 0.9986 | 0.36% |
| lnk at p0 | 1.1447 | 0.9998 | 0.35% |
| lnk at p528 | 1.1409 | 1.0013 | 0.22% |
| lnk at p1056 | 1.1450 | 1.0023 | 1.20% |
| lnk at p1584 | 1.1394 | 0.9932 | 1.09% |
| lnk at p2112 | 1.1487 | 0.9991 | 0.34% |
| lnk at p2640 | 1.1389 | 1.0035 | 0.61% |
| lnk at p3168 | 1.1430 | 0.9990 | 0.34% |
| lnk at p3696 | 1.1356 | 0.9998 | 0.22% |

**Over the 1% gate**: the slowest placement reads 1.1541.
evidence result speed buster-opt sqlite3 over 1.1396
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell over 1.1040
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 over 1.0263
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 over 1.0241
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0098
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg over 1.1541
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin over 1.1190
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk over 1.1487
evidence input lnk cbbd8ebb0ad9d42b

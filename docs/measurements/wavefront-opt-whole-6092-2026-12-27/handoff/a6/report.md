`buster-wf-opt -O2`, head `ae7520d5b` over its base `a4b60ac0f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `705cce00e0156d44`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 | 1.0005 | 1.0015 | 0.9996 | 1.0013 | 1.0002 | 0.9995 | 0.9997 | **1.0005** | 1.0015 | 1.0002 | 0.61% |
| shell | 0.9976 | 0.9981 | 1.0015 | 0.9972 | 0.9998 | 0.9974 | 0.9948 | 0.9989 | **0.9982** | 1.0015 | 1.0005 | 0.53% |
| lua33 | 1.0027 | 1.0021 | 1.0005 | 0.9997 | 1.0010 | 1.0003 | 0.9970 | 0.9994 | **1.0003** | 1.0027 | 1.0012 | 0.89% |
| musl1336 | 0.9982 | 0.9976 | 1.0081 | 1.0057 | 1.0035 | 0.9900 | 1.0004 | 1.0000 | **1.0004** | 1.0081 | 1.0032 | 4.82% |
| ctest220 | 0.9969 | 1.0017 | 1.0014 | 0.9990 | 1.0002 | 0.9945 | 1.0011 | 1.0010 | **0.9995** | 1.0017 | 1.0006 | 0.84% |
| raddbg | 1.0056 | 1.0042 | 1.0044 | 1.0044 | 1.0052 | 1.0050 | 1.0047 | 1.0040 | **1.0047** | 1.0056 | 0.9998 | 0.56% |
| radbin | 1.0029 | 1.0015 | 1.0031 | 1.0018 | 1.0030 | 1.0031 | 0.9984 | 1.0028 | **1.0021** | 1.0031 | 1.0008 | 1.21% |
| lnk | 1.0003 | 1.0016 | 1.0015 | 1.0020 | 1.0036 | 1.0044 | 1.0034 | 1.0007 | **1.0022** | 1.0044 | 0.9976 | 1.34% |

Within the 1% gate: the slowest placement reads 1.0081.
evidence result speed buster-wf-opt sqlite3 within 1.0015
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0015
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 1.0027
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 within 1.0081
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 within 1.0017
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0056
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0031
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0044
evidence input lnk cbbd8ebb0ad9d42b

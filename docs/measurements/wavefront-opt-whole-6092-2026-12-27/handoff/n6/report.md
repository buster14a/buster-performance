`buster-wf-opt -O2`, head `8bb2f530e` over its base `4f7314b1d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7d88b29c0891e0aa`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9992 | 0.9995 | 1.0001 | 0.9991 | 1.0010 | 0.9998 | 1.0013 | 1.0055 | **1.0007** | 1.0055 | 1.0010 | 1.07% |
| shell | 1.0018 | 0.9998 | 0.9998 | 1.0020 | 0.9994 | 0.9984 | 1.0037 | 1.0015 | **1.0008** | 1.0037 | 0.9986 | 1.08% |
| lua33 | 0.9992 | 1.0003 | 1.0038 | 0.9990 | 1.0025 | 0.9967 | 1.0000 | 1.0017 | **1.0004** | 1.0038 | 1.0011 | 0.54% |
| musl1336 | 1.0012 | 0.9998 | 0.9970 | 1.0015 | 1.0035 | 0.9984 | 0.9905 | 1.0019 | **0.9992** | 1.0035 | 1.0042 | 4.54% |
| ctest220 | 0.9973 | 0.9945 | 0.9962 | 0.9992 | 1.0019 | 1.0007 | 0.9968 | 0.9987 | **0.9982** | 1.0019 | 1.0021 | 1.98% |
| raddbg | 1.0038 | 1.0001 | 1.0009 | 1.0019 | 0.9997 | 1.0010 | 0.9986 | 0.9995 | **1.0007** | 1.0038 | 1.0004 | 0.65% |
| radbin | 0.9997 | 0.9993 | 1.0001 | 0.9995 | 1.0014 | 1.0026 | 1.0020 | 1.0000 | **1.0006** | 1.0026 | 0.9993 | 0.57% |
| lnk | 0.9996 | 0.9988 | 0.9986 | 1.0014 | 0.9996 | 0.9986 | 0.9992 | 0.9996 | **0.9994** | 1.0014 | 0.9990 | 0.78% |

Within the 1% gate: the slowest placement reads 1.0055.
evidence result speed buster-wf-opt sqlite3 within 1.0055
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0037
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 1.0038
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 within 1.0035
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 within 1.0019
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0038
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0026
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0014
evidence input lnk cbbd8ebb0ad9d42b

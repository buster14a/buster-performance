`buster-wf-opt -O2`, head `4d289ae59` over its base `a4b60ac0f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `117004be2cde6119`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0003 | 1.0025 | 1.0066 | 1.0015 | 1.0002 | 1.0002 | 0.9999 | 1.0004 | **1.0015** | 1.0066 | 1.0007 | 0.71% |
| shell | 1.0023 | 0.9980 | 1.0037 | 1.0021 | 1.0014 | 0.9983 | 0.9980 | 0.9998 | **1.0005** | 1.0037 | 0.9992 | 1.16% |
| lua33 | 1.0029 | 0.9991 | 1.0024 | 1.0070 | 0.9996 | 1.0026 | 0.9962 | 0.9937 | **1.0004** | 1.0070 | 1.0001 | 0.51% |
| musl1336 | 0.9996 | 1.0021 | 1.0038 | 0.9974 | 1.0055 (first 1.0130) | 1.0037 | 0.9970 | 1.0004 | **1.0012** | 1.0055 | 1.0043 | 1.58% |
| ctest220 | 0.9998 | 1.0028 | 1.0058 | 1.0151 (first 1.0153) | 1.0072 | 1.0152 (first 1.0207) | 1.0002 | 0.9839 | **1.0038** | 1.0152 | 1.0010 | 0.72% |
| raddbg | 1.0032 | 1.0008 | 1.0022 | 1.0023 | 1.0002 | 0.9996 | 0.9990 | 1.0004 | **1.0010** | 1.0032 | 0.9990 | 0.55% |
| radbin | 1.0010 | 1.0036 | 1.0006 | 1.0014 | 1.0015 | 1.0010 | 0.9992 | 0.9952 | **1.0004** | 1.0036 | 1.0004 | 0.52% |
| lnk | 1.0034 | 1.0014 | 1.0010 | 1.0057 | 0.9982 | 1.0009 | 1.0005 | 0.9992 | **1.0013** | 1.0057 | 1.0003 | 0.44% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p2112 | 1.0055 | 1.0007 | 0.69% |
| ctest220 at p1584 | 1.0151 | 1.0009 | 0.45% |
| ctest220 at p2640 | 1.0152 | 1.0028 | 0.97% |

**Over the 1% gate**: the slowest placement reads 1.0152.
evidence result speed buster-wf-opt sqlite3 within 1.0066
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0037
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 1.0070
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 within 1.0055
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 over 1.0152
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0032
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0036
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0057
evidence input lnk cbbd8ebb0ad9d42b

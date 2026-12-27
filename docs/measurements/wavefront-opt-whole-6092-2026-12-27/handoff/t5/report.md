`buster-wf-opt -O2`, head `88abff206` over its base `64f3782a4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b146280fecaf59b5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9981 | 1.0006 | 0.9994 | 1.0018 | 0.9977 | 1.0036 | 1.0017 | 1.0009 | **1.0005** | 1.0036 | 0.9992 | 0.88% |
| shell | 1.0033 | 0.9949 | 1.0017 | 0.9987 | 1.0010 | 1.0017 | 0.9993 | 1.0000 | **1.0001** | 1.0033 | 1.0006 | 1.74% |
| lua33 | 1.0026 | 0.9989 | 0.9987 | 0.9987 | 0.9996 | 1.0009 | 0.9995 | 0.9987 | **0.9997** | 1.0026 | 1.0002 | 0.66% |
| musl1336 | 1.0043 | 1.0017 | 1.0002 | 1.0004 | 0.9998 | 1.0010 | 0.9959 | 1.0000 | **1.0004** | 1.0043 | 0.9992 | 1.05% |
| ctest220 | 1.0014 | 1.0014 | 1.0030 | 0.9965 | 0.9989 | 1.0011 | 1.0002 | 0.9997 | **1.0003** | 1.0030 | 1.0026 | 1.79% |
| raddbg | 1.0006 | 0.9981 | 1.0009 | 0.9970 | 0.9996 | 0.9966 | 1.0004 | 0.9984 | **0.9989** | 1.0009 | 0.9994 | 0.57% |
| radbin | 1.0009 | 1.0005 | 0.9971 | 0.9994 | 0.9982 | 0.9998 | 1.0004 | 1.0018 | **0.9998** | 1.0018 | 0.9992 | 0.85% |
| lnk | 0.9975 | 0.9999 | 1.0001 | 0.9995 | 0.9988 | 0.9983 | 0.9985 | 0.9993 | **0.9990** | 1.0001 | 1.0005 | 1.07% |

Within the 1% gate: the slowest placement reads 1.0043.
evidence result speed buster-wf-opt sqlite3 within 1.0036
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0033
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 within 1.0026
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 within 1.0043
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 within 1.0030
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0009
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0018
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0001
evidence input lnk cbbd8ebb0ad9d42b

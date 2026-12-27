`buster-wf-opt -O2`, head `f199a682d` over its base `7b7c81d0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fb7c41f238e3442d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0084 | 1.0093 | 1.0063 | 1.0039 | 1.0097 | 1.0028 | 1.0076 | 1.0048 | **1.0066** | 1.0097 | 1.0005 | 0.52% |
| shell | 1.0074 | 1.0069 | 1.0078 | 1.0013 | 1.0061 | 1.0002 | 1.0079 | 1.0037 | **1.0052** | 1.0079 | 1.0001 | 0.71% |
| lua33 | 1.0108 (first 1.0100) | 1.0055 | 1.0015 | 1.0006 | 1.0032 | 1.0023 | 1.0068 | 1.0034 | **1.0043** | 1.0108 | 0.9998 | 0.85% |
| musl1336 | 1.0013 | 1.0049 | 1.0069 | 1.0052 | 1.0055 | 1.0036 | 1.0089 (first 1.0134) | 1.0128 (first 1.0104) | **1.0061** | 1.0128 | 1.0006 | 1.35% |
| ctest220 | 1.0237 (first 1.0268) | 1.0044 | 1.0009 | 1.0071 | 1.0057 | 1.0072 | 0.9957 | 1.0002 | **1.0056** | 1.0237 | 1.0012 | 1.55% |
| raddbg | 1.0059 | 1.0068 | 1.0042 | 1.0002 | 1.0073 | 1.0022 | 1.0063 | 1.0005 | **1.0042** | 1.0073 | 1.0004 | 0.53% |
| radbin | 1.0067 | 1.0059 | 1.0059 | 1.0024 | 1.0029 | 0.9994 | 1.0092 (first 1.0111) | 0.9983 | **1.0038** | 1.0092 | 0.9997 | 0.54% |
| lnk | 1.0080 | 1.0098 | 1.0074 | 1.0029 | 1.0064 | 1.0027 | 1.0081 (first 1.0101) | 1.0018 | **1.0059** | 1.0098 | 1.0006 | 0.53% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p0 | 1.0108 | 0.9992 | 0.43% |
| musl1336 at p3168 | 1.0089 | 1.0009 | 1.54% |
| musl1336 at p3696 | 1.0128 | 0.9960 | 0.83% |
| ctest220 at p0 | 1.0237 | 1.0024 | 0.57% |
| radbin at p3168 | 1.0092 | 1.0006 | 0.38% |
| lnk at p3168 | 1.0081 | 1.0004 | 0.54% |

**Over the 1% gate**: the slowest placement reads 1.0237.
evidence result speed buster-wf-opt sqlite3 within 1.0097
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-wf-opt shell within 1.0079
evidence input shell 3c93cce10b411fd2
evidence result speed buster-wf-opt lua33 over 1.0108
evidence input lua33 ae759aa057977678
evidence result speed buster-wf-opt musl1336 over 1.0128
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-wf-opt ctest220 over 1.0237
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-wf-opt raddbg within 1.0073
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-wf-opt radbin within 1.0092
evidence input radbin a214c91250be11b5
evidence result speed buster-wf-opt lnk within 1.0098
evidence input lnk cbbd8ebb0ad9d42b

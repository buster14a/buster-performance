`buster-opt -O2`, head `ac52e07e3` over its base `c9adeb9f2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f45e638863f99aa2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0080 (first 1.0101) | 1.0011 (15 rounds) | 0.9939 (15 rounds) | 1.0018 (15 rounds) | 0.9998 (15 rounds) | 0.9966 (15 rounds) | 1.0013 (15 rounds) | 0.9961 (15 rounds) | **0.9998** | 1.0080 | 0.9987 | 0.68% |
| shell | 1.0015 (15 rounds) | 1.0024 (15 rounds) | 0.9997 (15 rounds) | 1.0005 (15 rounds) | 1.0018 (15 rounds) | 0.9958 (15 rounds) | 0.9980 (15 rounds) | 1.0052 (17 rounds) | **1.0006** | 1.0052 | 1.0000 | 2.17% |
| lua33 | 1.0015 (15 rounds) | 1.0008 (15 rounds) | 0.9981 (15 rounds) | 1.0044 (15 rounds) | 1.0018 (15 rounds) | 0.9977 (15 rounds) | 1.0001 (15 rounds) | 0.9975 (15 rounds) | **1.0002** | 1.0044 | 1.0002 | 1.11% |
| musl1336 | 1.0084 (first 1.0109) | 0.9982 (21 rounds) | 0.9982 (17 rounds) | 1.0047 (19 rounds) | 1.0083 | 1.0033 (17 rounds) | 0.9992 (17 rounds) | 1.0035 (19 rounds) | **1.0030** | 1.0084 | 0.9995 | 1.00% |
| ctest220 | 1.0056 (21 rounds) | 1.0010 (17 rounds) | 1.0018 (17 rounds) | 1.0029 (17 rounds) | 0.9979 (15 rounds) | 0.9958 (17 rounds) | 0.9983 (17 rounds) | 1.0030 (17 rounds) | **1.0008** | 1.0056 | 1.0016 | 0.88% |
| raddbg | 1.0060 (21 rounds) | 0.9998 (15 rounds) | 1.0024 (15 rounds) | 1.0085 | 1.0022 (17 rounds) | 1.0042 (19 rounds) | 1.0029 (15 rounds) | 1.0035 (17 rounds) | **1.0037** | 1.0085 | 1.0000 | 0.60% |
| radbin | 1.0066 (23 rounds) | 1.0019 (15 rounds) | 1.0029 (15 rounds) | 1.0088 | 0.9959 (15 rounds) | 0.9964 (15 rounds) | 1.0033 (15 rounds) | 1.0060 (21 rounds) | **1.0027** | 1.0088 | 1.0010 | 0.39% |
| lnk | 1.0069 (21 rounds) | 0.9992 (15 rounds) | 1.0037 (15 rounds) | 1.0052 (17 rounds) | 0.9991 (15 rounds) | 0.9968 (13 rounds) | 0.9992 (15 rounds) | 1.0037 (15 rounds) | **1.0017** | 1.0069 | 1.0001 | 1.13% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p0 | 1.0080 | 0.9958 | 0.99% |
| musl1336 at p0 | 1.0084 | 0.9992 | 1.51% |

Within the 1% gate: the slowest placement reads 1.0088.
evidence result speed buster-opt sqlite3 within 1.0080
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0052
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0044
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0084
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0056
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0085
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0088
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0069
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `c9adeb9f2c1f3def845899feedc1a13e6240c6c9` with the tree `402506a04786e410a07c3542674b1b97892f545f`, head `ac52e07e3a4cff538533e79e7edf77ee4217f731` with the tree `9f3844b542658e6712a9702e11cccdbb8092f9b1`. The manifest `f45e638863f99aa2` has the hashes of what was compared.
evidence base c9adeb9f2c1f3def845899feedc1a13e6240c6c9 402506a04786e410a07c3542674b1b97892f545f
evidence head ac52e07e3a4cff538533e79e7edf77ee4217f731 9f3844b542658e6712a9702e11cccdbb8092f9b1
evidence program base buster-opt+0 6b318ba4ca8df93f
evidence program base buster-opt+1056 28b87ffbfac33347
evidence program base buster-opt+1584 01c7269b7bf66747
evidence program base buster-opt+2112 9e64fd354ec80169
evidence program base buster-opt+2640 f0a23fc0bd13866e
evidence program base buster-opt+3168 11770936dafad8f0
evidence program base buster-opt+3696 0796d202f348fd1c
evidence program base buster-opt+528 cb16b771084e01b7
evidence program head buster-opt+0 1ca6cad377a7aab8
evidence program head buster-opt+1056 2a7aa923f14fb5e5
evidence program head buster-opt+1584 96e3f2f4845ee9dc
evidence program head buster-opt+2112 c7467b9b4bf20ea0
evidence program head buster-opt+2640 20c2733ae435f113
evidence program head buster-opt+3168 df753f4eb80aca96
evidence program head buster-opt+3696 531a652b755d9bfc
evidence program head buster-opt+528 cbac1bf4c0d77ccb
evidence end

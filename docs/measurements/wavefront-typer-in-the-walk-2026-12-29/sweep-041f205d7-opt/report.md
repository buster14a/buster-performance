`buster-opt -O2`, head `041f205d7` over its base `ba2f255bd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9b7b5fab5c58010e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9997 (15 rounds) | 1.0009 (15 rounds) | 1.0076 | 0.9984 (21 rounds) | 0.9981 (15 rounds) | 1.0040 (23 rounds) | 0.9970 (17 rounds) | 0.9955 (15 rounds) | **1.0002** | 1.0076 | 1.0009 | 0.54% |
| shell | 1.0009 (15 rounds) | 1.0017 (15 rounds) | 1.0084 | 0.9998 (15 rounds) | 1.0003 (15 rounds) | 1.0066 (23 rounds) | 1.0014 (19 rounds) | 0.9981 (15 rounds) | **1.0022** | 1.0084 | 0.9998 | 0.56% |
| lua33 | 0.9998 (15 rounds) | 0.9978 (15 rounds) | 1.0032 (15 rounds) | 0.9959 (15 rounds) | 0.9976 (15 rounds) | 0.9996 (15 rounds) | 0.9984 (17 rounds) | 0.9978 (15 rounds) | **0.9988** | 1.0032 | 1.0002 | 0.36% |
| musl1336 | 0.9984 (15 rounds) | 0.9888 (17 rounds) | 1.0059 (23 rounds) | 0.9896 (17 rounds) | 0.9972 (17 rounds) | 0.9939 (19 rounds) | 0.9963 (17 rounds) | 0.9948 (17 rounds) | **0.9956** | 1.0059 | 0.9991 | 1.11% |
| ctest220 | 0.9917 (21 rounds) | 0.9952 (19 rounds) | 0.9952 (19 rounds) | 0.9934 (19 rounds) | 0.9958 (21 rounds) | 0.9963 (21 rounds) | 0.9984 (23 rounds) | 0.9930 (19 rounds) | **0.9949** | 0.9984 | 1.0002 | 0.83% |
| raddbg | 0.9974 (19 rounds) | 1.0060 (23 rounds) | 1.0066 (21 rounds) | 0.9937 (17 rounds) | 0.9958 (15 rounds) | 1.0069 (21 rounds) | 1.0053 (19 rounds) | 0.9935 (17 rounds) | **1.0007** | 1.0069 | 1.0006 | 0.73% |
| radbin | 1.0032 (17 rounds) | 1.0038 (15 rounds) | 1.0013 (21 rounds) | 0.9877 (17 rounds) | 0.9937 (15 rounds) | 1.0011 (23 rounds) | 0.9980 (21 rounds) | 0.9894 (19 rounds) | **0.9973** | 1.0038 | 1.0008 | 0.78% |
| lnk | 0.9986 (15 rounds) | 0.9963 (15 rounds) | 1.0023 (15 rounds) | 0.9874 (17 rounds) | 0.9917 (15 rounds) | 0.9983 (15 rounds) | 0.9952 (15 rounds) | 0.9876 (15 rounds) | **0.9947** | 1.0023 | 1.0003 | 0.46% |

Within the 1% gate: the slowest placement reads 1.0084.
evidence result speed buster-opt sqlite3 within 1.0076
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0084
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0032
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0059
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9984
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0069
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0038
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0023
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `ba2f255bda68bdbb861573f66a2c4362c4cd3e50` with the tree `9f97f392f2f493ebde93990efcda4a7fe96567db`, head `041f205d73889cb189cb009c11c4de1f5402ec5f` with the tree `f06ce4e5fc926baaff0ae8fc27c2f73008a1578c`. The manifest `9b7b5fab5c58010e` has the hashes of what was compared.
evidence base ba2f255bda68bdbb861573f66a2c4362c4cd3e50 9f97f392f2f493ebde93990efcda4a7fe96567db
evidence head 041f205d73889cb189cb009c11c4de1f5402ec5f f06ce4e5fc926baaff0ae8fc27c2f73008a1578c
evidence program base buster-opt+0 b1dd023e1fbf6082
evidence program base buster-opt+1056 249efdead8386471
evidence program base buster-opt+1584 dc5409ffa1369da9
evidence program base buster-opt+2112 d0f3dd308181131c
evidence program base buster-opt+2640 e3a8b1634de742cc
evidence program base buster-opt+3168 2c1fa0cf23ec1d5d
evidence program base buster-opt+3696 37d18e2d71402b17
evidence program base buster-opt+528 2996f9bc5034c111
evidence program head buster-opt+0 b619ce9536bb5d61
evidence program head buster-opt+1056 3484645458c3eec2
evidence program head buster-opt+1584 caaba1bbfeace496
evidence program head buster-opt+2112 6d3a27b20141e827
evidence program head buster-opt+2640 2c2ad5c5e3c76307
evidence program head buster-opt+3168 b31cd3fb7d1d2acf
evidence program head buster-opt+3696 b081e8594e709996
evidence program head buster-opt+528 03a0ded9516dd693
evidence end

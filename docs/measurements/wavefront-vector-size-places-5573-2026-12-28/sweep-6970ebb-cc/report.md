`buster-cc`, head `6970ebb63` over its base `7ea5acc44` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `788cc3b9bb48d449`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0005 (17 rounds) | 0.9994 (17 rounds) | 0.9910 (17 rounds) | 0.9945 (17 rounds) | 1.0024 (15 rounds) | 1.0007 (15 rounds) | 1.0005 (21 rounds) | 0.9986 (17 rounds) | **0.9985** | 1.0024 | 1.0006 | 1.23% |
| shell | 1.0041 (17 rounds) | 1.0030 (19 rounds) | 0.9983 (17 rounds) | 0.9943 (17 rounds) | 1.0011 (17 rounds) | 1.0032 (17 rounds) | 1.0009 (17 rounds) | 0.9983 (17 rounds) | **1.0004** | 1.0041 | 1.0019 | 0.71% |
| lua33 | 1.0037 (15 rounds) | 1.0152 (first 1.0151) | 0.9940 (15 rounds) | 0.9974 (17 rounds) | 1.0012 (15 rounds) | 1.0113 (first 1.0111) | 1.0064 (21 rounds) | 1.0008 (17 rounds) | **1.0038** | 1.0152 | 1.0017 | 1.58% |
| musl1336 | 1.0022 (21 rounds) | 1.0088 | 1.0059 (23 rounds) | 1.0003 (15 rounds) | 0.9985 (15 rounds) | 1.0019 (17 rounds) | 1.0068 (23 rounds) | 0.9977 (17 rounds) | **1.0028** | 1.0088 | 1.0005 | 0.81% |
| ctest220 | 1.0025 (23 rounds) | 1.0047 (23 rounds) | 1.0073 | 0.9904 (17 rounds) | 0.9884 (19 rounds) | 1.0093 | 0.9969 (19 rounds) | 1.0004 (21 rounds) | **1.0000** | 1.0093 | 1.0035 | 2.39% |
| raddbg | 1.0019 (19 rounds) | 1.0021 (19 rounds) | 0.9959 (17 rounds) | 0.9975 (15 rounds) | 1.0006 (15 rounds) | 1.0025 (19 rounds) | 1.0006 (15 rounds) | 1.0025 (15 rounds) | **1.0005** | 1.0025 | 1.0004 | 0.65% |
| radbin | 1.0026 (23 rounds) | 1.0007 (21 rounds) | 0.9944 (19 rounds) | 0.9963 (21 rounds) | 1.0045 (21 rounds) | 0.9996 (21 rounds) | 1.0025 (21 rounds) | 0.9986 (21 rounds) | **0.9999** | 1.0045 | 0.9994 | 0.78% |
| lnk | 1.0035 (21 rounds) | 1.0007 (19 rounds) | 0.9971 (19 rounds) | 0.9951 (21 rounds) | 1.0079 | 1.0003 (21 rounds) | 1.0048 (23 rounds) | 1.0042 (21 rounds) | **1.0017** | 1.0079 | 0.9978 | 0.82% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p528 | 1.0152 | 1.0003 | 0.43% |
| lua33 at p2640 | 1.0113 | 1.0012 | 0.27% |

**Over the 1% gate**: the slowest placement reads 1.0152.
evidence result speed buster-cc sqlite3 within 1.0024
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0041
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0152
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0088
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0093
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0025
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0045
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0079
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `7ea5acc44a26b14f7474ae27ca917bbec3783b86` with the tree `46d4eccc2d6e9d69ee8efe3b15157b26193f9d90`, head `6970ebb63c7adb4e7deeac420a2c89bc92537cbf` with the tree `c8cbcf4207329c341ee8f2e9853537f0cfae91ce`. The manifest `788cc3b9bb48d449` has the hashes of what was compared.
evidence base 7ea5acc44a26b14f7474ae27ca917bbec3783b86 46d4eccc2d6e9d69ee8efe3b15157b26193f9d90
evidence head 6970ebb63c7adb4e7deeac420a2c89bc92537cbf c8cbcf4207329c341ee8f2e9853537f0cfae91ce
evidence program base buster-cc+0 ba22b584b9b6039a
evidence program base buster-cc+1056 3e1da2e12d7fc45a
evidence program base buster-cc+1584 2daef2d415f89415
evidence program base buster-cc+2112 30d3c23d6246007b
evidence program base buster-cc+2640 0419227febdf9d03
evidence program base buster-cc+3168 67fa41ee4037df7e
evidence program base buster-cc+3696 b24375a3fd0a8a16
evidence program base buster-cc+528 6f60624cf1f2d93e
evidence program head buster-cc+0 36bf460de5519c67
evidence program head buster-cc+1056 a3536cc4c9612d88
evidence program head buster-cc+1584 7d4393f0204320ce
evidence program head buster-cc+2112 9f96f1e0f2a42de5
evidence program head buster-cc+2640 fc0dd86890ebb4f0
evidence program head buster-cc+3168 d3ba4153172bb752
evidence program head buster-cc+3696 1ab40b96f0c88984
evidence program head buster-cc+528 0fd40296039c3f63
evidence end

`buster-cc`, head `2c95542a5` over its base `1fc44f11d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5824f712c39889f6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0055 (23 rounds) | 1.0033 (19 rounds) | 0.9991 (21 rounds) | 1.0015 (17 rounds) | 1.0048 (19 rounds) | 1.0072 | 0.9997 (19 rounds) | 1.0025 (19 rounds) | **1.0029** | 1.0072 | 1.0000 | 0.76% |
| shell | 1.0094 | 1.0062 | 1.0016 (19 rounds) | 1.0008 (19 rounds) | 1.0057 (19 rounds) | 1.0083 (first 1.0110) | 1.0041 (19 rounds) | 1.0067 (23 rounds) | **1.0053** | 1.0094 | 1.0001 | 0.80% |
| lua33 | 1.0056 (21 rounds) | 1.0107 (first 1.0117) | 0.9982 (17 rounds) | 1.0025 (17 rounds) | 1.0023 (17 rounds) | 1.0167 (first 1.0126) | 1.0017 (17 rounds) | 1.0036 (19 rounds) | **1.0051** | 1.0167 | 1.0012 | 0.81% |
| musl1336 | 1.0072 | 1.0057 (21 rounds) | 1.0051 (19 rounds) | 0.9991 (19 rounds) | 1.0010 (15 rounds) | 1.0089 | 1.0083 | 0.9997 (19 rounds) | **1.0044** | 1.0089 | 0.9989 | 0.88% |
| ctest220 | 0.9968 (21 rounds) | 1.0056 (23 rounds) | 1.0045 (23 rounds) | 0.9975 (19 rounds) | 1.0086 | 1.0058 (first 1.0106) | 1.0050 (21 rounds) | 1.0032 (23 rounds) | **1.0034** | 1.0086 | 1.0064 | 1.88% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p2640 | 1.0083 | 1.0018 | 0.53% |
| lua33 at p528 | 1.0107 | 1.0021 | 0.51% |
| lua33 at p2640 | 1.0167 | 0.9994 | 0.53% |
| ctest220 at p2640 | 1.0058 | 1.0071 | 1.26% |

**Over the 1% gate**: the slowest placement reads 1.0167.
evidence result speed buster-cc sqlite3 within 1.0072
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0094
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0167
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0089
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0086
evidence input ctest220 0b1828ccf6750458

Compared: base `1fc44f11dd867409e3801f3e7290f31cc3a9ff7c` with the tree `ef1de7305548f5123af80713fd7830c70f6b0ed0`, head `2c95542a56d20dfd6f9d5f949a33b761a3a79099` with the tree `11331ccfc94c791e71c7ad86dc89eaafe11048ec`. The manifest `5824f712c39889f6` has the hashes of what was compared.
evidence base 1fc44f11dd867409e3801f3e7290f31cc3a9ff7c ef1de7305548f5123af80713fd7830c70f6b0ed0
evidence head 2c95542a56d20dfd6f9d5f949a33b761a3a79099 11331ccfc94c791e71c7ad86dc89eaafe11048ec
evidence program base buster-cc+0 ba22b584b9b6039a
evidence program base buster-cc+1056 3e1da2e12d7fc45a
evidence program base buster-cc+1584 2daef2d415f89415
evidence program base buster-cc+2112 30d3c23d6246007b
evidence program base buster-cc+2640 0419227febdf9d03
evidence program base buster-cc+3168 67fa41ee4037df7e
evidence program base buster-cc+3696 b24375a3fd0a8a16
evidence program base buster-cc+528 6f60624cf1f2d93e
evidence program head buster-cc+0 a82c9e9974a8d9db
evidence program head buster-cc+1056 dcf18431066699c1
evidence program head buster-cc+1584 5d44beaabe322a9d
evidence program head buster-cc+2112 6d24c3d8d8604045
evidence program head buster-cc+2640 cd367a0206bf4eb6
evidence program head buster-cc+3168 129e6345dcc3f1be
evidence program head buster-cc+3696 1f4a254d59364be4
evidence program head buster-cc+528 ee84289a9e046392
evidence end

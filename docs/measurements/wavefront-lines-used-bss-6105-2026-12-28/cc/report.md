`buster-cc`, head `53f57875b` over its base `bf6e5c289` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `da9c33e858195f23`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (15 rounds) | 1.0018 (15 rounds) | 0.9963 (17 rounds) | 1.0010 (17 rounds) | 1.0001 (15 rounds) | 1.0023 (15 rounds) | 0.9908 (15 rounds) | 1.0007 (15 rounds) | **0.9993** | 1.0023 | 1.0020 | 3.61% |
| shell | 1.0009 (17 rounds) | 0.9998 (17 rounds) | 1.0009 (17 rounds) | 0.9997 (17 rounds) | 1.0009 (17 rounds) | 1.0016 (17 rounds) | 0.9965 (17 rounds) | 1.0056 (19 rounds) | **1.0007** | 1.0056 | 1.0026 | 1.47% |
| lua33 | 0.9938 (15 rounds) | 0.9991 (15 rounds) | 0.9933 (17 rounds) | 1.0012 (19 rounds) | 1.0028 (17 rounds) | 0.9976 (15 rounds) | 0.9976 (15 rounds) | 0.9979 (15 rounds) | **0.9979** | 1.0028 | 1.0002 | 0.58% |
| musl1336 | 1.0005 (15 rounds) | 1.0010 (15 rounds) | 0.9962 (15 rounds) | 0.9982 (15 rounds) | 1.0008 (15 rounds) | 0.9957 (15 rounds) | 1.0017 (17 rounds) | 1.0011 (15 rounds) | **0.9994** | 1.0017 | 0.9992 | 0.52% |
| ctest220 | 0.9984 (23 rounds) | 0.9984 (19 rounds) | 0.9907 (17 rounds) | 1.0009 (15 rounds) | 1.0098 | 1.0050 (21 rounds) | 1.0013 (17 rounds) | 0.9998 (23 rounds) | **1.0005** | 1.0098 | 1.0090 | 2.74% |

Within the 1% gate: the slowest placement reads 1.0098.
evidence result speed buster-cc sqlite3 within 1.0023
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0056
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0028
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0017
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0098
evidence input ctest220 0b1828ccf6750458

Compared: base `bf6e5c28942cde1d602ffe3dda21598f42f82cbd` with the tree `1535b85feaefa3778197f1ab4caa46a50cfd263e`, head `53f57875b467d9d0b173a3996547a73f055b9939` with the tree `e96dabda3a8e77c64c263675204737a0dd330ea4`. The manifest `da9c33e858195f23` has the hashes of what was compared.
evidence base bf6e5c28942cde1d602ffe3dda21598f42f82cbd 1535b85feaefa3778197f1ab4caa46a50cfd263e
evidence head 53f57875b467d9d0b173a3996547a73f055b9939 e96dabda3a8e77c64c263675204737a0dd330ea4
evidence program base buster-cc+0 c50e73f72edb89c1
evidence program base buster-cc+1056 6e02c69a61784400
evidence program base buster-cc+1584 86c5f0f38810dee8
evidence program base buster-cc+2112 e61f98d199795771
evidence program base buster-cc+2640 45aba4889603477e
evidence program base buster-cc+3168 2e1f93837427b7f0
evidence program base buster-cc+3696 f4ca611ba194e455
evidence program base buster-cc+528 16fdd7665933303d
evidence program head buster-cc+0 338c879669b2fa0f
evidence program head buster-cc+1056 020bcd5a235cc5a0
evidence program head buster-cc+1584 d68cbd90fd2ad520
evidence program head buster-cc+2112 ee6ce675608c38a0
evidence program head buster-cc+2640 b7ab8af7584ebb97
evidence program head buster-cc+3168 787fc7d09a651e4f
evidence program head buster-cc+3696 770da0d9f46d5f20
evidence program head buster-cc+528 46e9ba9e80a34234
evidence end

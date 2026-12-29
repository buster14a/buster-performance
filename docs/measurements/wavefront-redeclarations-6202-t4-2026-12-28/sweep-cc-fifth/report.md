`buster-cc`, head `49be18325` over its base `e896d92e6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fcaf5e365fe6bde1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0064 (23 rounds) | 0.9976 (15 rounds) | 1.0042 (17 rounds) | 1.0102 (first 1.0101) | 1.0015 (17 rounds) | 1.0013 (17 rounds) | 0.9927 (15 rounds) | 1.0071 | **1.0026** | 1.0102 | 1.0026 | 3.44% |
| shell | 1.0011 (23 rounds) | 0.9968 (17 rounds) | 1.0036 (19 rounds) | 1.0065 | 1.0050 (21 rounds) | 1.0014 (19 rounds) | 1.0017 (17 rounds) | 1.0038 (17 rounds) | **1.0025** | 1.0065 | 1.0026 | 0.73% |
| lua33 | 1.0063 (23 rounds) | 0.9940 (15 rounds) | 1.0058 (21 rounds) | 1.0104 (first 1.0103) | 0.9994 (17 rounds) | 1.0050 (21 rounds) | 1.0076 | 1.0130 (first 1.0152) | **1.0052** | 1.0130 | 1.0012 | 0.80% |
| musl1336 | 1.0082 | 1.0038 (17 rounds) | 1.0120 (first 1.0152) | 1.0070 | 1.0035 (19 rounds) | 1.0084 | 1.0146 (first 1.0124) | 1.0104 (first 1.0119) | **1.0085** | 1.0146 | 1.0007 | 0.81% |
| ctest220 | 1.0050 (21 rounds) | 1.0004 (19 rounds) | 1.0033 (21 rounds) | 1.0029 (19 rounds) | 0.9940 (23 rounds) | 1.0045 (19 rounds) | 1.0058 | 1.0046 (19 rounds) | **1.0026** | 1.0058 | 1.0034 | 1.02% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1584 | 1.0102 | 0.9989 | 0.58% |
| lua33 at p1584 | 1.0104 | 0.9998 | 0.44% |
| lua33 at p3696 | 1.0130 | 0.9988 | 0.69% |
| musl1336 at p1056 | 1.0120 | 1.0008 | 0.44% |
| musl1336 at p3168 | 1.0146 | 1.0012 | 0.36% |
| musl1336 at p3696 | 1.0104 | 1.0009 | 0.49% |

**Over the 1% gate**: the slowest placement reads 1.0146.
evidence result speed buster-cc sqlite3 over 1.0102
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0065
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 over 1.0130
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 over 1.0146
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0058
evidence input ctest220 0b1828ccf6750458

Compared: base `e896d92e6344624a96eea835fe9433846df343f3` with the tree `c7b90a4fc749188568722cd3ac20d35370a4d396`, head `49be18325726aa9af310fbd9a8e27e179cf9c0a4` with the tree `5077e561568ca4f5c7361c0c5c99a58dec897401`. The manifest `fcaf5e365fe6bde1` has the hashes of what was compared.
evidence base e896d92e6344624a96eea835fe9433846df343f3 c7b90a4fc749188568722cd3ac20d35370a4d396
evidence head 49be18325726aa9af310fbd9a8e27e179cf9c0a4 5077e561568ca4f5c7361c0c5c99a58dec897401
evidence program base buster-cc+0 89a577386b877124
evidence program base buster-cc+1056 b045f45b7bae734a
evidence program base buster-cc+1584 c96e20d525cfa732
evidence program base buster-cc+2112 c8b31ee7c32ac310
evidence program base buster-cc+2640 33b64b9a8deb7001
evidence program base buster-cc+3168 fba316da34e6fb89
evidence program base buster-cc+3696 540ee3abbfc06a88
evidence program base buster-cc+528 324d23edf2f1f18b
evidence program head buster-cc+0 e0410c18e4798fe2
evidence program head buster-cc+1056 47f2b2d3b12cf2b6
evidence program head buster-cc+1584 18187d7d62667e57
evidence program head buster-cc+2112 a1e1fb221be6fc36
evidence program head buster-cc+2640 f3635990f8834b85
evidence program head buster-cc+3168 04ef5cf52841e00d
evidence program head buster-cc+3696 35eb7448b988ca8b
evidence program head buster-cc+528 0cf6ceb6c148e055
evidence end

`buster-cc`, head `e1d32da5e` over its base `c794aeb0b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `87a6f117b0be0ddb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (17 rounds) | 0.9995 (17 rounds) | 0.9999 (17 rounds) | 0.9998 (17 rounds) | 1.0008 (17 rounds) | 0.9979 (19 rounds) | 1.0030 (19 rounds) | 0.9998 (17 rounds) | **1.0001** | 1.0030 | 1.0006 | 0.49% |
| shell | 0.9972 (17 rounds) | 0.9978 (17 rounds) | 0.9988 (19 rounds) | 1.0023 (17 rounds) | 1.0009 (17 rounds) | 0.9954 (23 rounds) | 1.0029 (19 rounds) | 0.9981 (17 rounds) | **0.9992** | 1.0029 | 1.0010 | 1.02% |
| lua33 | 0.9917 (17 rounds) | 0.9980 (17 rounds) | 0.9995 (19 rounds) | 0.9942 (17 rounds) | 0.9960 (19 rounds) | 1.0012 (17 rounds) | 0.9951 (17 rounds) | 0.9970 (17 rounds) | **0.9966** | 1.0012 | 1.0012 | 0.46% |
| musl1336 | 0.9963 (19 rounds) | 1.0017 (19 rounds) | 1.0005 (19 rounds) | 0.9981 (21 rounds) | 0.9977 (19 rounds) | 1.0031 (19 rounds) | 1.0010 (19 rounds) | 0.9996 (21 rounds) | **0.9997** | 1.0031 | 0.9998 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0031.
evidence result speed buster-cc sqlite3 within 1.0030
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0029
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0012
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0031
evidence input musl1336 704cedacf9b758d1

Compared: base `c794aeb0bb8db60527385fda66cb0d1ca9067625` with the tree `9e38505bb7eda5551c1799dd385d23f60e6ab547`, head `e1d32da5eb9293df22d8c33cf4151904c24b3dca` with the tree `1e848724416a7dde5ef3554639ab6ec555761332`. The manifest `87a6f117b0be0ddb` has the hashes of what was compared.
evidence base c794aeb0bb8db60527385fda66cb0d1ca9067625 9e38505bb7eda5551c1799dd385d23f60e6ab547
evidence head e1d32da5eb9293df22d8c33cf4151904c24b3dca 1e848724416a7dde5ef3554639ab6ec555761332
evidence program base buster-cc+0 4d83dcc0e82b4062
evidence program base buster-cc+1056 3f5a5d60358f31fb
evidence program base buster-cc+1584 df110d685a302923
evidence program base buster-cc+2112 d62eb4b2eb6ee044
evidence program base buster-cc+2640 ea3935294e9eb43b
evidence program base buster-cc+3168 56ebfd8a8adeb417
evidence program base buster-cc+3696 ec0d8d6be142ceb2
evidence program base buster-cc+528 8b42a2e9d7343743
evidence program head buster-cc+0 8a762082fa219abc
evidence program head buster-cc+1056 b4b4a3d0fad6083a
evidence program head buster-cc+1584 eaac1f7b64a993d9
evidence program head buster-cc+2112 b75057b0b685f8aa
evidence program head buster-cc+2640 5a3df1466200c782
evidence program head buster-cc+3168 e0ebe1a70df9b206
evidence program head buster-cc+3696 6449930f1a217879
evidence program head buster-cc+528 c315ad753f5f74d1
evidence end

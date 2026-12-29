`buster-opt -O2`, head `c4bbcf09a` over its base `43a150287` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ededfbe6322bdce0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9995 (15 rounds) | 0.9959 (15 rounds) | 0.9951 (15 rounds) | 1.0031 (15 rounds) | 1.0009 (15 rounds) | 0.9976 (15 rounds) | 0.9953 (15 rounds) | 1.0020 (15 rounds) | **0.9987** | 1.0031 | 0.9993 | 1.01% |
| shell | 0.9966 (15 rounds) | 0.9908 (15 rounds) | 0.9905 (15 rounds) | 0.9985 (15 rounds) | 0.9984 (17 rounds) | 0.9969 (15 rounds) | 0.9938 (15 rounds) | 0.9954 (15 rounds) | **0.9951** | 0.9985 | 1.0002 | 0.82% |
| lua33 | 0.9155 (15 rounds) | 0.9088 (13 rounds) | 0.9093 (13 rounds) | 0.9161 (17 rounds) | 0.9118 (15 rounds) | 0.9169 (19 rounds) | 0.9096 (17 rounds) | 0.9162 (15 rounds) | **0.9130** | 0.9169 | 1.0003 | 0.53% |
| musl1336 | 0.8626 (15 rounds) | 0.8590 (15 rounds) | 0.8619 (15 rounds) | 0.8683 (17 rounds) | 0.8675 (17 rounds) | 0.8711 (17 rounds) | 0.8623 (17 rounds) | 0.8685 (17 rounds) | **0.8652** | 0.8711 | 0.9993 | 1.36% |
| ctest220 | 0.9590 (17 rounds) | 0.9560 (19 rounds) | 0.9538 (17 rounds) | 0.9571 (19 rounds) | 0.9578 (19 rounds) | 0.9607 (19 rounds) | 0.9608 (19 rounds) | 0.9561 (17 rounds) | **0.9577** | 0.9608 | 1.0011 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0031.
evidence result speed buster-opt sqlite3 within 1.0031
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9985
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9169
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.8711
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9608
evidence input ctest220 0b1828ccf6750458

Compared: base `43a1502876d5bf4914bf608f6b85a3b68e56313f` with the tree `9da8bee4da45aa2833ae09559e3c34402aeff8c2`, head `c4bbcf09ab37d9ec8d451d36ee152ec0bd58361a` with the tree `4c619e0037e5f960d77c5f5fef92e7170e0ddd58`. The manifest `ededfbe6322bdce0` has the hashes of what was compared.
evidence base 43a1502876d5bf4914bf608f6b85a3b68e56313f 9da8bee4da45aa2833ae09559e3c34402aeff8c2
evidence head c4bbcf09ab37d9ec8d451d36ee152ec0bd58361a 4c619e0037e5f960d77c5f5fef92e7170e0ddd58
evidence program base buster-opt+0 deb4d9d575fbae86
evidence program base buster-opt+1056 6ce4cb755cd7d278
evidence program base buster-opt+1584 889704e18d0dc6ab
evidence program base buster-opt+2112 7456207a92e23b04
evidence program base buster-opt+2640 8f708acf562ae304
evidence program base buster-opt+3168 730e8930fa21764b
evidence program base buster-opt+3696 b2d41a2a80dbd57d
evidence program base buster-opt+528 2afb7ef2b2a949eb
evidence program head buster-opt+0 feccf1929f915ae3
evidence program head buster-opt+1056 5a399e2d4e7ee1dc
evidence program head buster-opt+1584 b947d154dd6ef1df
evidence program head buster-opt+2112 42e25e51755864c7
evidence program head buster-opt+2640 95e4c1e62b24ff5c
evidence program head buster-opt+3168 68f96e0c5caa0681
evidence program head buster-opt+3696 fc8c5a83eab8d9d7
evidence program head buster-opt+528 038bf9bdb4f578ea
evidence end

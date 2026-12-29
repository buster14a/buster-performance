`buster-opt -O2`, head `f9f7673da` over its base `533335c94` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ab065ac8426b3056`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9987 (15 rounds) | 0.9968 (15 rounds) | 1.0001 (13 rounds) | 0.9991 (15 rounds) | 1.0001 (17 rounds) | 1.0000 (17 rounds) | 1.0083 | 0.9986 (15 rounds) | **1.0002** | 1.0083 | 1.0006 | 0.66% |
| shell | 0.9994 (15 rounds) | 0.9969 (15 rounds) | 0.9978 (15 rounds) | 1.0000 (21 rounds) | 0.9986 (19 rounds) | 0.9976 (19 rounds) | 1.0007 (19 rounds) | 1.0018 (17 rounds) | **0.9991** | 1.0018 | 0.9994 | 0.66% |
| lua33 | 0.9995 (15 rounds) | 0.9997 (13 rounds) | 0.9987 (15 rounds) | 0.9963 (17 rounds) | 1.0007 (15 rounds) | 0.9999 (19 rounds) | 1.0062 (19 rounds) | 0.9995 (15 rounds) | **1.0001** | 1.0062 | 1.0005 | 0.89% |
| musl1336 | 1.0003 (17 rounds) | 1.0014 (17 rounds) | 0.9948 (15 rounds) | 1.0005 (17 rounds) | 1.0028 (17 rounds) | 0.9990 (19 rounds) | 1.0051 (19 rounds) | 1.0030 (17 rounds) | **1.0009** | 1.0051 | 0.9976 | 1.14% |
| ctest220 | 1.0009 (19 rounds) | 0.9976 (19 rounds) | 0.9970 (19 rounds) | 0.9984 (21 rounds) | 0.9985 (21 rounds) | 0.9966 (19 rounds) | 1.0032 (19 rounds) | 0.9967 (19 rounds) | **0.9986** | 1.0032 | 1.0006 | 0.50% |

Within the 1% gate: the slowest placement reads 1.0083.
evidence result speed buster-opt sqlite3 within 1.0083
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0018
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0062
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0051
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0032
evidence input ctest220 0b1828ccf6750458

Compared: base `533335c94d269cc582e6cfe1a832c3bf43098853` with the tree `e0caf49d33a3711e15976a049d5390221b90d13b`, head `f9f7673da4869c36595e99429310063bd79193ac` with the tree `24eaf256c9593879fe11eac9275cfab629bcbedb`. The manifest `ab065ac8426b3056` has the hashes of what was compared.
evidence base 533335c94d269cc582e6cfe1a832c3bf43098853 e0caf49d33a3711e15976a049d5390221b90d13b
evidence head f9f7673da4869c36595e99429310063bd79193ac 24eaf256c9593879fe11eac9275cfab629bcbedb
evidence program base buster-opt+0 fadff3b554bd930c
evidence program base buster-opt+1056 7a6cdbb9713edee4
evidence program base buster-opt+1584 b4bff2ca20550022
evidence program base buster-opt+2112 6da88d18281eb588
evidence program base buster-opt+2640 a74a341814a3ca6d
evidence program base buster-opt+3168 af2c8892c6d069b6
evidence program base buster-opt+3696 97a0965fefa21e05
evidence program base buster-opt+528 c363832e70ad3f3a
evidence program head buster-opt+0 59120b3e5d83428e
evidence program head buster-opt+1056 10381f7ad205003c
evidence program head buster-opt+1584 399806a113ea1c58
evidence program head buster-opt+2112 c9398b9a10dd3887
evidence program head buster-opt+2640 1cb802f1f5a4a8d7
evidence program head buster-opt+3168 6ecbb58488b4af39
evidence program head buster-opt+3696 e53af1251c08c42b
evidence program head buster-opt+528 2eca4b7e1e50f261
evidence end

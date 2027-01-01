`buster-opt -O2`, head `98ef3b3db` over its base `9d4cb47a9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9824bfb771fb4465`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.1214 (first 1.1174) | 1.1205 (first 1.1197) | 1.1240 (first 1.1201) | 1.1208 (first 1.1193) | 1.1149 (first 1.1128) | 1.1173 (first 1.1156) | 1.1203 (first 1.1180) | 1.1172 (first 1.1167) | **1.1195** | 1.1240 | 0.9998 | 1.12% |
| shell | 1.0930 (first 1.0966) | 1.0968 (first 1.0954) | 1.0980 (first 1.0952) | 1.0948 (first 1.0868) | 1.0867 (first 1.0902) | 1.0895 (first 1.0893) | 1.0966 (first 1.1019) | 1.0931 (first 1.0886) | **1.0936** | 1.0980 | 1.0007 | 2.42% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p0 | 1.1214 | 0.9975 | 0.52% |
| sqlite3 at p528 | 1.1205 | 1.0002 | 0.73% |
| sqlite3 at p1056 | 1.1240 | 1.0010 | 0.37% |
| sqlite3 at p1584 | 1.1208 | 1.0002 | 0.60% |
| sqlite3 at p2112 | 1.1149 | 0.9972 | 0.91% |
| sqlite3 at p2640 | 1.1173 | 0.9978 | 0.78% |
| sqlite3 at p3168 | 1.1203 | 1.0016 | 0.74% |
| sqlite3 at p3696 | 1.1172 | 1.0021 | 0.53% |
| shell at p0 | 1.0930 | 1.0017 | 0.89% |
| shell at p528 | 1.0968 | 1.0001 | 0.49% |
| shell at p1056 | 1.0980 | 1.0023 | 0.75% |
| shell at p1584 | 1.0948 | 0.9987 | 0.64% |
| shell at p2112 | 1.0867 | 1.0007 | 0.44% |
| shell at p2640 | 1.0895 | 0.9999 | 0.54% |
| shell at p3168 | 1.0966 | 1.0006 | 0.50% |
| shell at p3696 | 1.0931 | 1.0007 | 0.30% |

**Over the 1% gate**: the slowest placement reads 1.1240.
evidence result speed buster-opt sqlite3 over 1.1240
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell over 1.0980
evidence input shell 3c93cce10b411fd2

Compared: base `9d4cb47a9b6e14d022ff391319d2102085bde529` with the tree `cb81a3b89f32a1b227bcbae7caa889407f4a3817`, head `98ef3b3dbcd173be387ef38e97d8f183f0516209` with the tree `e8a6f9635d223b71b93fae72627e964473b7a5c3`. The manifest `9824bfb771fb4465` has the hashes of what was compared.
evidence base 9d4cb47a9b6e14d022ff391319d2102085bde529 cb81a3b89f32a1b227bcbae7caa889407f4a3817
evidence head 98ef3b3dbcd173be387ef38e97d8f183f0516209 e8a6f9635d223b71b93fae72627e964473b7a5c3
evidence program base buster-opt+0 608193be7b4e4559
evidence program base buster-opt+1056 95047722b69ff8f8
evidence program base buster-opt+1584 137fc62f3291cf50
evidence program base buster-opt+2112 bbdc59131de91951
evidence program base buster-opt+2640 295f98a0ab7d7ffa
evidence program base buster-opt+3168 4ed13d13019c9b61
evidence program base buster-opt+3696 675d70b0b1844deb
evidence program base buster-opt+528 7c24c6b9fc75d7cf
evidence program head buster-opt+0 702e477c46aa669a
evidence program head buster-opt+1056 d0c52947fbca9ab4
evidence program head buster-opt+1584 701fe206ebfc90e1
evidence program head buster-opt+2112 44ff98f7f41e5f59
evidence program head buster-opt+2640 55822a0824b47152
evidence program head buster-opt+3168 ca269352ccb54fef
evidence program head buster-opt+3696 3bc2e2cc654f1d11
evidence program head buster-opt+528 3f82bef6860b9543
evidence end

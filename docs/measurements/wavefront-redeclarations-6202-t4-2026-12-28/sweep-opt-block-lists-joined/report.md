`buster-opt -O2`, head `704aa2ef2` over its base `0805d055f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `43eaed3dd2ce3db4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0028 (15 rounds) | 1.0001 (15 rounds) | 1.0064 (21 rounds) | 1.0042 (15 rounds) | 1.0031 (15 rounds) | 1.0015 (15 rounds) | 1.0011 (15 rounds) | 1.0006 (15 rounds) | **1.0025** | 1.0064 | 0.9994 | 0.70% |
| shell | 1.0007 (15 rounds) | 1.0026 (15 rounds) | 1.0052 (19 rounds) | 1.0000 (15 rounds) | 1.0021 (15 rounds) | 1.0019 (15 rounds) | 1.0006 (15 rounds) | 1.0005 (15 rounds) | **1.0017** | 1.0052 | 1.0011 | 0.85% |

Within the 1% gate: the slowest placement reads 1.0064.
evidence result speed buster-opt sqlite3 within 1.0064
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0052
evidence input shell 3c93cce10b411fd2

Compared: base `0805d055f9fbc7f8c52b567434eb54ace3e48cbf` with the tree `2dac8b42c5c65ee6d6799a43cc67e265caa48d1d`, head `704aa2ef219a080e28823767b85a04eec3cbfa89` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`. The manifest `43eaed3dd2ce3db4` has the hashes of what was compared.
evidence base 0805d055f9fbc7f8c52b567434eb54ace3e48cbf 2dac8b42c5c65ee6d6799a43cc67e265caa48d1d
evidence head 704aa2ef219a080e28823767b85a04eec3cbfa89 b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence program base buster-opt+0 6bb72a63815a880d
evidence program base buster-opt+1056 0d772ef89c46f9c8
evidence program base buster-opt+1584 5efeec4ec7a8a516
evidence program base buster-opt+2112 07e78a49afa80120
evidence program base buster-opt+2640 606a702bcd6c7f8a
evidence program base buster-opt+3168 80d222d2bec26e1d
evidence program base buster-opt+3696 94bbfc9b445daf90
evidence program base buster-opt+528 e1c921001d08bf1b
evidence program head buster-opt+0 9d3679642c6ebe7d
evidence program head buster-opt+1056 b7a4545b41a0b48b
evidence program head buster-opt+1584 02e47ba1cdbcb17f
evidence program head buster-opt+2112 3457298537fab172
evidence program head buster-opt+2640 0bd8a2ab47175e3e
evidence program head buster-opt+3168 2edad8c9e8dc2c64
evidence program head buster-opt+3696 90551ba9143512e4
evidence program head buster-opt+528 ddffe56c1d81f4f8
evidence end

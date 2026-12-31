`buster-cc`, head `440b5f2aa` over its base `6c8ecaa0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6f318b43a4af3f07`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (17 rounds) | 0.9995 (17 rounds) | 1.0037 (17 rounds) | 1.0000 (17 rounds) | 1.0015 (17 rounds) | 1.0002 (17 rounds) | 0.9984 (17 rounds) | 0.9956 (17 rounds) | **1.0000** | 1.0037 | 0.9993 | 1.18% |
| shell | 0.9977 (17 rounds) | 0.9977 (17 rounds) | 1.0026 (17 rounds) | 1.0025 (17 rounds) | 0.9979 (17 rounds) | 1.0002 (17 rounds) | 0.9976 (17 rounds) | 1.0005 (17 rounds) | **0.9996** | 1.0026 | 1.0051 | 1.22% |

Within the 1% gate: the slowest placement reads 1.0037.
evidence result speed buster-cc sqlite3 within 1.0037
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0026
evidence input shell 3c93cce10b411fd2

Compared: base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` with the tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`, head `440b5f2aac5e09d8a000215dc29891fb37b9ae7b` with the tree `90344706664cbca8a392c9a2efe5b0f66888fe27`. The manifest `6f318b43a4af3f07` has the hashes of what was compared.
evidence base 6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009 0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d
evidence head 440b5f2aac5e09d8a000215dc29891fb37b9ae7b 90344706664cbca8a392c9a2efe5b0f66888fe27
evidence program base buster-cc+0 d94ae5aa63413e3f
evidence program base buster-cc+1056 2fd0778da62f24ef
evidence program base buster-cc+1584 1921fb6333a96192
evidence program base buster-cc+2112 5714af7a40a73bbd
evidence program base buster-cc+2640 f2522ec48dc4e616
evidence program base buster-cc+3168 f39ea9da30c5dccb
evidence program base buster-cc+3696 73a3fa5c314924af
evidence program base buster-cc+528 c3a89afd7bb5445d
evidence program head buster-cc+0 1b7bb55e9801da0e
evidence program head buster-cc+1056 ae4df3ca4e324ad9
evidence program head buster-cc+1584 a2cf8094db2cd680
evidence program head buster-cc+2112 03e36f1103f16934
evidence program head buster-cc+2640 99c9466f9533e7c8
evidence program head buster-cc+3168 615a07077d032c56
evidence program head buster-cc+3696 c658e88a54017b84
evidence program head buster-cc+528 d0976776f951f9fe
evidence end

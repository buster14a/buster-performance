`buster-cc`, head `be7bf6d07` over its base `6c8ecaa0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d96b3a6804bed36f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0002 (17 rounds) | 0.9959 (17 rounds) | 0.9991 (15 rounds) | 0.9968 (17 rounds) | 0.9989 (17 rounds) | 1.0016 (17 rounds) | 0.9996 (17 rounds) | 0.9969 (17 rounds) | **0.9986** | 1.0016 | 1.0009 | 1.04% |
| shell | 0.9985 (17 rounds) | 0.9997 (15 rounds) | 1.0012 (17 rounds) | 1.0011 (17 rounds) | 1.0002 (17 rounds) | 1.0003 (15 rounds) | 0.9998 (15 rounds) | 0.9971 (15 rounds) | **0.9997** | 1.0012 | 1.0056 | 2.26% |

Within the 1% gate: the slowest placement reads 1.0016.
evidence result speed buster-cc sqlite3 within 1.0016
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0012
evidence input shell 3c93cce10b411fd2

Compared: base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` with the tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`, head `be7bf6d076e885741dea6159f4f5412b52326ac2` with the tree `b703ed3fa42a8ea85429e54e1ac76abe4cbe4738`. The manifest `d96b3a6804bed36f` has the hashes of what was compared.
evidence base 6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009 0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d
evidence head be7bf6d076e885741dea6159f4f5412b52326ac2 b703ed3fa42a8ea85429e54e1ac76abe4cbe4738
evidence program base buster-cc+0 d94ae5aa63413e3f
evidence program base buster-cc+1056 2fd0778da62f24ef
evidence program base buster-cc+1584 1921fb6333a96192
evidence program base buster-cc+2112 5714af7a40a73bbd
evidence program base buster-cc+2640 f2522ec48dc4e616
evidence program base buster-cc+3168 f39ea9da30c5dccb
evidence program base buster-cc+3696 73a3fa5c314924af
evidence program base buster-cc+528 c3a89afd7bb5445d
evidence program head buster-cc+0 d59341d1fd9337d1
evidence program head buster-cc+1056 66410d3a44bcce55
evidence program head buster-cc+1584 8b0546f4d7a1d823
evidence program head buster-cc+2112 01ff4837cf3d15aa
evidence program head buster-cc+2640 f154849df0c4a39a
evidence program head buster-cc+3168 62e107eef7325dd8
evidence program head buster-cc+3696 c70b23499efab43b
evidence program head buster-cc+528 7142233c9a9eac71
evidence end

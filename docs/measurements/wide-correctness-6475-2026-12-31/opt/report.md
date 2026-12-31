`buster-opt -O2`, head `5258641ae` over its base `00c4f1354` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d06d548115de6b81`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0077 | 1.0014 (15 rounds) | 0.9969 (15 rounds) | 0.9954 (15 rounds) | 1.0055 (17 rounds) | 1.0010 (15 rounds) | 1.0012 (13 rounds) | 0.9982 (15 rounds) | **1.0009** | 1.0077 | 1.0003 | 0.85% |
| shell | 1.0081 | 1.0021 (15 rounds) | 0.9986 (15 rounds) | 0.9989 (15 rounds) | 1.0057 (17 rounds) | 1.0027 (15 rounds) | 0.9989 (15 rounds) | 0.9980 (15 rounds) | **1.0016** | 1.0081 | 1.0000 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0081.
evidence result speed buster-opt sqlite3 within 1.0077
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0081
evidence input shell 3c93cce10b411fd2

Compared: base `00c4f13545d6069dea482620e79df6b9d09d778f` with the tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`, head `5258641aeb353b437ec008767ab59bad2867cd68` with the tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`. The manifest `d06d548115de6b81` has the hashes of what was compared.
evidence base 00c4f13545d6069dea482620e79df6b9d09d778f c1516a8aff7b6844c33ffd6f1672f84f9fc092e3
evidence head 5258641aeb353b437ec008767ab59bad2867cd68 ea6109374d5db50ff94a8a8a7c79ac022ff44b61
evidence program base buster-opt+0 b9c909c5b7ae3534
evidence program base buster-opt+1056 fdf56523f67e3792
evidence program base buster-opt+1584 67801fae718643e5
evidence program base buster-opt+2112 210ffee2cd7f1078
evidence program base buster-opt+2640 1466948f02a1aa78
evidence program base buster-opt+3168 20e30e490495479c
evidence program base buster-opt+3696 5cada6a2088365e9
evidence program base buster-opt+528 410388b83ff6c899
evidence program head buster-opt+0 f70e7174b4531744
evidence program head buster-opt+1056 2d61c322e0d30349
evidence program head buster-opt+1584 f43837ece5705d45
evidence program head buster-opt+2112 a253966bd04f65be
evidence program head buster-opt+2640 04d5ec39ef565025
evidence program head buster-opt+3168 bd0c52e273ea047e
evidence program head buster-opt+3696 a3771cdc7c77ed33
evidence program head buster-opt+528 ae2b85b3be5e9c83
evidence end

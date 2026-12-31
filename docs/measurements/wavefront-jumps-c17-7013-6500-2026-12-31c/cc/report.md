`buster-cc`, head `d8f03ad76` over its base `00bf30388` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e144e0ed364f5431`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9974 (17 rounds) | 1.0001 (17 rounds) | 0.9987 (17 rounds) | 0.9996 (17 rounds) | 1.0028 (17 rounds) | 1.0017 (17 rounds) | 0.9965 (17 rounds) | 0.9989 (17 rounds) | **0.9995** | 1.0028 | 0.9996 | 1.03% |
| shell | 1.0015 (17 rounds) | 0.9965 (15 rounds) | 0.9990 (15 rounds) | 0.9969 (17 rounds) | 1.0012 (17 rounds) | 0.9993 (17 rounds) | 0.9991 (15 rounds) | 0.9934 (15 rounds) | **0.9984** | 1.0015 | 1.0027 | 0.90% |

Within the 1% gate: the slowest placement reads 1.0028.
evidence result speed buster-cc sqlite3 within 1.0028
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0015
evidence input shell 3c93cce10b411fd2

Compared: base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` with the tree `abf704c462eaa2d05fed518592bdcd546057c311`, head `d8f03ad76bea01ff4bc68838585f2d6317fc13a1` with the tree `1b42b108df3ee5df8747648ad4e2e635757e85ec`. The manifest `e144e0ed364f5431` has the hashes of what was compared.
evidence base 00bf30388af6023b859c7a0a6eb4bf7314fd1502 abf704c462eaa2d05fed518592bdcd546057c311
evidence head d8f03ad76bea01ff4bc68838585f2d6317fc13a1 1b42b108df3ee5df8747648ad4e2e635757e85ec
evidence program base buster-cc+0 852c9b49f2a227dd
evidence program base buster-cc+1056 bfee5aa68c3827df
evidence program base buster-cc+1584 5c51a09d8d694c60
evidence program base buster-cc+2112 f2979286bdcfa085
evidence program base buster-cc+2640 bf2cf0a87115fde8
evidence program base buster-cc+3168 5f1669023b06c986
evidence program base buster-cc+3696 25c348ca8ce27d44
evidence program base buster-cc+528 8e1f1d02e50c5ecd
evidence program head buster-cc+0 664a1333c7c81918
evidence program head buster-cc+1056 f3c7677b55bb4547
evidence program head buster-cc+1584 518a851c87ef8745
evidence program head buster-cc+2112 1dc4b9f6d2d9eba1
evidence program head buster-cc+2640 355c9168aef2ede2
evidence program head buster-cc+3168 7042ca8788a07d16
evidence program head buster-cc+3696 3b7b6d697118feb8
evidence program head buster-cc+528 b9661844edc3b617
evidence end

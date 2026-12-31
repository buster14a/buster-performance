`buster-cc`, head `1d13040b8` over its base `00bf30388` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0ae6dd302a9df452`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0024 (17 rounds) | 1.0000 (17 rounds) | 0.9986 (17 rounds) | 0.9993 (17 rounds) | 0.9993 (17 rounds) | 1.0043 (17 rounds) | 0.9997 (17 rounds) | 0.9976 (17 rounds) | **1.0001** | 1.0043 | 1.0010 | 0.72% |
| shell | 0.9995 (17 rounds) | 0.9998 (17 rounds) | 1.0002 (17 rounds) | 0.9979 (17 rounds) | 1.0029 (15 rounds) | 0.9999 (17 rounds) | 0.9992 (15 rounds) | 0.9979 (15 rounds) | **0.9997** | 1.0029 | 1.0055 | 1.82% |

Within the 1% gate: the slowest placement reads 1.0043.
evidence result speed buster-cc sqlite3 within 1.0043
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0029
evidence input shell 3c93cce10b411fd2

Compared: base `00bf30388af6023b859c7a0a6eb4bf7314fd1502` with the tree `abf704c462eaa2d05fed518592bdcd546057c311`, head `1d13040b816c6348b84803c6da7ae7e4459ecb25` with the tree `608e8177db1315cd60e11bc15963c94dd1424b3f`. The manifest `0ae6dd302a9df452` has the hashes of what was compared.
evidence base 00bf30388af6023b859c7a0a6eb4bf7314fd1502 abf704c462eaa2d05fed518592bdcd546057c311
evidence head 1d13040b816c6348b84803c6da7ae7e4459ecb25 608e8177db1315cd60e11bc15963c94dd1424b3f
evidence program base buster-cc+0 852c9b49f2a227dd
evidence program base buster-cc+1056 bfee5aa68c3827df
evidence program base buster-cc+1584 5c51a09d8d694c60
evidence program base buster-cc+2112 f2979286bdcfa085
evidence program base buster-cc+2640 bf2cf0a87115fde8
evidence program base buster-cc+3168 5f1669023b06c986
evidence program base buster-cc+3696 25c348ca8ce27d44
evidence program base buster-cc+528 8e1f1d02e50c5ecd
evidence program head buster-cc+0 af568e2966294b8b
evidence program head buster-cc+1056 ada2818d2cd71f27
evidence program head buster-cc+1584 47c4fe064dffb828
evidence program head buster-cc+2112 f0f780c4b65a07a2
evidence program head buster-cc+2640 5398d02f2ebb7fa1
evidence program head buster-cc+3168 237771615574dca6
evidence program head buster-cc+3696 6d938d993dd390b3
evidence program head buster-cc+528 1ce1a67dd005a551
evidence end

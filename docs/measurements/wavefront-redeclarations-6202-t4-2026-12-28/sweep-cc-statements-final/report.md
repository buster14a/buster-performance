`buster-cc`, head `7ee6e5e27` over its base `7bb719935` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `78ea5e2c0634c2e8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0068 | 1.0018 (19 rounds) | 0.9998 (19 rounds) | 0.9966 (17 rounds) | 1.0033 (19 rounds) | 1.0016 (19 rounds) | 1.0015 (19 rounds) | 1.0018 (19 rounds) | **1.0016** | 1.0068 | 1.0010 | 1.31% |
| shell | 0.9982 (19 rounds) | 1.0021 (17 rounds) | 0.9951 (19 rounds) | 0.9967 (17 rounds) | 1.0038 (23 rounds) | 1.0011 (17 rounds) | 1.0029 (17 rounds) | 1.0046 (19 rounds) | **1.0006** | 1.0046 | 1.0045 | 2.15% |
| lua33 | 0.9997 (17 rounds) | 1.0065 (23 rounds) | 0.9990 (17 rounds) | 0.9973 (15 rounds) | 1.0009 (15 rounds) | 1.0068 (23 rounds) | 1.0046 (17 rounds) | 1.0038 (17 rounds) | **1.0023** | 1.0068 | 1.0017 | 1.15% |
| musl1336 | 1.0042 (19 rounds) | 1.0044 (21 rounds) | 1.0012 (17 rounds) | 0.9983 (17 rounds) | 1.0087 | 1.0048 (17 rounds) | 1.0032 (17 rounds) | 1.0049 (19 rounds) | **1.0037** | 1.0087 | 1.0011 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0087.
evidence result speed buster-cc sqlite3 within 1.0068
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0046
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0068
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0087
evidence input musl1336 704cedacf9b758d1

Compared: base `7bb7199358502bc655999dbf0d04bf0cb28eee98` with the tree `3b3fb6500160f9501fb3c15bb7285d16be287305`, head `7ee6e5e2700b22ef01a0155941f4ee5790d8a3e4` with the tree `20969b8158efaaf332a445a8c400c391c80e9345`. The manifest `78ea5e2c0634c2e8` has the hashes of what was compared.
evidence base 7bb7199358502bc655999dbf0d04bf0cb28eee98 3b3fb6500160f9501fb3c15bb7285d16be287305
evidence head 7ee6e5e2700b22ef01a0155941f4ee5790d8a3e4 20969b8158efaaf332a445a8c400c391c80e9345
evidence program base buster-cc+0 22323ec807b5b82e
evidence program base buster-cc+1056 2fecee15ad601df2
evidence program base buster-cc+1584 2321808b2d11a490
evidence program base buster-cc+2112 8a61da75d165dd4b
evidence program base buster-cc+2640 01d63773a5158e7b
evidence program base buster-cc+3168 2f6c2a3a5e0c0ebd
evidence program base buster-cc+3696 e885551e2844d16c
evidence program base buster-cc+528 404eb80e8937cd31
evidence program head buster-cc+0 ef61041fcc8ed064
evidence program head buster-cc+1056 8b68409bd45adcaf
evidence program head buster-cc+1584 840d529126b4ebeb
evidence program head buster-cc+2112 f0574f0efbe32417
evidence program head buster-cc+2640 0b7b48d7076c0430
evidence program head buster-cc+3168 784437f106e49535
evidence program head buster-cc+3696 4774f52f4af0c7d3
evidence program head buster-cc+528 2afc89cbfa6ed7f9
evidence end

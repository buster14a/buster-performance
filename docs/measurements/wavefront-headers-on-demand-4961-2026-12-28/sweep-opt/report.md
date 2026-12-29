`buster-opt -O2`, head `26917b5f8` over its base `380f326ce` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0f9e3c045dbb2cea`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9962 (15 rounds) | 0.9942 (15 rounds) | 0.9903 (15 rounds) | 0.9958 (15 rounds) | 0.9981 (15 rounds) | 0.9996 (15 rounds) | 1.0014 (15 rounds) | 0.9951 (17 rounds) | **0.9963** | 1.0014 | 1.0001 | 0.71% |
| shell | 0.9899 (15 rounds) | 0.9903 (17 rounds) | 0.9867 (15 rounds) | 0.9963 (15 rounds) | 0.9931 (15 rounds) | 0.9904 (15 rounds) | 0.9988 (15 rounds) | 0.9935 (17 rounds) | **0.9924** | 0.9988 | 0.9989 | 1.03% |
| lua33 | 0.9123 (17 rounds) | 0.9110 (17 rounds) | 0.9053 (13 rounds) | 0.9129 (15 rounds) | 0.9140 (13 rounds) | 0.9115 (15 rounds) | 0.9143 (17 rounds) | 0.9148 (15 rounds) | **0.9120** | 0.9148 | 1.0015 | 0.75% |
| musl1336 | 0.8641 (17 rounds) | 0.8689 (17 rounds) | 0.8636 (15 rounds) | 0.8611 (15 rounds) | 0.8697 (15 rounds) | 0.8659 (17 rounds) | 0.8800 (17 rounds) | 0.8671 (17 rounds) | **0.8676** | 0.8800 | 0.9987 | 1.54% |
| ctest220 | 0.9521 (17 rounds) | 0.9563 (17 rounds) | 0.9526 (17 rounds) | 0.9523 (17 rounds) | 0.9589 (19 rounds) | 0.9549 (19 rounds) | 0.9565 (19 rounds) | 0.9608 (19 rounds) | **0.9556** | 0.9608 | 1.0002 | 0.89% |

Within the 1% gate: the slowest placement reads 1.0014.
evidence result speed buster-opt sqlite3 within 1.0014
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 0.9988
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 0.9148
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 0.8800
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 0.9608
evidence input ctest220 0b1828ccf6750458

Compared: base `380f326ce88d7ff4b50f8bd26d39c307cf87c79f` with the tree `43000b465faff1c145a7ab4595c9525e234cea23`, head `26917b5f8d1691296de927f8d7976c94417bcb29` with the tree `47807d90ac23a89bdbf43def9a5d85a1462250a6`. The manifest `0f9e3c045dbb2cea` has the hashes of what was compared.
evidence base 380f326ce88d7ff4b50f8bd26d39c307cf87c79f 43000b465faff1c145a7ab4595c9525e234cea23
evidence head 26917b5f8d1691296de927f8d7976c94417bcb29 47807d90ac23a89bdbf43def9a5d85a1462250a6
evidence program base buster-opt+0 375a81575c0e9bbc
evidence program base buster-opt+1056 c080cc1ce44415ff
evidence program base buster-opt+1584 2fbb6d38a328fbee
evidence program base buster-opt+2112 89f3dd708072ef8f
evidence program base buster-opt+2640 99139c9aaabf6c57
evidence program base buster-opt+3168 fa68b6d4fa5bc1b9
evidence program base buster-opt+3696 07c5e82edca69cb5
evidence program base buster-opt+528 aaa32aed9cf2b6b6
evidence program head buster-opt+0 68261578a0d3e7b6
evidence program head buster-opt+1056 4f5abbb55070db72
evidence program head buster-opt+1584 c084bfb2be9cd581
evidence program head buster-opt+2112 c2a2839b474b4e2b
evidence program head buster-opt+2640 8a51abcb7f5bc2ed
evidence program head buster-opt+3168 c160c0e1340dc03d
evidence program head buster-opt+3696 d31b53b2c0eb7a1c
evidence program head buster-opt+528 70ac9f0e96315e17
evidence end

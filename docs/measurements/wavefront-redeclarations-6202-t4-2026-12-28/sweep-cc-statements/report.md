`buster-cc`, head `c4648fe28` over its base `a5e5817d5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b5a9ed90cb9287a1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 (17 rounds) | 1.0006 (15 rounds) | 0.9963 (17 rounds) | 0.9947 (17 rounds) | 0.9937 (15 rounds) | 1.0001 (17 rounds) | 1.0017 (15 rounds) | 0.9997 (15 rounds) | **0.9986** | 1.0018 | 0.9989 | 2.66% |
| shell | 1.0033 (19 rounds) | 1.0021 (17 rounds) | 1.0040 (17 rounds) | 0.9961 (17 rounds) | 0.9993 (17 rounds) | 1.0011 (19 rounds) | 1.0020 (17 rounds) | 0.9978 (19 rounds) | **1.0007** | 1.0040 | 1.0015 | 0.72% |
| lua33 | 1.0020 (17 rounds) | 0.9986 (17 rounds) | 0.9933 (15 rounds) | 0.9939 (17 rounds) | 0.9999 (17 rounds) | 1.0027 (17 rounds) | 1.0068 | 1.0002 (15 rounds) | **0.9997** | 1.0068 | 1.0011 | 2.34% |
| musl1336 | 1.0001 (17 rounds) | 0.9995 (17 rounds) | 1.0037 (19 rounds) | 1.0001 (19 rounds) | 1.0036 (21 rounds) | 1.0058 | 1.0043 (19 rounds) | 1.0036 (17 rounds) | **1.0026** | 1.0058 | 1.0000 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0068.
evidence result speed buster-cc sqlite3 within 1.0018
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0040
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0068
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0058
evidence input musl1336 704cedacf9b758d1

Compared: base `a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556` with the tree `917e50e15bf92fb557e400d3487b5bb2c386a3bd`, head `c4648fe28a2f7e009c068d60db7c0ec2b3f8e740` with the tree `7ac3bc9c97354aad54a0d4e03e162de52d2f839e`. The manifest `b5a9ed90cb9287a1` has the hashes of what was compared.
evidence base a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556 917e50e15bf92fb557e400d3487b5bb2c386a3bd
evidence head c4648fe28a2f7e009c068d60db7c0ec2b3f8e740 7ac3bc9c97354aad54a0d4e03e162de52d2f839e
evidence program base buster-cc+0 f0d328c5e2f01e49
evidence program base buster-cc+1056 56cde066560b70b6
evidence program base buster-cc+1584 4676374971af63e1
evidence program base buster-cc+2112 797acaf83c4c18e5
evidence program base buster-cc+2640 03ae3e49a5fcdbca
evidence program base buster-cc+3168 cf656cbd18113234
evidence program base buster-cc+3696 ddccd13fc6a0bcfa
evidence program base buster-cc+528 2ad6ca471fda710a
evidence program head buster-cc+0 59597e5a34484e20
evidence program head buster-cc+1056 002100e704bbf191
evidence program head buster-cc+1584 8ca6df9e0817b19a
evidence program head buster-cc+2112 40a08093ce98f24e
evidence program head buster-cc+2640 a65e12261d4cd9f5
evidence program head buster-cc+3168 ce470499b629f9f7
evidence program head buster-cc+3696 0611cdb008a58edf
evidence program head buster-cc+528 ee482a7c4d425329
evidence end

`buster-opt -O2`, head `8de1b57ec` over its base `3865fa028` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cd289dbd90226657`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0029 (17 rounds) | 0.9968 (17 rounds) | 1.0027 (19 rounds) | 1.0019 (17 rounds) | 1.0000 (17 rounds) | 1.0017 (17 rounds) | 1.0014 (15 rounds) | 1.0005 (15 rounds) | **1.0010** | 1.0029 | 0.9982 | 1.00% |
| shell | 1.0017 (21 rounds) | 0.9962 (19 rounds) | 1.0016 (21 rounds) | 0.9982 (19 rounds) | 0.9985 (21 rounds) | 1.0019 (21 rounds) | 1.0022 (17 rounds) | 0.9992 (17 rounds) | **0.9999** | 1.0022 | 1.0018 | 1.19% |

Within the 1% gate: the slowest placement reads 1.0029.
evidence result speed buster-opt sqlite3 within 1.0029
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0022
evidence input shell 3c93cce10b411fd2

Compared: base `3865fa0287eab816319ff75e690504184e3a9c2e` with the tree `88760dd9f23c3244c9390db207201ebbe7f3183b`, head `8de1b57ece88d223dce1c0f6b4e069349ec2266b` with the tree `9f00c678180b43fe5870e05f8c26b8797c913b97`. The manifest `cd289dbd90226657` has the hashes of what was compared.
evidence base 3865fa0287eab816319ff75e690504184e3a9c2e 88760dd9f23c3244c9390db207201ebbe7f3183b
evidence head 8de1b57ece88d223dce1c0f6b4e069349ec2266b 9f00c678180b43fe5870e05f8c26b8797c913b97
evidence program base buster-opt+0 6ffe57ea1b40b89b
evidence program base buster-opt+1056 67903c1192c67a4a
evidence program base buster-opt+1584 7d8be5c636665fe8
evidence program base buster-opt+2112 2a9bafc92b1a1d50
evidence program base buster-opt+2640 9f44924546f5f4d3
evidence program base buster-opt+3168 45b6e98d6b5808dc
evidence program base buster-opt+3696 1534344ed1c50a53
evidence program base buster-opt+528 4aa277b3fbac6a5f
evidence program head buster-opt+0 8b7b4941e3836b47
evidence program head buster-opt+1056 e97213ed1e2be9ed
evidence program head buster-opt+1584 9bfda64f31158b2e
evidence program head buster-opt+2112 5f31636aba7e52ab
evidence program head buster-opt+2640 1658a628f20e378a
evidence program head buster-opt+3168 e692dccbfa3ae203
evidence program head buster-opt+3696 f859b9fc09255b4b
evidence program head buster-opt+528 6ce2e807c717c3ef
evidence end

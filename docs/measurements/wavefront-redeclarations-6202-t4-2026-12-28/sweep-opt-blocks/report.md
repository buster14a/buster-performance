`buster-opt -O2`, head `103b3d077` over its base `0ec2b18bc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0786589e49a58a84`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0002 (19 rounds) | 1.0044 (19 rounds) | 0.9976 (17 rounds) | 0.9930 (15 rounds) | 0.9973 (15 rounds) | 1.0058 (23 rounds) | 0.9991 (15 rounds) | 0.9974 (15 rounds) | **0.9993** | 1.0058 | 1.0017 | 0.89% |
| shell | 1.0033 (19 rounds) | 1.0073 | 1.0059 (21 rounds) | 0.9955 (15 rounds) | 0.9987 (15 rounds) | 1.0077 | 0.9970 (15 rounds) | 1.0005 (17 rounds) | **1.0020** | 1.0077 | 0.9996 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0077.
evidence result speed buster-opt sqlite3 within 1.0058
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0077
evidence input shell 3c93cce10b411fd2

Compared: base `0ec2b18bcaa410b8c9efdd2763db800f3d24143b` with the tree `7b7bf7b65d7d094ac9a97b825230bd005fffb7b6`, head `103b3d07765fb64e82fe6358ee487b801f34339d` with the tree `38fb1771dacf44de6d68182989557566120173c0`. The manifest `0786589e49a58a84` has the hashes of what was compared.
evidence base 0ec2b18bcaa410b8c9efdd2763db800f3d24143b 7b7bf7b65d7d094ac9a97b825230bd005fffb7b6
evidence head 103b3d07765fb64e82fe6358ee487b801f34339d 38fb1771dacf44de6d68182989557566120173c0
evidence program base buster-opt+0 1b46bf09b555d8c5
evidence program base buster-opt+1056 0dbd0331ab7e5cd2
evidence program base buster-opt+1584 09b2e5227ee2a282
evidence program base buster-opt+2112 056da2246f458afa
evidence program base buster-opt+2640 04e415a4783460b9
evidence program base buster-opt+3168 c364236691fe4d9c
evidence program base buster-opt+3696 8a5a54adcc7008d5
evidence program base buster-opt+528 bc9770dc60342d79
evidence program head buster-opt+0 68996d30efaa27fe
evidence program head buster-opt+1056 e54aef17151bd207
evidence program head buster-opt+1584 97c94ec3b07b5575
evidence program head buster-opt+2112 1e888cd1a7f4f280
evidence program head buster-opt+2640 eb7c1cdf1945d89d
evidence program head buster-opt+3168 452cbcba78440cf1
evidence program head buster-opt+3696 0a0556f3acc974ff
evidence program head buster-opt+528 ec3a43e9c4e205fb
evidence end

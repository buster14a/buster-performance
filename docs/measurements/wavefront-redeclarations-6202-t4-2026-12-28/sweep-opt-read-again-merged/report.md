`buster-opt -O2`, head `050e9117b` over its base `98cde024a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `329d8bcf589abf30`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0007 (17 rounds) | 1.0018 (17 rounds) | 1.0045 (19 rounds) | 1.0040 (19 rounds) | 0.9974 (17 rounds) | 1.0062 (21 rounds) | 1.0085 | 0.9941 (15 rounds) | **1.0021** | 1.0085 | 0.9986 | 1.08% |
| shell | 0.9995 (19 rounds) | 1.0062 (23 rounds) | 1.0047 (19 rounds) | 1.0010 (19 rounds) | 0.9979 (19 rounds) | 0.9991 (21 rounds) | 1.0053 (17 rounds) | 0.9992 (17 rounds) | **1.0016** | 1.0062 | 0.9986 | 0.78% |

Within the 1% gate: the slowest placement reads 1.0085.
evidence result speed buster-opt sqlite3 within 1.0085
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0062
evidence input shell 3c93cce10b411fd2

Compared: base `98cde024a89ee319d89537cbf228a6869e1f7ff1` with the tree `91ce32e4ec7dbb668f881a8994aaf85789560884`, head `050e9117b9cfe11fd044aa13e3459f9e8c08a0a6` with the tree `030c3f735af42de8855f889c37c5599ec794623b`. The manifest `329d8bcf589abf30` has the hashes of what was compared.
evidence base 98cde024a89ee319d89537cbf228a6869e1f7ff1 91ce32e4ec7dbb668f881a8994aaf85789560884
evidence head 050e9117b9cfe11fd044aa13e3459f9e8c08a0a6 030c3f735af42de8855f889c37c5599ec794623b
evidence program base buster-opt+0 2a5569fec30f989d
evidence program base buster-opt+1056 81bb754eece60b3f
evidence program base buster-opt+1584 4196eaede3b9d21f
evidence program base buster-opt+2112 6d704cae5eca39e5
evidence program base buster-opt+2640 a1b2af7467129b24
evidence program base buster-opt+3168 f086adb27f4b6458
evidence program base buster-opt+3696 0bbc18da89535cfa
evidence program base buster-opt+528 1253a79e6889cdc7
evidence program head buster-opt+0 630216d538a3a660
evidence program head buster-opt+1056 08d134b74e9f5ef6
evidence program head buster-opt+1584 6be346900ff86abe
evidence program head buster-opt+2112 365460b925ee99bc
evidence program head buster-opt+2640 84fc7d4a56d82b34
evidence program head buster-opt+3168 7bbb40d4258ddf7e
evidence program head buster-opt+3696 f19b4eaab7b6b610
evidence program head buster-opt+528 22567a81bbde4dd4
evidence end

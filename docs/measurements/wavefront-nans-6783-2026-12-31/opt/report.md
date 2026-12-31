`buster-opt -O2`, head `a55ed8053` over its base `852594069` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f0eb91357acbe26b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0019 (15 rounds) | 1.0004 (15 rounds) | 1.0000 (15 rounds) | 1.0018 (15 rounds) | 0.9983 (15 rounds) | 0.9986 (15 rounds) | 0.9993 (15 rounds) | 1.0069 (23 rounds) | **1.0009** | 1.0069 | 1.0004 | 0.52% |
| shell | 0.9985 (17 rounds) | 0.9999 (15 rounds) | 0.9952 (15 rounds) | 1.0025 (15 rounds) | 0.9944 (15 rounds) | 1.0017 (15 rounds) | 0.9951 (15 rounds) | 1.0063 (19 rounds) | **0.9992** | 1.0063 | 1.0010 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0069.
evidence result speed buster-opt sqlite3 within 1.0069
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0063
evidence input shell 3c93cce10b411fd2

Compared: base `8525940699526326696df5d6b7d620a9ca5e2d2c` with the tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`, head `a55ed8053bc5a5961b445a7ad58060e18ef7bea2` with the tree `6f5848f3c43517b5691291076562b56bbacdbfef`. The manifest `f0eb91357acbe26b` has the hashes of what was compared.
evidence base 8525940699526326696df5d6b7d620a9ca5e2d2c ad07b1dd2593846c94f51604fbe8ab9c9b94e23b
evidence head a55ed8053bc5a5961b445a7ad58060e18ef7bea2 6f5848f3c43517b5691291076562b56bbacdbfef
evidence program base buster-opt+0 f820eadf5f57a03b
evidence program base buster-opt+1056 5978bc7fbf287ddd
evidence program base buster-opt+1584 191e2ec869cfff63
evidence program base buster-opt+2112 ddb6b257f8993bf8
evidence program base buster-opt+2640 836c2db0fe220b18
evidence program base buster-opt+3168 a9dce0c8693c121a
evidence program base buster-opt+3696 ab41cb9de96a8b91
evidence program base buster-opt+528 a78812d2cf53ff4b
evidence program head buster-opt+0 2fd712313cef95dc
evidence program head buster-opt+1056 8796cd602899c7d4
evidence program head buster-opt+1584 457a396a6ca69c5f
evidence program head buster-opt+2112 4e50dad1563af175
evidence program head buster-opt+2640 4cdc78c7140146aa
evidence program head buster-opt+3168 2411dbc1b99022f6
evidence program head buster-opt+3696 82f5edbb4a73187d
evidence program head buster-opt+528 005a761b0e890b84
evidence end

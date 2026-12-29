`buster-opt -O2`, head `21345d604` over its base `1bdb438aa` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7fac9b2733215e29`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1648 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0052 (19 rounds) | 1.0045 (17 rounds) | 1.0088 | 1.0075 | 1.0049 (19 rounds) | 1.0056 (19 rounds) | 1.0072 | 1.0072 | **1.0064** | 1.0088 | 1.0002 | 0.85% |
| shell | 1.0059 (21 rounds) | 1.0043 (17 rounds) | 1.0077 | 1.0065 (23 rounds) | 1.0073 | 1.0038 (17 rounds) | 1.0054 (21 rounds) | 1.0055 (21 rounds) | **1.0058** | 1.0077 | 0.9994 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0088.
evidence result speed buster-opt sqlite3 within 1.0088
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0077
evidence input shell 3c93cce10b411fd2

Compared: base `1bdb438aa7c05f66800de37a23d589bd9cc3a8b2` with the tree `70bf4393951fd5be11a5fb63fb966db1c98494a4`, head `21345d6044157a44444db96c7e8b9b62bd014863` with the tree `d830c118f4a9e2232a9b746fe208dfe483e3d4c3`. The manifest `7fac9b2733215e29` has the hashes of what was compared.
evidence base 1bdb438aa7c05f66800de37a23d589bd9cc3a8b2 70bf4393951fd5be11a5fb63fb966db1c98494a4
evidence head 21345d6044157a44444db96c7e8b9b62bd014863 d830c118f4a9e2232a9b746fe208dfe483e3d4c3
evidence program base buster-opt+0 0510dafb5586ee76
evidence program base buster-opt+1056 b7551d4a2d2f1db2
evidence program base buster-opt+1648 d70da85dd596085b
evidence program base buster-opt+2112 34ebce4e053ca5e5
evidence program base buster-opt+2640 29199047e7e66208
evidence program base buster-opt+3168 8d6c6052e5d9059d
evidence program base buster-opt+3696 98c1271774ed268d
evidence program base buster-opt+528 1834c09c6d1ce957
evidence program head buster-opt+0 835e9fdcc49aa0db
evidence program head buster-opt+1056 6e0f8cfd1e1a31b5
evidence program head buster-opt+1648 7d3e542f250a9a74
evidence program head buster-opt+2112 3ea8cd8caaff6895
evidence program head buster-opt+2640 d03e43405b380ed7
evidence program head buster-opt+3168 6f6879ea88a7f0cb
evidence program head buster-opt+3696 2393fbc3e63fe4e0
evidence program head buster-opt+528 33529f5987c73f51
evidence end

`buster-opt -O2`, head `20309137b` over its base `02fd8c2d1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7ced7770d8ca16d1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 (15 rounds) | 1.0052 (17 rounds) | 1.0014 (21 rounds) | 1.0011 (15 rounds) | 0.9981 (15 rounds) | 1.0039 (15 rounds) | 1.0022 (17 rounds) | 0.9958 (15 rounds) | **1.0011** | 1.0052 | 1.0014 | 0.71% |
| shell | 1.0009 (17 rounds) | 1.0025 (15 rounds) | 1.0025 (15 rounds) | 1.0009 (17 rounds) | 1.0027 (15 rounds) | 0.9992 (17 rounds) | 1.0011 (17 rounds) | 0.9973 (15 rounds) | **1.0009** | 1.0027 | 1.0007 | 0.60% |
| lua33 | 1.0060 (19 rounds) | 1.0072 (21 rounds) | 1.0016 (17 rounds) | 1.0013 (15 rounds) | 0.9990 (15 rounds) | 1.0042 (17 rounds) | 0.9994 (15 rounds) | 0.9946 (15 rounds) | **1.0017** | 1.0072 | 0.9989 | 1.20% |
| musl1336 | 1.0023 (17 rounds) | 0.9990 (19 rounds) | 1.0089 | 1.0006 (17 rounds) | 1.0007 (17 rounds) | 0.9884 (17 rounds) | 0.9943 (15 rounds) | 0.9952 (15 rounds) | **0.9987** | 1.0089 | 1.0014 | 1.14% |
| ctest220 | 1.0071 | 1.0008 (21 rounds) | 1.0035 (19 rounds) | 1.0012 (19 rounds) | 0.9956 (17 rounds) | 1.0097 | 1.0002 (19 rounds) | 1.0075 | **1.0032** | 1.0097 | 1.0010 | 1.21% |

Within the 1% gate: the slowest placement reads 1.0097.
evidence result speed buster-opt sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0027
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0072
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0089
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0097
evidence input ctest220 0b1828ccf6750458

Compared: base `02fd8c2d154d92bb54c266b34091fea46ef7d20b` with the tree `9d8da12edb4e76f56cc63659482a2cd0fdb00d96`, head `20309137b46ec3c77c1caa8ca47c492811c0cfe4` with the tree `fbacd4a4b789b681889d0915970f385aada78801`. The manifest `7ced7770d8ca16d1` has the hashes of what was compared.
evidence base 02fd8c2d154d92bb54c266b34091fea46ef7d20b 9d8da12edb4e76f56cc63659482a2cd0fdb00d96
evidence head 20309137b46ec3c77c1caa8ca47c492811c0cfe4 fbacd4a4b789b681889d0915970f385aada78801
evidence program base buster-opt+0 ff396bd73e73525c
evidence program base buster-opt+1056 fda3881b29be07c5
evidence program base buster-opt+1584 9d758d30dfcbd41a
evidence program base buster-opt+2112 85ea21fe97229109
evidence program base buster-opt+2640 eb821cc886a857c6
evidence program base buster-opt+3168 4133eb5b93c71efb
evidence program base buster-opt+3696 8800434527e01d64
evidence program base buster-opt+528 82c23e8bc11665f7
evidence program head buster-opt+0 c446fd3c6ae2bcef
evidence program head buster-opt+1056 0e3e52c6fb6c6a6b
evidence program head buster-opt+1584 da753422e1498306
evidence program head buster-opt+2112 68c8f185f829018b
evidence program head buster-opt+2640 511dd2616b4437e6
evidence program head buster-opt+3168 468898af3c7ab490
evidence program head buster-opt+3696 d01dc06115eb53c2
evidence program head buster-opt+528 2676d5e510d007b5
evidence end

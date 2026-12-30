`buster-cc`, head `7de329cad` over its base `ef7f31cd4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b26cac54487bc2b4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9936 (19 rounds) | 1.0065 | 1.0012 (19 rounds) | 1.0032 (19 rounds) | 1.0020 (17 rounds) | 0.9990 (17 rounds) | 0.9983 (19 rounds) | 1.0020 (19 rounds) | **1.0007** | 1.0065 | 0.9999 | 1.94% |
| shell | 0.9969 (17 rounds) | 0.9996 (17 rounds) | 0.9987 (17 rounds) | 1.0003 (17 rounds) | 1.0051 (19 rounds) | 0.9948 (17 rounds) | 1.0006 (17 rounds) | 0.9996 (17 rounds) | **0.9994** | 1.0051 | 1.0016 | 1.39% |
| lua33 | 1.0038 (17 rounds) | 0.9979 (15 rounds) | 1.0037 (17 rounds) | 0.9984 (15 rounds) | 1.0076 | 1.0010 (15 rounds) | 0.9992 (17 rounds) | 1.0047 (19 rounds) | **1.0020** | 1.0076 | 1.0011 | 0.66% |
| musl1336 | 1.0026 (15 rounds) | 1.0008 (15 rounds) | 0.9986 (17 rounds) | 1.0014 (15 rounds) | 1.0073 (23 rounds) | 1.0059 (19 rounds) | 1.0044 (15 rounds) | 1.0084 | **1.0037** | 1.0084 | 0.9997 | 0.89% |

Within the 1% gate: the slowest placement reads 1.0084.
evidence result speed buster-cc sqlite3 within 1.0065
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0051
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0076
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0084
evidence input musl1336 704cedacf9b758d1

Compared: base `ef7f31cd4abc5ad3e8ae19958656be59cc1cea79` with the tree `937d3ee0c56e1b19f3991d6299384ed618b77fa5`, head `7de329cad9c1bfac9d1c472e5e5439414e7d48b8` with the tree `9d55976d7822d936f569428f893620ca6317f982`. The manifest `b26cac54487bc2b4` has the hashes of what was compared.
evidence base ef7f31cd4abc5ad3e8ae19958656be59cc1cea79 937d3ee0c56e1b19f3991d6299384ed618b77fa5
evidence head 7de329cad9c1bfac9d1c472e5e5439414e7d48b8 9d55976d7822d936f569428f893620ca6317f982
evidence program base buster-cc+0 0fb5a26d85a747f0
evidence program base buster-cc+1056 1d7a82a3c03266dd
evidence program base buster-cc+1584 b42df9a6e539420a
evidence program base buster-cc+2112 721f1a2b72f12b5f
evidence program base buster-cc+2640 f1852c1af7942e89
evidence program base buster-cc+3168 398fa8734cd96844
evidence program base buster-cc+3696 026c8fb1dba90440
evidence program base buster-cc+528 5bc5218bf98d1dc3
evidence program head buster-cc+0 6d79a3f9003edec4
evidence program head buster-cc+1056 8111814a13c974d5
evidence program head buster-cc+1584 9d221b38de18ab9e
evidence program head buster-cc+2112 e6c03e21a9c0fb73
evidence program head buster-cc+2640 71e51f813537a72f
evidence program head buster-cc+3168 1c24d21c81a48adc
evidence program head buster-cc+3696 883646acac107710
evidence program head buster-cc+528 577149f61062d406
evidence end

`buster-opt -O2`, head `53f57875b` over its base `bf6e5c289` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `24e5d3566f8a2ed1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0021 (15 rounds) | 0.9974 (15 rounds) | 0.9953 (15 rounds) | 0.9973 (17 rounds) | 0.9992 (15 rounds) | 1.0000 (15 rounds) | 1.0003 (15 rounds) | 0.9966 (15 rounds) | **0.9985** | 1.0021 | 0.9999 | 1.34% |
| shell | 0.9986 (17 rounds) | 0.9983 (15 rounds) | 0.9985 (17 rounds) | 1.0061 (21 rounds) | 1.0052 (19 rounds) | 0.9965 (17 rounds) | 1.0004 (15 rounds) | 0.9955 (15 rounds) | **0.9999** | 1.0061 | 1.0006 | 1.56% |
| lua33 | 0.9973 (15 rounds) | 1.0026 (15 rounds) | 0.9996 (15 rounds) | 1.0012 (17 rounds) | 0.9999 (17 rounds) | 0.9968 (15 rounds) | 1.0001 (15 rounds) | 1.0028 (13 rounds) | **1.0000** | 1.0028 | 1.0002 | 1.46% |
| musl1336 | 0.9940 (17 rounds) | 0.9963 (19 rounds) | 0.9995 (17 rounds) | 1.0051 (19 rounds) | 0.9920 (17 rounds) | 1.0020 (15 rounds) | 0.9942 (17 rounds) | 0.9921 (17 rounds) | **0.9969** | 1.0051 | 1.0036 | 3.70% |
| ctest220 | 0.9996 (19 rounds) | 0.9978 (19 rounds) | 1.0040 (17 rounds) | 0.9921 (19 rounds) | 1.0016 (19 rounds) | 1.0012 (19 rounds) | 0.9985 (21 rounds) | 1.0000 (19 rounds) | **0.9994** | 1.0040 | 1.0019 | 2.48% |

Within the 1% gate: the slowest placement reads 1.0061.
evidence result speed buster-opt sqlite3 within 1.0021
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0061
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0028
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0051
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0040
evidence input ctest220 0b1828ccf6750458

Compared: base `bf6e5c28942cde1d602ffe3dda21598f42f82cbd` with the tree `1535b85feaefa3778197f1ab4caa46a50cfd263e`, head `53f57875b467d9d0b173a3996547a73f055b9939` with the tree `e96dabda3a8e77c64c263675204737a0dd330ea4`. The manifest `24e5d3566f8a2ed1` has the hashes of what was compared.
evidence base bf6e5c28942cde1d602ffe3dda21598f42f82cbd 1535b85feaefa3778197f1ab4caa46a50cfd263e
evidence head 53f57875b467d9d0b173a3996547a73f055b9939 e96dabda3a8e77c64c263675204737a0dd330ea4
evidence program base buster-opt+0 2819ea6a6db64621
evidence program base buster-opt+1056 5e43b9dd6690f585
evidence program base buster-opt+1584 86337f88c233da25
evidence program base buster-opt+2112 4486634345843bb8
evidence program base buster-opt+2640 36bdfcec51ba101b
evidence program base buster-opt+3168 ea80097263b5fc97
evidence program base buster-opt+3696 df1126f5f8e3c229
evidence program base buster-opt+528 3a76d4f6059c9acf
evidence program head buster-opt+0 3fad43fd43b5edc2
evidence program head buster-opt+1056 bdbfd40a965e9078
evidence program head buster-opt+1584 a1a1ce8171d235f7
evidence program head buster-opt+2112 26f23661dc3e1161
evidence program head buster-opt+2640 7305615e51f61b7e
evidence program head buster-opt+3168 2beddd5ffa7fe943
evidence program head buster-opt+3696 9d49d4be95e80d1c
evidence program head buster-opt+528 c2a4208169cfafc0
evidence end

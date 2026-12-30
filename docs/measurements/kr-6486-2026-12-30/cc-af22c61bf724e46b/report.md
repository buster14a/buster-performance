`buster-cc`, head `c00a15b25` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `af22c61bf724e46b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9983 (17 rounds) | 0.9983 (17 rounds) | 0.9988 (17 rounds) | 0.9982 (17 rounds) | 1.0042 (19 rounds) | 0.9984 (17 rounds) | 1.0008 (17 rounds) | 0.9958 (17 rounds) | **0.9991** | 1.0042 | 1.0006 | 1.20% |
| shell | 0.9921 (17 rounds) | 1.0021 (17 rounds) | 1.0001 (17 rounds) | 0.9973 (17 rounds) | 1.0036 (17 rounds) | 1.0004 (17 rounds) | 0.9986 (17 rounds) | 0.9961 (17 rounds) | **0.9988** | 1.0036 | 1.0048 | 1.54% |

Within the 1% gate: the slowest placement reads 1.0042.
evidence result speed buster-cc sqlite3 within 1.0042
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0036
evidence input shell 3c93cce10b411fd2

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `c00a15b25ab69157dcd9db887f65b049a477a4b5` with the tree `12effbd5b425d72aec4ff1f4bc562edbcab95dee`. The manifest `af22c61bf724e46b` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head c00a15b25ab69157dcd9db887f65b049a477a4b5 12effbd5b425d72aec4ff1f4bc562edbcab95dee
evidence program base buster-cc+0 ea7796146989fac0
evidence program base buster-cc+1056 74aa64ba8dbe3761
evidence program base buster-cc+1584 6551a69bced9e361
evidence program base buster-cc+2112 ad4c7149dcda8155
evidence program base buster-cc+2640 96d58d38da4980c6
evidence program base buster-cc+3168 68a7d1a8b7e15e5c
evidence program base buster-cc+3696 c581b8c05790a1e1
evidence program base buster-cc+528 c0257fe4b362d231
evidence program head buster-cc+0 1709e08e55fbe9c7
evidence program head buster-cc+1056 8c853b2d1b67a123
evidence program head buster-cc+1584 29eef5dcb50e86b1
evidence program head buster-cc+2112 b941d94c82d8eb26
evidence program head buster-cc+2640 975456ec78adedc6
evidence program head buster-cc+3168 67055b6ef00f56a7
evidence program head buster-cc+3696 205f11096d8a40f9
evidence program head buster-cc+528 9044916b69cfda9d
evidence end

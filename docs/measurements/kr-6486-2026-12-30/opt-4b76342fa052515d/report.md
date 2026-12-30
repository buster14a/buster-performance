`buster-opt -O2`, head `c00a15b25` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4b76342fa052515d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9970 (15 rounds) | 0.9986 (13 rounds) | 1.0000 (15 rounds) | 1.0000 (15 rounds) | 1.0011 (13 rounds) | 1.0034 (19 rounds) | 0.9971 (21 rounds) | 0.9975 (17 rounds) | **0.9993** | 1.0034 | 1.0001 | 1.13% |
| shell | 0.9999 (15 rounds) | 1.0033 (17 rounds) | 0.9997 (15 rounds) | 0.9985 (15 rounds) | 0.9985 (15 rounds) | 0.9963 (19 rounds) | 1.0008 (17 rounds) | 0.9995 (19 rounds) | **0.9996** | 1.0033 | 0.9998 | 0.70% |

Within the 1% gate: the slowest placement reads 1.0034.
evidence result speed buster-opt sqlite3 within 1.0034
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0033
evidence input shell 3c93cce10b411fd2

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `c00a15b25ab69157dcd9db887f65b049a477a4b5` with the tree `12effbd5b425d72aec4ff1f4bc562edbcab95dee`. The manifest `4b76342fa052515d` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head c00a15b25ab69157dcd9db887f65b049a477a4b5 12effbd5b425d72aec4ff1f4bc562edbcab95dee
evidence program base buster-opt+0 f69f1f404368373c
evidence program base buster-opt+1056 e28278769d815f5c
evidence program base buster-opt+1584 9622e6a9f17ce24d
evidence program base buster-opt+2112 83772096011cb0ff
evidence program base buster-opt+2640 7fec8b50d14e1ae4
evidence program base buster-opt+3168 588804000aca13bc
evidence program base buster-opt+3696 8193ac19c7408846
evidence program base buster-opt+528 763faebbc0a56763
evidence program head buster-opt+0 5b3d33349b87dbee
evidence program head buster-opt+1056 ad85e3b0eb4cac83
evidence program head buster-opt+1584 3ce1e6e44a5dab2f
evidence program head buster-opt+2112 c305509575f0bb56
evidence program head buster-opt+2640 4633fb80bfc0b638
evidence program head buster-opt+3168 ee51dc2caf5551be
evidence program head buster-opt+3696 4d8a93ad3d8e7812
evidence program head buster-opt+528 5ed1c6d54c00bd70
evidence end

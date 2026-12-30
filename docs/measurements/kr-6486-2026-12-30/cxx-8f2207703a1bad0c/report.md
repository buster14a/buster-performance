`buster-cxx`, head `c00a15b25` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8f2207703a1bad0c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9990 (19 rounds) | 1.0002 (21 rounds) | 1.0021 (19 rounds) | 0.9995 (21 rounds) | 0.9999 (19 rounds) | 0.9979 (21 rounds) | 1.0010 (17 rounds) | 1.0003 (17 rounds) | **1.0000** | 1.0021 | 1.0006 | 0.75% |

Within the 1% gate: the slowest placement reads 1.0021.
evidence result speed buster-cxx headers within 1.0021

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `c00a15b25ab69157dcd9db887f65b049a477a4b5` with the tree `12effbd5b425d72aec4ff1f4bc562edbcab95dee`. The manifest `8f2207703a1bad0c` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head c00a15b25ab69157dcd9db887f65b049a477a4b5 12effbd5b425d72aec4ff1f4bc562edbcab95dee
evidence program base buster-cxx+0 f88ef76391860819
evidence program base buster-cxx+1056 5b5765c00045080f
evidence program base buster-cxx+1584 d3cb423224d012b6
evidence program base buster-cxx+2112 79b57da951471723
evidence program base buster-cxx+2640 8e845509c38da364
evidence program base buster-cxx+3168 e8c6e78f38931e35
evidence program base buster-cxx+3696 7a2cca04ca477ca7
evidence program base buster-cxx+528 ee9d62ec04271741
evidence program head buster-cxx+0 f88ef76391860819
evidence program head buster-cxx+1056 5b5765c00045080f
evidence program head buster-cxx+1584 d3cb423224d012b6
evidence program head buster-cxx+2112 79b57da951471723
evidence program head buster-cxx+2640 8e845509c38da364
evidence program head buster-cxx+3168 e8c6e78f38931e35
evidence program head buster-cxx+3696 7a2cca04ca477ca7
evidence program head buster-cxx+528 ee9d62ec04271741
evidence end

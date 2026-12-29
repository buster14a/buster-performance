`buster-opt -O2`, head `49be18325` over its base `e896d92e6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `231c220acaf61323`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0031 (15 rounds) | 1.0058 (17 rounds) | 1.0049 (17 rounds) | 1.0041 (15 rounds) | 0.9975 (15 rounds) | 0.9999 (15 rounds) | 1.0079 | 1.0065 (21 rounds) | **1.0037** | 1.0079 | 0.9996 | 0.63% |
| shell | 1.0021 (17 rounds) | 0.9997 (15 rounds) | 0.9986 (15 rounds) | 1.0036 (15 rounds) | 1.0013 (15 rounds) | 1.0055 (19 rounds) | 1.0037 (17 rounds) | 1.0065 (23 rounds) | **1.0026** | 1.0065 | 0.9998 | 0.56% |
| lua33 | 1.0024 (15 rounds) | 0.9973 (15 rounds) | 1.0043 (15 rounds) | 1.0034 (15 rounds) | 1.0017 (15 rounds) | 0.9982 (13 rounds) | 1.0077 | 1.0056 (19 rounds) | **1.0026** | 1.0077 | 0.9998 | 0.87% |

Within the 1% gate: the slowest placement reads 1.0079.
evidence result speed buster-opt sqlite3 within 1.0079
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0065
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0077
evidence input lua33 ae759aa057977678

Compared: base `e896d92e6344624a96eea835fe9433846df343f3` with the tree `c7b90a4fc749188568722cd3ac20d35370a4d396`, head `49be18325726aa9af310fbd9a8e27e179cf9c0a4` with the tree `5077e561568ca4f5c7361c0c5c99a58dec897401`. The manifest `231c220acaf61323` has the hashes of what was compared.
evidence base e896d92e6344624a96eea835fe9433846df343f3 c7b90a4fc749188568722cd3ac20d35370a4d396
evidence head 49be18325726aa9af310fbd9a8e27e179cf9c0a4 5077e561568ca4f5c7361c0c5c99a58dec897401
evidence program base buster-opt+0 583cb59d3bf982c2
evidence program base buster-opt+1056 cf15a8d2c1172fa4
evidence program base buster-opt+1584 f54a729d367ab6b1
evidence program base buster-opt+2112 8821b5b75bb12ecb
evidence program base buster-opt+2640 8e94973334b51ce1
evidence program base buster-opt+3168 0e9836d9871aae92
evidence program base buster-opt+3696 5a2feacde099f04a
evidence program base buster-opt+528 50ef7d8faf6e3be9
evidence program head buster-opt+0 3c694ae3fb57f702
evidence program head buster-opt+1056 1f573996e1d5e27e
evidence program head buster-opt+1584 a233c5e7354339d5
evidence program head buster-opt+2112 7082980361d61625
evidence program head buster-opt+2640 aa914511ae250b2d
evidence program head buster-opt+3168 2594ed4d64b7d2b3
evidence program head buster-opt+3696 71c1f9a69d138b95
evidence program head buster-opt+528 d221f81180177477
evidence end

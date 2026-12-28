`buster-cc`, head `4a4ff8826` over its base `9c1d795e1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `00faa5434f0c811c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 (15 rounds) | 0.9992 (first 1.0102) | 0.9988 (17 rounds) | 0.9984 (17 rounds) | 1.0021 (19 rounds) | 1.0005 (15 rounds) | 1.0012 (15 rounds) | 0.9987 (19 rounds) | **1.0000** | 1.0021 | 0.9993 | 1.06% |
| shell | 1.0006 (17 rounds) | 1.0019 (19 rounds) | 0.9995 (19 rounds) | 0.9995 (19 rounds) | 1.0010 (17 rounds) | 1.0046 (19 rounds) | 1.0005 (17 rounds) | 0.9968 (17 rounds) | **1.0006** | 1.0046 | 1.0014 | 0.61% |
| lua33 | 1.0025 (19 rounds) | 1.0076 | 0.9998 (17 rounds) | 0.9943 (17 rounds) | 0.9985 (17 rounds) | 1.0070 (23 rounds) | 1.0033 (17 rounds) | 0.9964 (15 rounds) | **1.0012** | 1.0076 | 1.0002 | 0.56% |
| musl1336 | 1.0089 (first 1.0122) | 1.0098 | 1.0042 (19 rounds) | 1.0027 (17 rounds) | 1.0039 (15 rounds) | 1.0080 | 1.0084 | 1.0027 (15 rounds) | **1.0061** | 1.0098 | 1.0002 | 0.69% |
| ctest220 | 1.0098 | 1.0065 (first 1.0113) | 1.0015 (19 rounds) | 1.0027 (21 rounds) | 1.0074 | 1.0023 (19 rounds) | 1.0049 (first 1.0118) | 1.0031 | **1.0048** | 1.0098 | 1.0039 | 0.72% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p528 | 0.9992 | 0.9996 | 0.38% |
| musl1336 at p0 | 1.0089 | 1.0003 | 1.06% |
| ctest220 at p528 | 1.0065 | 1.0056 | 1.09% |
| ctest220 at p3168 | 1.0049 | 1.0029 | 0.61% |

Within the 1% gate: the slowest placement reads 1.0098.
evidence result speed buster-cc sqlite3 within 1.0021
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0046
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0076
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0098
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0098
evidence input ctest220 0b1828ccf6750458

Compared: base `9c1d795e17b4ed044c18bc1cb3cfe74e268b2f9a` with the tree `5b7da3a0aa2e3efb65423e78cdb0af3ec867b93d`, head `4a4ff88265ca9a8f8f5eaf3659d6ce83b720df12` with the tree `eb6f8c1a30363c505449fa74b2106105721cab07`. The manifest `00faa5434f0c811c` has the hashes of what was compared.
evidence base 9c1d795e17b4ed044c18bc1cb3cfe74e268b2f9a 5b7da3a0aa2e3efb65423e78cdb0af3ec867b93d
evidence head 4a4ff88265ca9a8f8f5eaf3659d6ce83b720df12 eb6f8c1a30363c505449fa74b2106105721cab07
evidence program base buster-cc+0 c50e73f72edb89c1
evidence program base buster-cc+1056 6e02c69a61784400
evidence program base buster-cc+1584 86c5f0f38810dee8
evidence program base buster-cc+2112 e61f98d199795771
evidence program base buster-cc+2640 45aba4889603477e
evidence program base buster-cc+3168 2e1f93837427b7f0
evidence program base buster-cc+3696 f4ca611ba194e455
evidence program base buster-cc+528 16fdd7665933303d
evidence program head buster-cc+0 696614df6d36412c
evidence program head buster-cc+1056 b37ebef8adccf407
evidence program head buster-cc+1584 ea992ad9ade78408
evidence program head buster-cc+2112 b5b06fa7a11f2be6
evidence program head buster-cc+2640 438d60ea259eaf10
evidence program head buster-cc+3168 c2ad09c19ee3b09a
evidence program head buster-cc+3696 d694dcb1ff60001c
evidence program head buster-cc+528 db6e0252a779d8aa
evidence end

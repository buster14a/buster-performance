`buster-cc`, head `ac52e07e3` over its base `c9adeb9f2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3be5ca4a4d5a4524`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0039 (17 rounds) | 1.0044 (17 rounds) | 1.0052 (19 rounds) | 1.0031 (15 rounds) | 1.0043 (17 rounds) | 1.0066 (23 rounds) | 1.0048 (19 rounds) | 1.0062 (first 1.0102) | **1.0048** | 1.0066 | 1.0011 | 0.82% |
| shell | 1.0014 (17 rounds) | 1.0004 (15 rounds) | 1.0028 (15 rounds) | 1.0011 (15 rounds) | 1.0057 (19 rounds) | 1.0052 (19 rounds) | 1.0006 (17 rounds) | 1.0039 (19 rounds) | **1.0026** | 1.0057 | 1.0041 | 1.23% |
| lua33 | 1.0045 (19 rounds) | 1.0053 (19 rounds) | 1.0007 (15 rounds) | 1.0040 (15 rounds) | 1.0016 (15 rounds) | 1.0028 (15 rounds) | 1.0023 (17 rounds) | 1.0062 (21 rounds) | **1.0034** | 1.0062 | 1.0015 | 0.95% |
| musl1336 | 1.0068 (21 rounds) | 1.0077 | 1.0012 (15 rounds) | 1.0043 (15 rounds) | 1.0077 | 1.0038 (19 rounds) | 0.9997 (15 rounds) | 1.0083 (first 1.0108) | **1.0049** | 1.0083 | 1.0007 | 0.84% |
| ctest220 | 0.9919 (21 rounds) | 0.9933 (21 rounds) | 0.9901 (21 rounds) | 0.9905 (21 rounds) | 0.9926 (21 rounds) | 0.9912 (21 rounds) | 0.9896 (19 rounds) | 0.9922 (21 rounds) | **0.9914** | 0.9933 | 1.0099 | 1.78% |
| raddbg | 1.0011 (13 rounds) | 0.9984 (13 rounds) | 1.0019 (13 rounds) | 0.9985 (15 rounds) | 1.0009 (15 rounds) | 1.0008 (15 rounds) | 1.0014 (15 rounds) | 1.0024 (15 rounds) | **1.0007** | 1.0024 | 1.0003 | 0.83% |
| radbin | 1.0011 (15 rounds) | 1.0003 (15 rounds) | 1.0030 (13 rounds) | 0.9973 (15 rounds) | 1.0049 (15 rounds) | 0.9998 (17 rounds) | 1.0052 (19 rounds) | 1.0037 (15 rounds) | **1.0019** | 1.0052 | 1.0019 | 0.87% |
| lnk | 1.0080 | 1.0061 (19 rounds) | 1.0077 (first 1.0105) | 1.0058 (21 rounds) | 1.0076 | 1.0071 (23 rounds) | 1.0091 | 1.0082 | **1.0074** | 1.0091 | 1.0002 | 0.87% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p3696 | 1.0062 | 0.9999 | 0.79% |
| musl1336 at p3696 | 1.0083 | 1.0007 | 0.62% |
| lnk at p1056 | 1.0077 | 1.0004 | 0.39% |

Within the 1% gate: the slowest placement reads 1.0091.
evidence result speed buster-cc sqlite3 within 1.0066
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0057
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0062
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0083
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 0.9933
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-cc raddbg within 1.0024
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-cc radbin within 1.0052
evidence input radbin a214c91250be11b5
evidence result speed buster-cc lnk within 1.0091
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `c9adeb9f2c1f3def845899feedc1a13e6240c6c9` with the tree `402506a04786e410a07c3542674b1b97892f545f`, head `ac52e07e3a4cff538533e79e7edf77ee4217f731` with the tree `9f3844b542658e6712a9702e11cccdbb8092f9b1`. The manifest `3be5ca4a4d5a4524` has the hashes of what was compared.
evidence base c9adeb9f2c1f3def845899feedc1a13e6240c6c9 402506a04786e410a07c3542674b1b97892f545f
evidence head ac52e07e3a4cff538533e79e7edf77ee4217f731 9f3844b542658e6712a9702e11cccdbb8092f9b1
evidence program base buster-cc+0 48e54a6fbd2bf7d2
evidence program base buster-cc+1056 67c632b0ce2b7868
evidence program base buster-cc+1584 cfdf0e9f0d12a662
evidence program base buster-cc+2112 9c32f3052e78e053
evidence program base buster-cc+2640 a191a02b682ce7f0
evidence program base buster-cc+3168 7f19c5e2e7ffb039
evidence program base buster-cc+3696 7dfb2bf75e4c65c1
evidence program base buster-cc+528 aabfc18c290fa1de
evidence program head buster-cc+0 d6684620305879a1
evidence program head buster-cc+1056 42ac0be40fe69759
evidence program head buster-cc+1584 58a3cc7cae697655
evidence program head buster-cc+2112 cb71a5fc9d94c0bf
evidence program head buster-cc+2640 0ea9c1eededd9656
evidence program head buster-cc+3168 2a4975a7beb56471
evidence program head buster-cc+3696 5f4f06be33920b06
evidence program head buster-cc+528 dc9f5a58bb413766
evidence end

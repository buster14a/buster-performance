`buster-cc`, head `dd1a7b4b6` over its base `9484ea1fc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `876bb6306c41fe59`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0040 (17 rounds) | 1.0000 (15 rounds) | 1.0030 (15 rounds) | 1.0061 (21 rounds) | 1.0072 | 1.0042 (17 rounds) | 1.0014 (15 rounds) | 1.0001 (19 rounds) | **1.0032** | 1.0072 | 1.0001 | 0.39% |
| shell | 1.0020 (17 rounds) | 1.0014 (17 rounds) | 1.0018 (15 rounds) | 1.0005 (17 rounds) | 1.0043 (19 rounds) | 1.0027 (17 rounds) | 0.9993 (17 rounds) | 1.0005 (17 rounds) | **1.0016** | 1.0043 | 1.0006 | 1.33% |
| lua33 | 1.0013 (15 rounds) | 0.9988 (15 rounds) | 0.9993 (15 rounds) | 1.0097 | 1.0015 (15 rounds) | 1.0016 (15 rounds) | 0.9996 (15 rounds) | 1.0035 (15 rounds) | **1.0019** | 1.0097 | 1.0000 | 0.85% |
| musl1336 | 1.0067 (23 rounds) | 1.0021 (15 rounds) | 1.0023 (15 rounds) | 1.0034 (17 rounds) | 1.0034 (17 rounds) | 1.0081 | 1.0043 (19 rounds) | 1.0034 (17 rounds) | **1.0042** | 1.0081 | 1.0000 | 0.70% |
| ctest220 | 1.0080 | 1.0016 (19 rounds) | 1.0044 (21 rounds) | 1.0091 (first 1.0103) | 1.0011 (19 rounds) | 1.0042 (19 rounds) | 1.0082 | 1.0073 | **1.0055** | 1.0091 | 1.0064 | 1.01% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p1584 | 1.0091 | 1.0082 | 1.09% |

Within the 1% gate: the slowest placement reads 1.0097.
evidence result speed buster-cc sqlite3 within 1.0072
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0043
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0097
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0081
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0091
evidence input ctest220 0b1828ccf6750458

Compared: base `9484ea1fca1580fad62047b2f4e4bd0fb643bb53` with the tree `67694575c2bb094ee850da7c9e6d81a8411f0bd6`, head `dd1a7b4b60441b0dc71b03c441580ed07eeb1f74` with the tree `b7c5d16df33a4e8fae94ccb8cb95ca46b56e38a4`. The manifest `876bb6306c41fe59` has the hashes of what was compared.
evidence base 9484ea1fca1580fad62047b2f4e4bd0fb643bb53 67694575c2bb094ee850da7c9e6d81a8411f0bd6
evidence head dd1a7b4b60441b0dc71b03c441580ed07eeb1f74 b7c5d16df33a4e8fae94ccb8cb95ca46b56e38a4
evidence program base buster-cc+0 d888b1fa71b474ae
evidence program base buster-cc+1056 3563794c1498b4c3
evidence program base buster-cc+1584 bf5ba2c9c4a12eb5
evidence program base buster-cc+2112 509d963bbfe09bc3
evidence program base buster-cc+2640 69e441921e852166
evidence program base buster-cc+3168 51c04b905dd89d01
evidence program base buster-cc+3696 30c8375ff1a23062
evidence program base buster-cc+528 3946d9f89c41ee1a
evidence program head buster-cc+0 9ebf989ce9bb2b8d
evidence program head buster-cc+1056 cd62de6ba4fad358
evidence program head buster-cc+1584 5bea9778e6257fbc
evidence program head buster-cc+2112 ba9f6047d8fef7e1
evidence program head buster-cc+2640 3f5fa459165f06f8
evidence program head buster-cc+3168 619b835460a7afe9
evidence program head buster-cc+3696 4a4a1836748fc286
evidence program head buster-cc+528 4da4f40f2c5b4829
evidence end

`buster-cc`, head `7b3d1c7a6` over its base `a26e58dc5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ceee5cd11e37301c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0057 (21 rounds) | 1.0016 (15 rounds) | 1.0020 (17 rounds) | 1.0022 (15 rounds) | 1.0022 (15 rounds) | 1.0061 (23 rounds) | 0.9897 (19 rounds) | 1.0039 (19 rounds) | **1.0017** | 1.0061 | 1.0010 | 1.93% |
| shell | 1.0071 | 0.9987 (17 rounds) | 1.0008 (17 rounds) | 1.0011 (17 rounds) | 1.0013 (17 rounds) | 1.0030 (19 rounds) | 0.9972 (17 rounds) | 1.0023 (17 rounds) | **1.0014** | 1.0071 | 1.0032 | 0.81% |
| lua33 | 1.0068 (23 rounds) | 1.0004 (15 rounds) | 0.9960 (15 rounds) | 1.0030 (17 rounds) | 1.0040 (17 rounds) | 0.9993 (15 rounds) | 0.9953 (17 rounds) | 1.0008 (17 rounds) | **1.0007** | 1.0068 | 1.0009 | 0.69% |
| musl1336 | 1.0087 | 1.0047 (17 rounds) | 1.0008 (17 rounds) | 0.9993 (17 rounds) | 1.0012 (17 rounds) | 1.0031 (21 rounds) | 0.9946 (21 rounds) | 1.0050 (21 rounds) | **1.0022** | 1.0087 | 1.0009 | 1.13% |
| ctest220 | 1.0051 (19 rounds) | 0.9992 (17 rounds) | 1.0026 (21 rounds) | 1.0018 (17 rounds) | 1.0028 (17 rounds) | 0.9981 (21 rounds) | 0.9929 (21 rounds) | 1.0024 (19 rounds) | **1.0006** | 1.0051 | 1.0051 | 1.25% |

Within the 1% gate: the slowest placement reads 1.0087.
evidence result speed buster-cc sqlite3 within 1.0061
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0071
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0068
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0087
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0051
evidence input ctest220 0b1828ccf6750458

Compared: base `a26e58dc5c93446e3496121ec0f11b28239a6e48` with the tree `6910f21201c8ea920bc430e33a927c4e3900a0c8`, head `7b3d1c7a60c97b2574622f09c905bab249c0b7dd` with the tree `1e6d815f348c12d9f40a506550c8c12a411f6d55`. The manifest `ceee5cd11e37301c` has the hashes of what was compared.
evidence base a26e58dc5c93446e3496121ec0f11b28239a6e48 6910f21201c8ea920bc430e33a927c4e3900a0c8
evidence head 7b3d1c7a60c97b2574622f09c905bab249c0b7dd 1e6d815f348c12d9f40a506550c8c12a411f6d55
evidence program base buster-cc+0 7ebb7ae12976427b
evidence program base buster-cc+1056 58c21953880f3898
evidence program base buster-cc+1584 a6566197fefa5de2
evidence program base buster-cc+2112 6ed407ac0ee7128f
evidence program base buster-cc+2640 fd6d0f97c554f2f5
evidence program base buster-cc+3168 9874a0b1703ed8b1
evidence program base buster-cc+3696 09d0368ce04f1380
evidence program base buster-cc+528 067bd35c2bd699ed
evidence program head buster-cc+0 51aef1256b6dedd8
evidence program head buster-cc+1056 ffc500c6c475ba63
evidence program head buster-cc+1584 62b3777185f535fc
evidence program head buster-cc+2112 8a96927d1490648d
evidence program head buster-cc+2640 c092f002610d739c
evidence program head buster-cc+3168 f9b8d532df8cc0c3
evidence program head buster-cc+3696 12c166dd2633bf53
evidence program head buster-cc+528 fe7bc9e1e5971349
evidence end

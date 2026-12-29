`buster-cc`, head `20309137b` over its base `02fd8c2d1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `07a6539b62c4dd4b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9930 (15 rounds) | 1.0034 (15 rounds) | 1.0035 (17 rounds) | 1.0064 (21 rounds) | 1.0090 | 1.0012 (15 rounds) | 1.0053 (21 rounds) | 1.0031 (19 rounds) | **1.0031** | 1.0090 | 1.0025 | 2.82% |
| shell | 1.0027 (17 rounds) | 0.9930 (17 rounds) | 1.0017 (19 rounds) | 0.9997 (17 rounds) | 1.0057 (21 rounds) | 1.0024 (17 rounds) | 1.0014 (17 rounds) | 1.0016 (17 rounds) | **1.0010** | 1.0057 | 1.0013 | 1.13% |
| lua33 | 0.9977 (15 rounds) | 0.9986 (15 rounds) | 0.9997 (15 rounds) | 0.9956 (15 rounds) | 1.0069 (first 1.0106) | 1.0092 | 1.0021 (15 rounds) | 1.0002 (15 rounds) | **1.0013** | 1.0092 | 1.0003 | 0.65% |
| musl1336 | 0.9951 (15 rounds) | 0.9972 (15 rounds) | 1.0021 (15 rounds) | 0.9950 (15 rounds) | 1.0017 (17 rounds) | 1.0075 | 1.0022 (15 rounds) | 0.9978 (17 rounds) | **0.9998** | 1.0075 | 0.9997 | 0.79% |
| ctest220 | 0.9995 (15 rounds) | 1.0014 (17 rounds) | 1.0019 (19 rounds) | 1.0022 (21 rounds) | 1.0071 (23 rounds) | 0.9953 (21 rounds) | 0.9926 (23 rounds) | 1.0047 (19 rounds) | **1.0006** | 1.0071 | 1.0033 | 1.39% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p2112 | 1.0069 | 1.0015 | 0.38% |

Within the 1% gate: the slowest placement reads 1.0092.
evidence result speed buster-cc sqlite3 within 1.0090
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0057
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0092
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0075
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0071
evidence input ctest220 0b1828ccf6750458

Compared: base `02fd8c2d154d92bb54c266b34091fea46ef7d20b` with the tree `9d8da12edb4e76f56cc63659482a2cd0fdb00d96`, head `20309137b46ec3c77c1caa8ca47c492811c0cfe4` with the tree `fbacd4a4b789b681889d0915970f385aada78801`. The manifest `07a6539b62c4dd4b` has the hashes of what was compared.
evidence base 02fd8c2d154d92bb54c266b34091fea46ef7d20b 9d8da12edb4e76f56cc63659482a2cd0fdb00d96
evidence head 20309137b46ec3c77c1caa8ca47c492811c0cfe4 fbacd4a4b789b681889d0915970f385aada78801
evidence program base buster-cc+0 abd6de9a8824848e
evidence program base buster-cc+1056 4f701fd9fdd60e9d
evidence program base buster-cc+1584 5d82985eada1bfbf
evidence program base buster-cc+2112 8b54abc1c4e88a82
evidence program base buster-cc+2640 641901fc1da043ac
evidence program base buster-cc+3168 839c73f11f90381f
evidence program base buster-cc+3696 367dc6b1bfe604d0
evidence program base buster-cc+528 4cb4d72267bfbf66
evidence program head buster-cc+0 34e4ea0ca9146411
evidence program head buster-cc+1056 62fddff89286f127
evidence program head buster-cc+1584 bd43e9fe3693772d
evidence program head buster-cc+2112 57917426cdeec696
evidence program head buster-cc+2640 93eff58907e50346
evidence program head buster-cc+3168 44ab8efbb748e363
evidence program head buster-cc+3696 d699f4fde4a1a318
evidence program head buster-cc+528 11050ba085d35823
evidence end

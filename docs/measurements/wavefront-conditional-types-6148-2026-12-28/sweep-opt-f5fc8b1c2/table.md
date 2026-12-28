`buster-opt -O2`, head `f5fc8b1c2` over its base `c9324994a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f266e34c1fa2d8b6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9978 (15 rounds) | 1.0032 (15 rounds) | 0.9990 (15 rounds) | 1.0032 (15 rounds) | 1.0040 (17 rounds) | 0.9976 (15 rounds) | 0.9985 (15 rounds) | 1.0038 (19 rounds) | **1.0009** | 1.0040 | 0.9993 | 0.75% |
| shell | 0.9982 (15 rounds) | 1.0029 (15 rounds) | 1.0012 (15 rounds) | 1.0003 (15 rounds) | 1.0015 (17 rounds) | 0.9985 (15 rounds) | 1.0029 (17 rounds) | 1.0008 (17 rounds) | **1.0008** | 1.0029 | 0.9999 | 0.85% |
| lua33 | 1.0037 (15 rounds) | 1.0032 (15 rounds) | 0.9981 (15 rounds) | 1.0000 (15 rounds) | 1.0019 (17 rounds) | 0.9982 (15 rounds) | 1.0016 (15 rounds) | 1.0012 (15 rounds) | **1.0010** | 1.0037 | 1.0006 | 0.65% |
| raddbg | 1.0032 (15 rounds) | 1.0011 (15 rounds) | 1.0017 (15 rounds) | 0.9970 (17 rounds) | 0.9986 (17 rounds) | 1.0009 (17 rounds) | 1.0013 (17 rounds) | 1.0001 (17 rounds) | **1.0005** | 1.0032 | 0.9987 | 0.61% |

Within the 1% gate: the slowest placement reads 1.0040.
evidence result speed buster-opt sqlite3 within 1.0040
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0029
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0037
evidence input lua33 ae759aa057977678
evidence result speed buster-opt raddbg within 1.0032
evidence input raddbg d2f96b15e8485a8f

Compared: base `c9324994aa56d03f1a2bb698cf5d12bf1f9dc362` with the tree `23e86402f1d10816499fe91a41e897694720d872`, head `f5fc8b1c2ae5586bb567ad7d0914bbcc1b7331b5` with the tree `c807ecafb1d8b6b165c9e1b203c5c897e0fb83e8`. The manifest `f266e34c1fa2d8b6` has the hashes of what was compared.
evidence base c9324994aa56d03f1a2bb698cf5d12bf1f9dc362 23e86402f1d10816499fe91a41e897694720d872
evidence head f5fc8b1c2ae5586bb567ad7d0914bbcc1b7331b5 c807ecafb1d8b6b165c9e1b203c5c897e0fb83e8
evidence program base buster-opt+0 d0ee728f07d55fa9
evidence program base buster-opt+1056 511625ab437a258f
evidence program base buster-opt+1584 2a32405aa73e563d
evidence program base buster-opt+2112 67c39211d45477e9
evidence program base buster-opt+2640 751b7e2a48ca9aeb
evidence program base buster-opt+3168 2dadef8ee2b01c0f
evidence program base buster-opt+3696 009fbb32f46d9ebd
evidence program base buster-opt+528 5c4178a2cb36ce09
evidence program head buster-opt+0 7cc6321f803046ac
evidence program head buster-opt+1056 7e9a8eb015f573d2
evidence program head buster-opt+1584 4db36605885bdde3
evidence program head buster-opt+2112 87717d397ebc76f0
evidence program head buster-opt+2640 347a6bdd8c8e6ec6
evidence program head buster-opt+3168 3836f0edd78451a5
evidence program head buster-opt+3696 7dcd9e16cfd2acdf
evidence program head buster-opt+528 081b4d163be6933c
evidence end

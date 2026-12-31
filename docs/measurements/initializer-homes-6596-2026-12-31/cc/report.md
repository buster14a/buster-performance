`buster-cc`, head `506917468` over its base `5a5e5d269` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dad6cb5d295be652`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0026 (17 rounds) | 1.0004 (17 rounds) | 1.0035 (17 rounds) | 1.0004 (17 rounds) | 0.9991 (17 rounds) | 1.0031 (17 rounds) | 1.0035 (17 rounds) | 1.0001 (15 rounds) | **1.0016** | 1.0035 | 1.0006 | 1.32% |
| shell | 1.0016 (17 rounds) | 1.0033 (17 rounds) | 1.0014 (17 rounds) | 1.0053 (19 rounds) | 1.0038 (17 rounds) | 1.0042 (17 rounds) | 1.0003 (17 rounds) | 1.0042 (17 rounds) | **1.0030** | 1.0053 | 1.0049 | 1.28% |

Within the 1% gate: the slowest placement reads 1.0053.
evidence result speed buster-cc sqlite3 within 1.0035
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0053
evidence input shell 3c93cce10b411fd2

Compared: base `5a5e5d269a4924ffbb626a9812caa23f045c1d57` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`, head `50691746862a5d3958ffcbca79e292d7aa1c07db` with the tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`. The manifest `dad6cb5d295be652` has the hashes of what was compared.
evidence base 5a5e5d269a4924ffbb626a9812caa23f045c1d57 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence head 50691746862a5d3958ffcbca79e292d7aa1c07db c1516a8aff7b6844c33ffd6f1672f84f9fc092e3
evidence program base buster-cc+0 9f0f4c5be51ea721
evidence program base buster-cc+1056 64f4e557037edc5c
evidence program base buster-cc+1584 9c38f77e154c5f0e
evidence program base buster-cc+2112 a6071ad52845f385
evidence program base buster-cc+2640 71ac02721d493afe
evidence program base buster-cc+3168 0a38832e3fc315b5
evidence program base buster-cc+3696 d2d502b5ced1dd50
evidence program base buster-cc+528 07ffe43ff8d52975
evidence program head buster-cc+0 744e9fc557cf4b48
evidence program head buster-cc+1056 311f9728d01fdedf
evidence program head buster-cc+1584 c581bd27c9938900
evidence program head buster-cc+2112 b63599f607b0237b
evidence program head buster-cc+2640 2cb7ee9246448eb8
evidence program head buster-cc+3168 c31a9ea71fec51c5
evidence program head buster-cc+3696 4a52a7e387f50dce
evidence program head buster-cc+528 bdabccd8463e693f
evidence end

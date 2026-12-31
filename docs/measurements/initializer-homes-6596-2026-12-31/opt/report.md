`buster-opt -O2`, head `506917468` over its base `5a5e5d269` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0306637e2415bc06`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0011 (15 rounds) | 0.9997 (15 rounds) | 1.0048 (15 rounds) | 1.0006 (15 rounds) | 0.9928 (15 rounds) | 0.9957 (15 rounds) | 1.0021 (15 rounds) | 1.0012 (15 rounds) | **0.9997** | 1.0048 | 1.0005 | 2.06% |
| shell | 1.0022 (17 rounds) | 1.0032 (15 rounds) | 1.0014 (15 rounds) | 0.9985 (15 rounds) | 0.9956 (15 rounds) | 1.0037 (15 rounds) | 1.0060 (19 rounds) | 1.0031 (15 rounds) | **1.0017** | 1.0060 | 0.9991 | 0.63% |

Within the 1% gate: the slowest placement reads 1.0060.
evidence result speed buster-opt sqlite3 within 1.0048
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0060
evidence input shell 3c93cce10b411fd2

Compared: base `5a5e5d269a4924ffbb626a9812caa23f045c1d57` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`, head `50691746862a5d3958ffcbca79e292d7aa1c07db` with the tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`. The manifest `0306637e2415bc06` has the hashes of what was compared.
evidence base 5a5e5d269a4924ffbb626a9812caa23f045c1d57 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence head 50691746862a5d3958ffcbca79e292d7aa1c07db c1516a8aff7b6844c33ffd6f1672f84f9fc092e3
evidence program base buster-opt+0 231d48784227c581
evidence program base buster-opt+1056 1a159b544cae2c6a
evidence program base buster-opt+1584 6a159749af22429b
evidence program base buster-opt+2112 3360d446685ffbac
evidence program base buster-opt+2640 6fbd5b57ea775f0b
evidence program base buster-opt+3168 d4ef3339e18c3dd0
evidence program base buster-opt+3696 8b522c6b108a3539
evidence program base buster-opt+528 117320f824b19720
evidence program head buster-opt+0 b9c909c5b7ae3534
evidence program head buster-opt+1056 fdf56523f67e3792
evidence program head buster-opt+1584 67801fae718643e5
evidence program head buster-opt+2112 210ffee2cd7f1078
evidence program head buster-opt+2640 1466948f02a1aa78
evidence program head buster-opt+3168 20e30e490495479c
evidence program head buster-opt+3696 5cada6a2088365e9
evidence program head buster-opt+528 410388b83ff6c899
evidence end

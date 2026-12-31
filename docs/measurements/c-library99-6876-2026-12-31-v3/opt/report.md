`buster-opt -O2`, head `894c4afb1` over its base `d49b4c67c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c01521c75b091f21`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (15 rounds) | 1.0002 (15 rounds) | 1.0010 (15 rounds) | 1.0007 (15 rounds) | 1.0000 (15 rounds) | 1.0016 (19 rounds) | 0.9987 (17 rounds) | 1.0000 (15 rounds) | **1.0003** | 1.0016 | 0.9997 | 0.69% |
| shell | 0.9994 (15 rounds) | 1.0012 (15 rounds) | 1.0025 (15 rounds) | 1.0013 (17 rounds) | 1.0006 (15 rounds) | 1.0009 (17 rounds) | 1.0010 (17 rounds) | 0.9992 (15 rounds) | **1.0008** | 1.0025 | 1.0009 | 1.25% |
| lua33 | 1.0008 (15 rounds) | 0.9992 (15 rounds) | 1.0009 (15 rounds) | 1.0008 (15 rounds) | 1.0023 (15 rounds) | 1.0026 (17 rounds) | 1.0018 (15 rounds) | 1.0010 (15 rounds) | **1.0012** | 1.0026 | 0.9994 | 0.50% |
| musl1336 | 1.0002 (17 rounds) | 0.9996 (17 rounds) | 0.9989 (17 rounds) | 1.0018 (15 rounds) | 1.0026 (17 rounds) | 1.0034 (17 rounds) | 1.0000 (15 rounds) | 0.9998 (17 rounds) | **1.0008** | 1.0034 | 1.0015 | 1.33% |
| ctest220 | 1.0002 (17 rounds) | 1.0008 (17 rounds) | 0.9997 (17 rounds) | 0.9983 (17 rounds) | 1.0002 (17 rounds) | 1.0019 (17 rounds) | 1.0000 (17 rounds) | 1.0005 (17 rounds) | **1.0002** | 1.0019 | 1.0011 | 0.65% |

Within the 1% gate: the slowest placement reads 1.0034.
evidence result speed buster-opt sqlite3 within 1.0016
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0025
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0026
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0034
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0019
evidence input ctest220 0b1828ccf6750458

Compared: base `d49b4c67ccd71635eb22c2e81bf0d250dbf24956` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`, head `894c4afb1542bb05930caf8bba98853d861f07c9` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`. The manifest `c01521c75b091f21` has the hashes of what was compared.
evidence base d49b4c67ccd71635eb22c2e81bf0d250dbf24956 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence head 894c4afb1542bb05930caf8bba98853d861f07c9 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence program base buster-opt+0 9d16d6b2ec8a1b4d
evidence program base buster-opt+1056 7a443cf448a1a92c
evidence program base buster-opt+1584 6394883ad5914fb7
evidence program base buster-opt+2112 d4a477322d4eb37d
evidence program base buster-opt+2640 baf4f7913217910d
evidence program base buster-opt+3168 d4448c2ab07ded46
evidence program base buster-opt+3696 210e7dd04738a97b
evidence program base buster-opt+528 a503e51060f62773
evidence program head buster-opt+0 231d48784227c581
evidence program head buster-opt+1056 1a159b544cae2c6a
evidence program head buster-opt+1584 6a159749af22429b
evidence program head buster-opt+2112 3360d446685ffbac
evidence program head buster-opt+2640 6fbd5b57ea775f0b
evidence program head buster-opt+3168 d4ef3339e18c3dd0
evidence program head buster-opt+3696 8b522c6b108a3539
evidence program head buster-opt+528 117320f824b19720
evidence end

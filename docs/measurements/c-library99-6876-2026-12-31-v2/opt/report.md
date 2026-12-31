`buster-opt -O2`, head `894c4afb1` over its base `d49b4c67c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `95c2fbdbbbae97ae`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0002 (15 rounds) | 0.9999 (15 rounds) | 0.9999 (15 rounds) | 1.0018 (17 rounds) | 0.9985 (15 rounds) | 1.0014 (15 rounds) | 0.9972 (15 rounds) | 1.0020 (15 rounds) | **1.0001** | 1.0020 | 0.9986 | 1.23% |
| shell | 1.0028 (17 rounds) | 0.9997 (15 rounds) | 1.0021 (15 rounds) | 1.0008 (15 rounds) | 0.9992 (15 rounds) | 1.0003 (17 rounds) | 0.9998 (15 rounds) | 0.9971 (15 rounds) | **1.0002** | 1.0028 | 1.0015 | 0.75% |

Within the 1% gate: the slowest placement reads 1.0028.
evidence result speed buster-opt sqlite3 within 1.0020
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0028
evidence input shell 3c93cce10b411fd2

Compared: base `d49b4c67ccd71635eb22c2e81bf0d250dbf24956` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`, head `894c4afb1542bb05930caf8bba98853d861f07c9` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`. The manifest `95c2fbdbbbae97ae` has the hashes of what was compared.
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

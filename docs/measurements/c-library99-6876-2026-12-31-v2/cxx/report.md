`buster-cxx`, head `894c4afb1` over its base `d49b4c67c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8e39b1eb6bc9e129`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0025 (15 rounds) | 1.0006 (15 rounds) | 1.0020 (17 rounds) | 1.0020 (17 rounds) | 1.0006 (17 rounds) | 1.0027 (15 rounds) | 0.9995 (17 rounds) | 1.0011 (15 rounds) | **1.0014** | 1.0027 | 1.0000 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0027.
evidence result speed buster-cxx headers within 1.0027

Compared: base `d49b4c67ccd71635eb22c2e81bf0d250dbf24956` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`, head `894c4afb1542bb05930caf8bba98853d861f07c9` with the tree `a9f64d7f1f0c47024085afc8097c2c581b980e67`. The manifest `8e39b1eb6bc9e129` has the hashes of what was compared.
evidence base d49b4c67ccd71635eb22c2e81bf0d250dbf24956 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence head 894c4afb1542bb05930caf8bba98853d861f07c9 a9f64d7f1f0c47024085afc8097c2c581b980e67
evidence program base buster-cxx+0 c57a006b80906e95
evidence program base buster-cxx+1056 e81b12b40f41e630
evidence program base buster-cxx+1584 d22446cac22cc4a1
evidence program base buster-cxx+2112 ccbdc5c69dad7e87
evidence program base buster-cxx+2640 0968174d906a63dc
evidence program base buster-cxx+3168 f00d81d44e2a5958
evidence program base buster-cxx+3696 334dce8e182795f9
evidence program base buster-cxx+528 aa28ee479aa76405
evidence program head buster-cxx+0 e995a3b261a80468
evidence program head buster-cxx+1056 0e7318f8f6752b8a
evidence program head buster-cxx+1584 f13b9dbf10fc90d5
evidence program head buster-cxx+2112 fed301dd9c0d8b17
evidence program head buster-cxx+2640 23cc252e56f71b55
evidence program head buster-cxx+3168 a54cdf55dc38ecf9
evidence program head buster-cxx+3696 635c3bb8d8cbbc64
evidence program head buster-cxx+528 361c058e2ca7bce7
evidence end

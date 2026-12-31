# PR #6905 (`codex/c-roundeven-6879`) 9700X Qualification

- **PR:** https://github.com/buster14a/buster/pull/6905
- **PR head:** `5bf42bdf42cc35634e21995a66b931dfe75af998`
- **Base (`main`):** `656b6944d83a206bc11fa592f68f3c77a927a0eb` (tree `8a3c6b1951be13371e55a6f385f84924114c869f`)
- **Measured two-parent join:** `25b5cb78ff53624837a7d41fad709fa084d8e10f` (tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`)
- **Profile:** `default` (`sqlite3,shell`) for `buster-cc` and `buster-opt -O2`, `headers` for `buster-cxx`, and 74-unit `same-objects` runtime check (`samerun.sh`).
- **Verdict:** **PASS** — slowest placement across all 40 cells is **1.0059** (`buster-cc` `sqlite3`), and runtime objects are **74 same, 0 different**.

## Reports

### buster-cc (`1958edbe1af88fb6`)

`buster-cc`, head `25b5cb78f` over its base `656b6944d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1958edbe1af88fb6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9999 (17 rounds) | 1.0013 (17 rounds) | 0.9996 (17 rounds) | 1.0037 (17 rounds) | 1.0007 (17 rounds) | 1.0059 (23 rounds) | 0.9999 (17 rounds) | 1.0017 (17 rounds) | **1.0016** | 1.0059 | 0.9994 | 0.50% |
| shell | 0.9984 (17 rounds) | 1.0001 (15 rounds) | 1.0003 (15 rounds) | 0.9975 (17 rounds) | 1.0020 (17 rounds) | 0.9981 (17 rounds) | 1.0000 (17 rounds) | 0.9998 (17 rounds) | **0.9995** | 1.0020 | 0.9998 | 0.93% |

Within the 1% gate: the slowest placement reads 1.0059.
evidence result speed buster-cc sqlite3 within 1.0059
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0020
evidence input shell 3c93cce10b411fd2

Compared: base `656b6944d83a206bc11fa592f68f3c77a927a0eb` with the tree `8a3c6b1951be13371e55a6f385f84924114c869f`, head `25b5cb78ff53624837a7d41fad709fa084d8e10f` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`. The manifest `1958edbe1af88fb6` has the hashes of what was compared.
evidence base 656b6944d83a206bc11fa592f68f3c77a927a0eb 8a3c6b1951be13371e55a6f385f84924114c869f
evidence head 25b5cb78ff53624837a7d41fad709fa084d8e10f 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence program base buster-cc+0 4be0036d6d5e43c5
evidence program base buster-cc+1056 89b48e9969c3457b
evidence program base buster-cc+1584 277e63cf18a3c8a6
evidence program base buster-cc+2112 8e024ac72ccee0ab
evidence program base buster-cc+2640 fdd84f79ec25d1a3
evidence program base buster-cc+3168 bec6065419b1dcd3
evidence program base buster-cc+3696 12009e20c7997f90
evidence program base buster-cc+528 d9a8a9634a1c8ddf
evidence program head buster-cc+0 9472b865a8cb8d17
evidence program head buster-cc+1056 6fd9d4cd58ed2958
evidence program head buster-cc+1584 e96ba9b8052831d3
evidence program head buster-cc+2112 3f85d2db763cb9b4
evidence program head buster-cc+2640 d576882ee23375d9
evidence program head buster-cc+3168 a523028215ca3f86
evidence program head buster-cc+3696 f041e5798901dcbd
evidence program head buster-cc+528 ea6b49fe61109bb4
evidence end

### buster-opt -O2 (`1883c8942a0de143`)

`buster-opt -O2`, head `25b5cb78f` over its base `656b6944d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1883c8942a0de143`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0001 (15 rounds) | 1.0000 (15 rounds) | 1.0021 (15 rounds) | 0.9997 (15 rounds) | 0.9996 (15 rounds) | 0.9990 (15 rounds) | 0.9999 (15 rounds) | 1.0008 (13 rounds) | **1.0002** | 1.0021 | 1.0002 | 0.94% |
| shell | 1.0011 (15 rounds) | 1.0004 (15 rounds) | 1.0005 (15 rounds) | 1.0003 (15 rounds) | 0.9999 (15 rounds) | 1.0016 (15 rounds) | 0.9987 (15 rounds) | 0.9974 (15 rounds) | **1.0000** | 1.0016 | 1.0011 | 0.85% |

Within the 1% gate: the slowest placement reads 1.0021.
evidence result speed buster-opt sqlite3 within 1.0021
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0016
evidence input shell 3c93cce10b411fd2

Compared: base `656b6944d83a206bc11fa592f68f3c77a927a0eb` with the tree `8a3c6b1951be13371e55a6f385f84924114c869f`, head `25b5cb78ff53624837a7d41fad709fa084d8e10f` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`. The manifest `1883c8942a0de143` has the hashes of what was compared.
evidence base 656b6944d83a206bc11fa592f68f3c77a927a0eb 8a3c6b1951be13371e55a6f385f84924114c869f
evidence head 25b5cb78ff53624837a7d41fad709fa084d8e10f 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence program base buster-opt+0 66d9cb851551a0ea
evidence program base buster-opt+1056 ece7cf7066abcf11
evidence program base buster-opt+1584 37345cd8db76bb79
evidence program base buster-opt+2112 1279b07e6ae37b4b
evidence program base buster-opt+2640 2046cb90a07bf6c1
evidence program base buster-opt+3168 e5ba7ec6529f9c56
evidence program base buster-opt+3696 7c23ec4118923106
evidence program base buster-opt+528 960290824b269a58
evidence program head buster-opt+0 9d16d6b2ec8a1b4d
evidence program head buster-opt+1056 7a443cf448a1a92c
evidence program head buster-opt+1584 6394883ad5914fb7
evidence program head buster-opt+2112 d4a477322d4eb37d
evidence program head buster-opt+2640 baf4f7913217910d
evidence program head buster-opt+3168 d4448c2ab07ded46
evidence program head buster-opt+3696 210e7dd04738a97b
evidence program head buster-opt+528 a503e51060f62773
evidence end

### buster-cxx (`ce179f66e6b0f345`)

`buster-cxx`, head `25b5cb78f` over its base `656b6944d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ce179f66e6b0f345`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 0.9976 (17 rounds) | 0.9997 (17 rounds) | 1.0020 (15 rounds) | 1.0009 (15 rounds) | 0.9967 (17 rounds) | 0.9997 (17 rounds) | 1.0004 (15 rounds) | 0.9989 (15 rounds) | **0.9995** | 1.0020 | 1.0011 | 1.47% |

Within the 1% gate: the slowest placement reads 1.0020.
evidence result speed buster-cxx headers within 1.0020

Compared: base `656b6944d83a206bc11fa592f68f3c77a927a0eb` with the tree `8a3c6b1951be13371e55a6f385f84924114c869f`, head `25b5cb78ff53624837a7d41fad709fa084d8e10f` with the tree `6331c2a3b8eaca38eab564aa64c348afdb312cbf`. The manifest `ce179f66e6b0f345` has the hashes of what was compared.
evidence base 656b6944d83a206bc11fa592f68f3c77a927a0eb 8a3c6b1951be13371e55a6f385f84924114c869f
evidence head 25b5cb78ff53624837a7d41fad709fa084d8e10f 6331c2a3b8eaca38eab564aa64c348afdb312cbf
evidence program base buster-cxx+0 141607b666ba8795
evidence program base buster-cxx+1056 c0ba806555f30608
evidence program base buster-cxx+1584 d3d3929b200899e5
evidence program base buster-cxx+2112 cdfb5aed01d1f914
evidence program base buster-cxx+2640 a32904ddcde87233
evidence program base buster-cxx+3168 109624d2cd68bc15
evidence program base buster-cxx+3696 5bdb4344a1662667
evidence program base buster-cxx+528 64c148fe216c9581
evidence program head buster-cxx+0 c57a006b80906e95
evidence program head buster-cxx+1056 e81b12b40f41e630
evidence program head buster-cxx+1584 d22446cac22cc4a1
evidence program head buster-cxx+2112 ccbdc5c69dad7e87
evidence program head buster-cxx+2640 0968174d906a63dc
evidence program head buster-cxx+3168 f00d81d44e2a5958
evidence program head buster-cxx+3696 334dce8e182795f9
evidence program head buster-cxx+528 aa28ee479aa76405
evidence end

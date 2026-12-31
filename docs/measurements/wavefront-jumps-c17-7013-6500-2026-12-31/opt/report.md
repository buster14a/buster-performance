`buster-opt -O2`, head `6119989fc` over its base `852594069` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `584985bc77cf5263`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0033 (15 rounds) | 0.9971 (15 rounds) | 1.0002 (15 rounds) | 1.0040 (15 rounds) | 0.9991 (15 rounds) | 0.9987 (15 rounds) | 1.0006 (15 rounds) | 1.0038 (15 rounds) | **1.0008** | 1.0040 | 0.9999 | 0.67% |
| shell | 1.0012 (15 rounds) | 1.0001 (15 rounds) | 0.9944 (15 rounds) | 1.0016 (15 rounds) | 0.9998 (15 rounds) | 0.9971 | 0.9990 (13 rounds) | 1.0003 (15 rounds) | **0.9992** | 1.0016 | 1.0017 | 2.15% |

Within the 1% gate: the slowest placement reads 1.0040.
evidence result speed buster-opt sqlite3 within 1.0040
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0016
evidence input shell 3c93cce10b411fd2

Compared: base `8525940699526326696df5d6b7d620a9ca5e2d2c` with the tree `ad07b1dd2593846c94f51604fbe8ab9c9b94e23b`, head `6119989fc454129e33d9782ee12c39d664826943` with the tree `fb78cf97c14e051d5ef49984bb1d7d131d5d1544`. The manifest `584985bc77cf5263` has the hashes of what was compared.
evidence base 8525940699526326696df5d6b7d620a9ca5e2d2c ad07b1dd2593846c94f51604fbe8ab9c9b94e23b
evidence head 6119989fc454129e33d9782ee12c39d664826943 fb78cf97c14e051d5ef49984bb1d7d131d5d1544
evidence program base buster-opt+0 f820eadf5f57a03b
evidence program base buster-opt+1056 5978bc7fbf287ddd
evidence program base buster-opt+1584 191e2ec869cfff63
evidence program base buster-opt+2112 ddb6b257f8993bf8
evidence program base buster-opt+2640 836c2db0fe220b18
evidence program base buster-opt+3168 a9dce0c8693c121a
evidence program base buster-opt+3696 ab41cb9de96a8b91
evidence program base buster-opt+528 a78812d2cf53ff4b
evidence program head buster-opt+0 265a1b253cc3cccc
evidence program head buster-opt+1056 b3d1b6b23ed90961
evidence program head buster-opt+1584 faee4d00908263ce
evidence program head buster-opt+2112 37011f873249b7c6
evidence program head buster-opt+2640 6db9bd5381966c00
evidence program head buster-opt+3168 d0305bb6c90572c7
evidence program head buster-opt+3696 752dcd14ec3b827e
evidence program head buster-opt+528 597f6a177a202b3f
evidence end

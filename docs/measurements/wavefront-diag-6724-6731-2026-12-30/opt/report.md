`buster-opt -O2`, head `554e0d225` over its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5ad1bf6d5279fdc0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9993 (15 rounds) | 0.9986 (15 rounds) | 0.9967 (15 rounds) | 0.9997 (15 rounds) | 1.0008 (15 rounds) | 0.9993 (15 rounds) | 1.0015 (15 rounds) | 1.0029 (15 rounds) | **0.9998** | 1.0029 | 1.0004 | 0.91% |
| shell | 0.9980 (15 rounds) | 0.9970 (15 rounds) | 1.0022 (15 rounds) | 1.0007 (15 rounds) | 1.0003 (15 rounds) | 0.9936 (15 rounds) | 0.9984 (15 rounds) | 1.0010 (15 rounds) | **0.9989** | 1.0022 | 0.9994 | 1.01% |

Within the 1% gate: the slowest placement reads 1.0029.
evidence result speed buster-opt sqlite3 within 1.0029
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0022
evidence input shell 3c93cce10b411fd2

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9` with the tree `3e720cee2fc12180216162c337403dfdd0cd0d34`. The manifest `5ad1bf6d5279fdc0` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head 554e0d225fd9f5240c2ed57ce8648e2d6a1a97a9 3e720cee2fc12180216162c337403dfdd0cd0d34
evidence program base buster-opt+0 a317671c6c26f1a4
evidence program base buster-opt+1056 43f2d4e5de440758
evidence program base buster-opt+1584 4dee1da362d4efac
evidence program base buster-opt+2112 b01e29fb71b8a98d
evidence program base buster-opt+2640 85da8815575b2087
evidence program base buster-opt+3168 33fca9fc690c0e73
evidence program base buster-opt+3696 2453a908de36e29f
evidence program base buster-opt+528 ac4ba369b2cff9e6
evidence program head buster-opt+0 1ce998db02a0cba9
evidence program head buster-opt+1056 3b9ef483f537a49b
evidence program head buster-opt+1584 c24820939a31c759
evidence program head buster-opt+2112 3849a9070efb0a6f
evidence program head buster-opt+2640 87272f790c5c5bc9
evidence program head buster-opt+3168 5925b3153c2e8aa6
evidence program head buster-opt+3696 97e5f5547a402d9d
evidence program head buster-opt+528 7ea867eb1b125a20
evidence end

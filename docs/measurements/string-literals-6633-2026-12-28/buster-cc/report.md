`buster-cc`, head `59dc099d9` over its base `ae2a72ab9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e5f30b2488e23091`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9990 (15 rounds) | 1.0047 (19 rounds) | 1.0052 (19 rounds) | 1.0015 (17 rounds) | 0.9987 (15 rounds) | 1.0019 (15 rounds) | 1.0039 (17 rounds) | 1.0004 (15 rounds) | **1.0019** | 1.0052 | 1.0011 | 1.16% |
| shell | 1.0005 (17 rounds) | 0.9999 (17 rounds) | 1.0026 (17 rounds) | 1.0033 (17 rounds) | 0.9998 (17 rounds) | 1.0007 (17 rounds) | 0.9950 (17 rounds) | 1.0025 (17 rounds) | **1.0006** | 1.0033 | 1.0031 | 2.85% |
| lua33 | 0.9989 (15 rounds) | 0.9988 (15 rounds) | 1.0052 (19 rounds) | 1.0018 (17 rounds) | 1.0002 (15 rounds) | 0.9991 (15 rounds) | 1.0048 (19 rounds) | 0.9983 (15 rounds) | **1.0009** | 1.0052 | 1.0011 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0052.
evidence result speed buster-cc sqlite3 within 1.0052
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0033
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0052
evidence input lua33 ae759aa057977678

Compared: base `ae2a72ab943770af56b7a17021971683152c487e` with the tree `16454a8a1d665004e1109f3be2cf9da11e021ea8`, head `59dc099d944cc3b175354d6bff14d73324afea5c` with the tree `94895435203d5cce47e59adce46b3849a07e743d`. The manifest `e5f30b2488e23091` has the hashes of what was compared.
evidence base ae2a72ab943770af56b7a17021971683152c487e 16454a8a1d665004e1109f3be2cf9da11e021ea8
evidence head 59dc099d944cc3b175354d6bff14d73324afea5c 94895435203d5cce47e59adce46b3849a07e743d
evidence program base buster-cc+0 59bd870ac188fa7e
evidence program base buster-cc+1056 f083dbbfecd256a8
evidence program base buster-cc+1584 7ca1b301ea198e28
evidence program base buster-cc+2112 ee9a37e3588a946b
evidence program base buster-cc+2640 c8faed8823aa0c4e
evidence program base buster-cc+3168 545bc802d33cee98
evidence program base buster-cc+3696 061a1436e91c55ce
evidence program base buster-cc+528 d81135e757f403c8
evidence program head buster-cc+0 b993b3f1b01c51d6
evidence program head buster-cc+1056 0e802ad73f5661be
evidence program head buster-cc+1584 ea9a8950261dc317
evidence program head buster-cc+2112 f7bef63233c84b81
evidence program head buster-cc+2640 78950c8f6a1937b6
evidence program head buster-cc+3168 4749685efc083abc
evidence program head buster-cc+3696 5a837063989aca46
evidence program head buster-cc+528 f81b62047e100195
evidence end

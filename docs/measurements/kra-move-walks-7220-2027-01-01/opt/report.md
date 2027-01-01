`buster-opt -O2`, head `3fc9c810c` over its base `0552739f6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `550c372cb84a0d6d`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0014 (15 rounds) | 0.9984 (15 rounds) | 1.0033 (15 rounds) | 1.0017 (15 rounds) | 1.0028 (15 rounds) | 1.0020 (15 rounds) | 0.9983 (15 rounds) | 1.0000 (15 rounds) | **1.0010** | 1.0033 | 0.9988 | 0.70% |
| shell | 1.0008 (15 rounds) | 0.9980 (15 rounds) | 0.9965 (15 rounds) | 0.9994 (15 rounds) | 1.0036 (15 rounds) | 1.0048 (19 rounds) | 0.9971 (15 rounds) | 1.0014 (15 rounds) | **1.0002** | 1.0048 | 0.9989 | 0.59% |

Within the 1% gate: the slowest placement reads 1.0048.
evidence result speed buster-opt sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0048
evidence input shell 3c93cce10b411fd2

Compared: base `0552739f6031631d2e74edf5fc4a97e222fe7930` with the tree `2778adca59e739a10e9e8460bce4c644201f0c9c`, head `3fc9c810c38e19e3c5be10ff3ede60f6f85d9127` with the tree `ea3f5298d2298fb65b5b06da8b9d1ed98d328682`. The manifest `550c372cb84a0d6d` has the hashes of what was compared.
evidence base 0552739f6031631d2e74edf5fc4a97e222fe7930 2778adca59e739a10e9e8460bce4c644201f0c9c
evidence head 3fc9c810c38e19e3c5be10ff3ede60f6f85d9127 ea3f5298d2298fb65b5b06da8b9d1ed98d328682
evidence program base buster-opt+0 7618a7fdcb0e010a
evidence program base buster-opt+1056 1d85426af56630de
evidence program base buster-opt+1584 1cb0dd10434191f6
evidence program base buster-opt+2112 6e94a0dba5ddcda3
evidence program base buster-opt+2640 2645e154f7cd219f
evidence program base buster-opt+3168 b362432bffa8d221
evidence program base buster-opt+3696 a30ff8bc216887f0
evidence program base buster-opt+528 69218c21eaa34978
evidence program head buster-opt+0 608193be7b4e4559
evidence program head buster-opt+1056 95047722b69ff8f8
evidence program head buster-opt+1584 137fc62f3291cf50
evidence program head buster-opt+2112 bbdc59131de91951
evidence program head buster-opt+2640 295f98a0ab7d7ffa
evidence program head buster-opt+3168 4ed13d13019c9b61
evidence program head buster-opt+3696 675d70b0b1844deb
evidence program head buster-opt+528 7c24c6b9fc75d7cf
evidence end

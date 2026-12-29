`buster-opt -O2`, head `ce88905ab` over its base `ad71cd414` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6b5e2bc53b71526f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9948 (15 rounds) | 0.9968 (15 rounds) | 1.0068 (23 rounds) | 1.0082 | 1.0092 | 0.9975 (15 rounds) | 1.0024 (15 rounds) | 1.0023 (15 rounds) | **1.0022** | 1.0092 | 0.9999 | 0.78% |
| shell | 0.9963 (17 rounds) | 0.9984 (15 rounds) | 1.0010 (17 rounds) | 1.0098 | 1.0029 (17 rounds) | 0.9982 (17 rounds) | 0.9999 (17 rounds) | 1.0019 (15 rounds) | **1.0011** | 1.0098 | 1.0004 | 0.60% |
| lua33 | 1.0024 (15 rounds) | 0.9991 (15 rounds) | 1.0051 (19 rounds) | 1.0024 (15 rounds) | 1.0004 (19 rounds) | 1.0005 (15 rounds) | 1.0065 (21 rounds) | 1.0052 (21 rounds) | **1.0027** | 1.0065 | 1.0007 | 0.80% |
| musl1336 | 1.0000 (17 rounds) | 1.0001 (17 rounds) | 0.9984 (17 rounds) | 0.9991 (15 rounds) | 1.0053 (19 rounds) | 1.0045 (17 rounds) | 1.0085 | 1.0098 (first 1.0135) | **1.0032** | 1.0098 | 1.0003 | 1.24% |
| ctest220 | 0.9972 (19 rounds) | 1.0001 (19 rounds) | 0.9992 (19 rounds) | 1.0040 (21 rounds) | 1.0037 (19 rounds) | 1.0082 (first 1.0100) | 1.0012 (19 rounds) | 1.0019 (19 rounds) | **1.0020** | 1.0082 | 1.0013 | 0.83% |
| raddbg | 0.9963 (15 rounds) | 1.0012 (17 rounds) | 1.0036 (17 rounds) | 1.0000 (15 rounds) | 0.9964 (15 rounds) | 1.0013 (17 rounds) | 1.0051 (19 rounds) | 1.0032 (15 rounds) | **1.0009** | 1.0051 | 0.9994 | 0.62% |
| radbin | 0.9956 (15 rounds) | 0.9978 (19 rounds) | 1.0080 | 1.0029 (17 rounds) | 0.9983 (21 rounds) | 1.0023 (15 rounds) | 1.0089 | 1.0010 (15 rounds) | **1.0019** | 1.0089 | 1.0001 | 0.58% |
| lnk | 0.9980 (15 rounds) | 0.9987 (15 rounds) | 1.0025 (15 rounds) | 1.0062 (19 rounds) | 1.0016 (15 rounds) | 0.9985 (15 rounds) | 1.0056 (19 rounds) | 1.0009 (13 rounds) | **1.0015** | 1.0062 | 1.0007 | 0.44% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p3696 | 1.0098 | 1.0003 | 0.52% |
| ctest220 at p2640 | 1.0082 | 1.0008 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0098.
evidence result speed buster-opt sqlite3 within 1.0092
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0098
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0065
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0098
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0082
evidence input ctest220 0b1828ccf6750458
evidence result speed buster-opt raddbg within 1.0051
evidence input raddbg d2f96b15e8485a8f
evidence result speed buster-opt radbin within 1.0089
evidence input radbin a214c91250be11b5
evidence result speed buster-opt lnk within 1.0062
evidence input lnk cbbd8ebb0ad9d42b

Compared: base `ad71cd4142184a2b1a27ba138ea4a3925b9185a5` with the tree `46a3b6e34abc5c2dd616ffe1bf0365f4cb663f82`, head `ce88905ab76524c933838389ece234d4b3f9f83c` with the tree `a08c75f8c5b8a7be7727bd46b8c6c9a3d6be03ef`. The manifest `6b5e2bc53b71526f` has the hashes of what was compared.
evidence base ad71cd4142184a2b1a27ba138ea4a3925b9185a5 46a3b6e34abc5c2dd616ffe1bf0365f4cb663f82
evidence head ce88905ab76524c933838389ece234d4b3f9f83c a08c75f8c5b8a7be7727bd46b8c6c9a3d6be03ef
evidence program base buster-opt+0 5d0b855d33f3d525
evidence program base buster-opt+1056 7302faf6d359b28b
evidence program base buster-opt+1584 eeb5ae6da7b60198
evidence program base buster-opt+2112 62dfd2d69a21e39f
evidence program base buster-opt+2640 961e903d4c497ae9
evidence program base buster-opt+3168 9ecba4b8f779156b
evidence program base buster-opt+3696 39d1f134506f0e15
evidence program base buster-opt+528 4fb176f78d7376e6
evidence program head buster-opt+0 6aad60f13b5aaa19
evidence program head buster-opt+1056 4b81f6a082543fc1
evidence program head buster-opt+1584 daca7447cbc70695
evidence program head buster-opt+2112 013bbe774b721f0c
evidence program head buster-opt+2640 7645d1a791649f91
evidence program head buster-opt+3168 db5fe97b27ef6ffb
evidence program head buster-opt+3696 4532dc65d1fc9a3e
evidence program head buster-opt+528 26e7e419ce200f21
evidence end

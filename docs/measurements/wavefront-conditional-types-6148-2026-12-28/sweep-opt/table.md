`buster-opt -O2`, head `93aa775b4` over its base `c9324994a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `97ba6eb55fcd5f46`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9971 (15 rounds) | 0.9992 (19 rounds) | 0.9992 (19 rounds) | 1.0010 (17 rounds) | 1.0012 (17 rounds) | 0.9977 (17 rounds) | 1.0037 (19 rounds) | 0.9933 (17 rounds) | **0.9990** | 1.0037 | 1.0011 | 1.40% |
| shell | 1.0021 (15 rounds) | 1.0003 (21 rounds) | 0.9999 (19 rounds) | 0.9996 (19 rounds) | 0.9987 (19 rounds) | 1.0008 (15 rounds) | 1.0028 (21 rounds) | 1.0012 (19 rounds) | **1.0007** | 1.0028 | 0.9997 | 0.66% |
| lua33 | 1.0019 (13 rounds) | 0.9988 (15 rounds) | 0.9946 (17 rounds) | 0.9977 (19 rounds) | 1.0046 (19 rounds) | 0.9932 (19 rounds) | 1.0001 (17 rounds) | 0.9976 (15 rounds) | **0.9986** | 1.0046 | 1.0002 | 1.52% |
| raddbg | 0.9998 (17 rounds) | 1.0002 (17 rounds) | 1.0003 (15 rounds) | 0.9982 (15 rounds) | 1.0011 (17 rounds) | 0.9981 (17 rounds) | 1.0006 (23 rounds) | 1.0010 (15 rounds) | **0.9999** | 1.0011 | 0.9997 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0046.
evidence result speed buster-opt sqlite3 within 1.0037
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0028
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0046
evidence input lua33 ae759aa057977678
evidence result speed buster-opt raddbg within 1.0011
evidence input raddbg d2f96b15e8485a8f

Compared: base `c9324994aa56d03f1a2bb698cf5d12bf1f9dc362` with the tree `23e86402f1d10816499fe91a41e897694720d872`, head `93aa775b49e836dc89a28f6320799375685cf20b` with the tree `68eae4a1e03039a0897e7a02162fecc3201f11ce`. The manifest `97ba6eb55fcd5f46` has the hashes of what was compared.
evidence base c9324994aa56d03f1a2bb698cf5d12bf1f9dc362 23e86402f1d10816499fe91a41e897694720d872
evidence head 93aa775b49e836dc89a28f6320799375685cf20b 68eae4a1e03039a0897e7a02162fecc3201f11ce
evidence program base buster-opt+0 d0ee728f07d55fa9
evidence program base buster-opt+1056 511625ab437a258f
evidence program base buster-opt+1584 2a32405aa73e563d
evidence program base buster-opt+2112 67c39211d45477e9
evidence program base buster-opt+2640 751b7e2a48ca9aeb
evidence program base buster-opt+3168 2dadef8ee2b01c0f
evidence program base buster-opt+3696 009fbb32f46d9ebd
evidence program base buster-opt+528 5c4178a2cb36ce09
evidence program head buster-opt+0 99d6109d43840a3b
evidence program head buster-opt+1056 c26386337f9e1234
evidence program head buster-opt+1584 13b625a021fdb5f5
evidence program head buster-opt+2112 cb11c531414fb3b8
evidence program head buster-opt+2640 bf1628f420cae110
evidence program head buster-opt+3168 134826a0bb3c7876
evidence program head buster-opt+3696 2550f70cffe5a97f
evidence program head buster-opt+528 dce387cbc1a6c4d0
evidence end

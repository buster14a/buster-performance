`buster-opt -O2`, head `dd1a7b4b6` over its base `9484ea1fc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f0bc6208f0deb615`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0002 (17 rounds) | 1.0030 (15 rounds) | 1.0050 (17 rounds) | 1.0058 (19 rounds) | 0.9978 (15 rounds) | 1.0027 (17 rounds) | 1.0024 (15 rounds) | 1.0030 (15 rounds) | **1.0025** | 1.0058 | 1.0005 | 0.46% |
| shell | 1.0001 (15 rounds) | 1.0022 (15 rounds) | 1.0004 (15 rounds) | 1.0028 (15 rounds) | 1.0010 (15 rounds) | 1.0041 (19 rounds) | 0.9993 (17 rounds) | 1.0001 (17 rounds) | **1.0012** | 1.0041 | 0.9992 | 0.94% |
| lua33 | 1.0022 (15 rounds) | 1.0017 (15 rounds) | 1.0017 (15 rounds) | 1.0018 (17 rounds) | 1.0064 (19 rounds) | 0.9996 (15 rounds) | 0.9997 (13 rounds) | 0.9999 (15 rounds) | **1.0016** | 1.0064 | 1.0001 | 0.63% |

Within the 1% gate: the slowest placement reads 1.0064.
evidence result speed buster-opt sqlite3 within 1.0058
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0041
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0064
evidence input lua33 ae759aa057977678

Compared: base `9484ea1fca1580fad62047b2f4e4bd0fb643bb53` with the tree `67694575c2bb094ee850da7c9e6d81a8411f0bd6`, head `dd1a7b4b60441b0dc71b03c441580ed07eeb1f74` with the tree `b7c5d16df33a4e8fae94ccb8cb95ca46b56e38a4`. The manifest `f0bc6208f0deb615` has the hashes of what was compared.
evidence base 9484ea1fca1580fad62047b2f4e4bd0fb643bb53 67694575c2bb094ee850da7c9e6d81a8411f0bd6
evidence head dd1a7b4b60441b0dc71b03c441580ed07eeb1f74 b7c5d16df33a4e8fae94ccb8cb95ca46b56e38a4
evidence program base buster-opt+0 9f5c87da91ae787a
evidence program base buster-opt+1056 72919bfd66aff93d
evidence program base buster-opt+1584 628311a35ec7e002
evidence program base buster-opt+2112 eb8f9aadcb44ee37
evidence program base buster-opt+2640 ad90924015acbdd7
evidence program base buster-opt+3168 5df0246057e583ed
evidence program base buster-opt+3696 d412c41b9a379c7b
evidence program base buster-opt+528 d616a22641882840
evidence program head buster-opt+0 7756f87d7b7f0114
evidence program head buster-opt+1056 09d9a20d3787d928
evidence program head buster-opt+1584 75d773fa79d88b9a
evidence program head buster-opt+2112 4af255e224915409
evidence program head buster-opt+2640 a9dad7085c087d6c
evidence program head buster-opt+3168 060cb845f689a673
evidence program head buster-opt+3696 90ede73def74033c
evidence program head buster-opt+528 42f14a1c510d2965
evidence end

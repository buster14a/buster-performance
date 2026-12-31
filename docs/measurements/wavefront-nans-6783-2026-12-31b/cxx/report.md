`buster-cxx`, head `be7bf6d07` over its base `6c8ecaa0a` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7a72c245b7a7da06`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0000 (17 rounds) | 0.9967 (17 rounds) | 0.9962 (15 rounds) | 1.0001 (17 rounds) | 0.9927 (17 rounds) | 1.0004 (17 rounds) | 1.0028 (15 rounds) | 0.9983 (15 rounds) | **0.9984** | 1.0028 | 1.0005 | 0.96% |

Within the 1% gate: the slowest placement reads 1.0028.
evidence result speed buster-cxx headers within 1.0028

Compared: base `6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009` with the tree `0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d`, head `be7bf6d076e885741dea6159f4f5412b52326ac2` with the tree `b703ed3fa42a8ea85429e54e1ac76abe4cbe4738`. The manifest `7a72c245b7a7da06` has the hashes of what was compared.
evidence base 6c8ecaa0a0b2cf7beaddca238058d9b3d29cd009 0031f6b79aa4d0ddbaca9b5a115f9531252d1c9d
evidence head be7bf6d076e885741dea6159f4f5412b52326ac2 b703ed3fa42a8ea85429e54e1ac76abe4cbe4738
evidence program base buster-cxx+0 42c21157f664cd47
evidence program base buster-cxx+1056 765e6589fce944e7
evidence program base buster-cxx+1584 c8fc76499ec07fd9
evidence program base buster-cxx+2112 98c8ae82f9a38d5f
evidence program base buster-cxx+2640 5c2702f633846b3f
evidence program base buster-cxx+3168 324c175b309fbbaf
evidence program base buster-cxx+3696 a22f387f9063b5f8
evidence program base buster-cxx+528 23a15a55bfe7f8c2
evidence program head buster-cxx+0 24c2b78aed259657
evidence program head buster-cxx+1056 e425a169c40466a9
evidence program head buster-cxx+1584 b6637cb11f36dfd3
evidence program head buster-cxx+2112 a84bad5a01b59b53
evidence program head buster-cxx+2640 0a8cdd75616805d3
evidence program head buster-cxx+3168 adcdf84fb2bc10d6
evidence program head buster-cxx+3696 cccaf63a6961964e
evidence program head buster-cxx+528 9b652afa60bd75a8
evidence end

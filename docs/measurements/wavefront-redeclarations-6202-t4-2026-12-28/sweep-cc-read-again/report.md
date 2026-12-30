`buster-cc`, head `349ad009e` over its base `0c50033cd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c8116ccd04359480`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0029 (19 rounds) | 1.0029 (19 rounds) | 1.0034 (19 rounds) | 1.0005 (19 rounds) | 1.0045 (21 rounds) | 1.0006 (19 rounds) | 1.0025 (19 rounds) | 1.0028 (17 rounds) | **1.0025** | 1.0045 | 1.0011 | 1.38% |
| shell | 1.0033 (19 rounds) | 1.0010 (17 rounds) | 1.0019 (19 rounds) | 1.0056 (23 rounds) | 1.0035 (19 rounds) | 0.9985 (21 rounds) | 1.0029 (19 rounds) | 1.0015 (17 rounds) | **1.0023** | 1.0056 | 1.0063 | 2.41% |
| lua33 | 1.0050 (21 rounds) | 1.0078 | 1.0042 (19 rounds) | 1.0064 (23 rounds) | 1.0008 (17 rounds) | 1.0065 (23 rounds) | 1.0052 (19 rounds) | 1.0043 (19 rounds) | **1.0050** | 1.0078 | 1.0020 | 0.94% |
| musl1336 | 1.0039 (19 rounds) | 1.0052 (first 1.0118) | 1.0075 | 1.0051 (first 1.0134) | 1.0073 | 1.0092 | 1.0067 | 1.0099 | **1.0069** | 1.0099 | 0.9998 | 0.90% |
| ctest220 | 1.0050 (23 rounds) | 1.0076 | 1.0088 | 1.0091 | 1.0066 | 1.0055 (23 rounds) | 1.0060 (first 1.0103) | 1.0083 | **1.0071** | 1.0091 | 1.0117 | 1.76% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| musl1336 at p528 | 1.0052 | 1.0008 | 1.05% |
| musl1336 at p1584 | 1.0051 | 0.9992 | 0.66% |
| ctest220 at p3168 | 1.0060 | 1.0133 | 2.26% |

Within the 1% gate: the slowest placement reads 1.0099.
evidence result speed buster-cc sqlite3 within 1.0045
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0056
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0078
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0099
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0091
evidence input ctest220 0b1828ccf6750458

Compared: base `0c50033cd134d35cdd21cc1d48d7047ffa3ca68a` with the tree `3ff921ca072af788522ca4ba1e9d286a4255ad9c`, head `349ad009e1a92b573f3ea9122dcef34de785e90b` with the tree `485229846afb6f1ce854626d66cc838976646c67`. The manifest `c8116ccd04359480` has the hashes of what was compared.
evidence base 0c50033cd134d35cdd21cc1d48d7047ffa3ca68a 3ff921ca072af788522ca4ba1e9d286a4255ad9c
evidence head 349ad009e1a92b573f3ea9122dcef34de785e90b 485229846afb6f1ce854626d66cc838976646c67
evidence program base buster-cc+0 bf82ab77767f290b
evidence program base buster-cc+1056 710a388fc52d5d2d
evidence program base buster-cc+1584 7ac8d281abbcc8d0
evidence program base buster-cc+2112 135c2f6be2b8c0cb
evidence program base buster-cc+2640 1878478c3f4ed91f
evidence program base buster-cc+3168 5d4321df4511ed08
evidence program base buster-cc+3696 50c670b23a5a2c51
evidence program base buster-cc+528 f61be153e8330762
evidence program head buster-cc+0 ea75cc1bccd4703a
evidence program head buster-cc+1056 14f883c7681607be
evidence program head buster-cc+1584 50a45189616cb13e
evidence program head buster-cc+2112 82028e8b5cb18bc5
evidence program head buster-cc+2640 93186fa88dd8a39a
evidence program head buster-cc+3168 3b28f41b98558ce1
evidence program head buster-cc+3696 e84f4f6b58537cf4
evidence program head buster-cc+528 18b10285c5decf3b
evidence end

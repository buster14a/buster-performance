`buster-cc`, head `8e96a9df2` over its base `2e171310f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f49c63c17c31a4e4`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0006 (15 rounds) | 1.0065 (21 rounds) | 0.9992 (15 rounds) | 1.0001 (15 rounds) | 1.0012 (15 rounds) | 0.9991 (15 rounds) | 1.0045 (15 rounds) | 1.0040 (15 rounds) | **1.0019** | 1.0065 | 0.9988 | 2.10% |
| shell | 0.9997 (17 rounds) | 0.9992 (17 rounds) | 0.9994 (17 rounds) | 0.9992 (17 rounds) | 1.0022 (17 rounds) | 1.0002 (15 rounds) | 1.0032 (17 rounds) | 0.9986 (17 rounds) | **1.0002** | 1.0032 | 0.9998 | 0.75% |

Within the 1% gate: the slowest placement reads 1.0065.
evidence result speed buster-cc sqlite3 within 1.0065
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0032
evidence input shell 3c93cce10b411fd2

Compared: base `2e171310fce52cd0307a8fbc513c6270e79eb66e` with the tree `251f6848c80e20c0f194d90f2e013f1f6d6033f5`, head `8e96a9df2db71c3b0e950b32b606632913023cd5` with the tree `a6103131f91c9959082273fa13743cbd67b2f441`. The manifest `f49c63c17c31a4e4` has the hashes of what was compared.
evidence base 2e171310fce52cd0307a8fbc513c6270e79eb66e 251f6848c80e20c0f194d90f2e013f1f6d6033f5
evidence head 8e96a9df2db71c3b0e950b32b606632913023cd5 a6103131f91c9959082273fa13743cbd67b2f441
evidence program base buster-cc+0 7693163a6a7c5164
evidence program base buster-cc+1056 014aef00e17586c4
evidence program base buster-cc+1584 0deb8951b5cd9655
evidence program base buster-cc+2112 97dbe88ee6bbbcd3
evidence program base buster-cc+2640 843dd0ba36aae945
evidence program base buster-cc+3168 62265d35761b7a86
evidence program base buster-cc+3696 0ceee29054ace2cc
evidence program base buster-cc+528 efe05dfa8230b6b0
evidence program head buster-cc+0 7693163a6a7c5164
evidence program head buster-cc+1056 014aef00e17586c4
evidence program head buster-cc+1584 0deb8951b5cd9655
evidence program head buster-cc+2112 97dbe88ee6bbbcd3
evidence program head buster-cc+2640 843dd0ba36aae945
evidence program head buster-cc+3168 62265d35761b7a86
evidence program head buster-cc+3696 0ceee29054ace2cc
evidence program head buster-cc+528 efe05dfa8230b6b0
evidence end

`buster-cc`, head `8e96a9df2` over its base `2e171310f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5cbbd818f13104d6`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0232 (first 1.0258) | 1.0252 (first 1.0209) | 1.0217 (first 1.0206) | 1.0232 (first 1.0202) | 1.0228 (first 1.0210) | 1.0227 (first 1.0231) | 1.0195 (first 1.0215) | 1.0194 (first 1.0220) | **1.0222** | 1.0252 | 0.9992 | 0.97% |
| shell | 1.0639 (first 1.0671) | 1.0618 (first 1.0622) | 1.0617 (first 1.0624) | 1.0630 (first 1.0646) | 1.0589 (first 1.0678) | 1.0620 (first 1.0631) | 1.0624 (first 1.0645) | 1.0633 (first 1.0634) | **1.0621** | 1.0639 | 1.0005 | 0.77% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p0 | 1.0232 | 0.9971 | 1.03% |
| sqlite3 at p528 | 1.0252 | 1.0007 | 0.39% |
| sqlite3 at p1056 | 1.0217 | 0.9977 | 1.04% |
| sqlite3 at p1584 | 1.0232 | 0.9998 | 0.22% |
| sqlite3 at p2112 | 1.0228 | 0.9990 | 0.34% |
| sqlite3 at p2640 | 1.0227 | 0.9984 | 0.72% |
| sqlite3 at p3168 | 1.0195 | 1.0020 | 1.26% |
| sqlite3 at p3696 | 1.0194 | 1.0019 | 1.63% |
| shell at p0 | 1.0639 | 0.9985 | 0.43% |
| shell at p528 | 1.0618 | 0.9999 | 0.85% |
| shell at p1056 | 1.0617 | 0.9976 | 1.11% |
| shell at p1584 | 1.0630 | 0.9991 | 0.58% |
| shell at p2112 | 1.0589 | 1.0036 | 1.89% |
| shell at p2640 | 1.0620 | 0.9969 | 0.85% |
| shell at p3168 | 1.0624 | 1.0001 | 1.42% |
| shell at p3696 | 1.0633 | 1.0017 | 0.81% |

**Over the 1% gate**: the slowest placement reads 1.0639.
evidence result speed buster-cc sqlite3 over 1.0252
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell over 1.0639
evidence input shell 3c93cce10b411fd2

Compared: base `2e171310fce52cd0307a8fbc513c6270e79eb66e` with the tree `251f6848c80e20c0f194d90f2e013f1f6d6033f5`, head `8e96a9df2db71c3b0e950b32b606632913023cd5` with the tree `a6103131f91c9959082273fa13743cbd67b2f441`. The manifest `5cbbd818f13104d6` has the hashes of what was compared.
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
evidence program head buster-cc+0 e1a6a0905e60ff30
evidence program head buster-cc+1056 ff77188271bbe190
evidence program head buster-cc+1584 ad965cb843e60fec
evidence program head buster-cc+2112 0b0b44a71c36ec3b
evidence program head buster-cc+2640 19fefa0bd7b19862
evidence program head buster-cc+3168 fdadc0a10f8ac28c
evidence program head buster-cc+3696 4c2cd12b7afb7e77
evidence program head buster-cc+528 af5a25e9a55a0f0e
evidence end

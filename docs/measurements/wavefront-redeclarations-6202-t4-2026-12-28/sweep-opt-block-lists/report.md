`buster-opt -O2`, head `423784206` over its base `050e9117b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ddb662d82f0ac2b1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 (15 rounds) | 1.0022 (15 rounds) | 1.0054 (17 rounds) | 1.0000 (15 rounds) | 0.9956 (15 rounds) | 0.9994 (15 rounds) | 0.9905 (15 rounds) | 1.0010 (15 rounds) | **0.9991** | 1.0054 | 1.0001 | 0.62% |
| shell | 0.9994 (15 rounds) | 1.0002 (15 rounds) | 1.0058 (19 rounds) | 1.0031 (15 rounds) | 1.0068 (23 rounds) | 1.0016 (15 rounds) | 0.9969 (15 rounds) | 1.0037 (15 rounds) | **1.0022** | 1.0068 | 0.9994 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0068.
evidence result speed buster-opt sqlite3 within 1.0054
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0068
evidence input shell 3c93cce10b411fd2

Compared: base `050e9117b9cfe11fd044aa13e3459f9e8c08a0a6` with the tree `030c3f735af42de8855f889c37c5599ec794623b`, head `423784206c0bf96baa728fedb308bf6ad531aa77` with the tree `e0f6498ae958a3727a8f9940829983e466a62778`. The manifest `ddb662d82f0ac2b1` has the hashes of what was compared.
evidence base 050e9117b9cfe11fd044aa13e3459f9e8c08a0a6 030c3f735af42de8855f889c37c5599ec794623b
evidence head 423784206c0bf96baa728fedb308bf6ad531aa77 e0f6498ae958a3727a8f9940829983e466a62778
evidence program base buster-opt+0 630216d538a3a660
evidence program base buster-opt+1056 08d134b74e9f5ef6
evidence program base buster-opt+1584 6be346900ff86abe
evidence program base buster-opt+2112 365460b925ee99bc
evidence program base buster-opt+2640 84fc7d4a56d82b34
evidence program base buster-opt+3168 7bbb40d4258ddf7e
evidence program base buster-opt+3696 f19b4eaab7b6b610
evidence program base buster-opt+528 22567a81bbde4dd4
evidence program head buster-opt+0 8671e7cb916e6515
evidence program head buster-opt+1056 207028f1fd33f06d
evidence program head buster-opt+1584 ff0c546d4accd5b5
evidence program head buster-opt+2112 b22cff7c8dd7d769
evidence program head buster-opt+2640 6ee2e7345d798487
evidence program head buster-opt+3168 b61a0c619188f157
evidence program head buster-opt+3696 db6877600c031797
evidence program head buster-opt+528 a0bbc1c8a0779617
evidence end

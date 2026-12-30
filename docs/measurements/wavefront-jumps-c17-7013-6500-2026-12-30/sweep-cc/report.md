`buster-cc`, head `a9f0d58fe` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3f496b87dea7d54d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (17 rounds) | 1.0047 (19 rounds) | 1.0023 (17 rounds) | 0.9993 (17 rounds) | 1.0020 (17 rounds) | 1.0019 (17 rounds) | 0.9980 (17 rounds) | 0.9981 (17 rounds) | **1.0009** | 1.0047 | 1.0010 | 0.63% |
| shell | 1.0020 (17 rounds) | 1.0001 (15 rounds) | 1.0048 (19 rounds) | 0.9949 (17 rounds) | 1.0027 (19 rounds) | 0.9948 (17 rounds) | 1.0021 (17 rounds) | 0.9975 (17 rounds) | **0.9998** | 1.0048 | 1.0019 | 1.87% |

Within the 1% gate: the slowest placement reads 1.0048.
evidence result speed buster-cc sqlite3 within 1.0047
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0048
evidence input shell 3c93cce10b411fd2

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `a9f0d58fe9e30815d5593ea76d4bba02b17a20d8` with the tree `4038a9e1f069d56a940868311b5812d3950d35de`. The manifest `3f496b87dea7d54d` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head a9f0d58fe9e30815d5593ea76d4bba02b17a20d8 4038a9e1f069d56a940868311b5812d3950d35de
evidence program base buster-cc+0 e2edffc9e4e7d68b
evidence program base buster-cc+1056 62d3d32c532f7932
evidence program base buster-cc+1584 cec933f847023064
evidence program base buster-cc+2112 e709fab682ee5029
evidence program base buster-cc+2640 bfd2dfd481b50caf
evidence program base buster-cc+3168 1b060ef1e8cee19a
evidence program base buster-cc+3696 f5417dbf8ee1576a
evidence program base buster-cc+528 4cb84daf8df95381
evidence program head buster-cc+0 060766b5cd0ab9fb
evidence program head buster-cc+1056 dcc3aff25fbd736d
evidence program head buster-cc+1584 b06d6967234d8222
evidence program head buster-cc+2112 5a2d6e54799e6fbb
evidence program head buster-cc+2640 a62421af341252b3
evidence program head buster-cc+3168 f0d71cd4b2001607
evidence program head buster-cc+3696 bbcbacd435ce96d4
evidence program head buster-cc+528 a87125391dd47270
evidence end

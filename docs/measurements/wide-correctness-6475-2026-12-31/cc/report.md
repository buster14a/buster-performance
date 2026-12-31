`buster-cc`, head `5258641ae` over its base `00c4f1354` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `761397a2a04e8aa6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9974 (17 rounds) | 1.0028 (17 rounds) | 1.0010 (17 rounds) | 0.9989 (17 rounds) | 1.0055 (21 rounds) | 1.0034 (17 rounds) | 1.0033 (17 rounds) | 1.0058 (21 rounds) | **1.0022** | 1.0058 | 1.0000 | 0.73% |
| shell | 0.9974 (17 rounds) | 0.9974 (17 rounds) | 1.0032 (17 rounds) | 0.9953 (15 rounds) | 1.0002 (15 rounds) | 0.9949 (15 rounds) | 1.0007 (17 rounds) | 1.0019 (17 rounds) | **0.9989** | 1.0032 | 1.0006 | 1.40% |

Within the 1% gate: the slowest placement reads 1.0058.
evidence result speed buster-cc sqlite3 within 1.0058
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0032
evidence input shell 3c93cce10b411fd2

Compared: base `00c4f13545d6069dea482620e79df6b9d09d778f` with the tree `c1516a8aff7b6844c33ffd6f1672f84f9fc092e3`, head `5258641aeb353b437ec008767ab59bad2867cd68` with the tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`. The manifest `761397a2a04e8aa6` has the hashes of what was compared.
evidence base 00c4f13545d6069dea482620e79df6b9d09d778f c1516a8aff7b6844c33ffd6f1672f84f9fc092e3
evidence head 5258641aeb353b437ec008767ab59bad2867cd68 ea6109374d5db50ff94a8a8a7c79ac022ff44b61
evidence program base buster-cc+0 744e9fc557cf4b48
evidence program base buster-cc+1056 311f9728d01fdedf
evidence program base buster-cc+1584 c581bd27c9938900
evidence program base buster-cc+2112 b63599f607b0237b
evidence program base buster-cc+2640 2cb7ee9246448eb8
evidence program base buster-cc+3168 c31a9ea71fec51c5
evidence program base buster-cc+3696 4a52a7e387f50dce
evidence program base buster-cc+528 bdabccd8463e693f
evidence program head buster-cc+0 7c1560bf1a1debe5
evidence program head buster-cc+1056 b2f38ba824207fc5
evidence program head buster-cc+1584 73a530bb93c06060
evidence program head buster-cc+2112 19c2586d46a5bda5
evidence program head buster-cc+2640 19f82f695861209d
evidence program head buster-cc+3168 41654bd72bcb8744
evidence program head buster-cc+3696 a15f1e69ee930e94
evidence program head buster-cc+528 17909fb881d44fca
evidence end

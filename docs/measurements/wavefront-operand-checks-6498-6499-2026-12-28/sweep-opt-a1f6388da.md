`buster-opt -O2`, head `a1f6388da` over its base `9662e1a38` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `cf7b9af02fcebc49`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0075 | 1.0053 (17 rounds) | 1.0027 (15 rounds) | 0.9934 (15 rounds) | 1.0043 (17 rounds) | 1.0007 (15 rounds) | 1.0083 | 1.0064 (23 rounds) | **1.0036** | 1.0083 | 0.9999 | 2.01% |
| shell | 1.0054 (19 rounds) | 1.0029 (17 rounds) | 1.0058 (21 rounds) | 0.9982 (15 rounds) | 1.0022 (15 rounds) | 0.9999 (15 rounds) | 1.0079 | 1.0087 | **1.0039** | 1.0087 | 1.0007 | 1.16% |

Within the 1% gate: the slowest placement reads 1.0087.
evidence result speed buster-opt sqlite3 within 1.0083
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0087
evidence input shell 3c93cce10b411fd2

Compared: base `9662e1a3854b6c28327e29301f1289c4462b1479` with the tree `863bc9ed23668bc7416dc99e3146337a7210988e`, head `a1f6388da19a9b2bd92cf6e4623ef9142c9f0234` with the tree `2e410f7a271384970ce247f0abeff0f7c0bdccf7`. The manifest `cf7b9af02fcebc49` has the hashes of what was compared.
evidence base 9662e1a3854b6c28327e29301f1289c4462b1479 863bc9ed23668bc7416dc99e3146337a7210988e
evidence head a1f6388da19a9b2bd92cf6e4623ef9142c9f0234 2e410f7a271384970ce247f0abeff0f7c0bdccf7
evidence program base buster-opt+0 d8d55d344b8ced6f
evidence program base buster-opt+1056 f3dc5b4fc303b2c4
evidence program base buster-opt+1584 33b8d01979af6a3c
evidence program base buster-opt+2112 a169c479f25f9f2c
evidence program base buster-opt+2640 238e20b4164cfbfb
evidence program base buster-opt+3168 1ebfc4675a851c39
evidence program base buster-opt+3696 9845daf850035124
evidence program base buster-opt+528 4216e80b14f652c0
evidence program head buster-opt+0 b0d6145a57c8f367
evidence program head buster-opt+1056 4f99c5fb81810e50
evidence program head buster-opt+1584 77b31ce66c771551
evidence program head buster-opt+2112 0d5be113d2674972
evidence program head buster-opt+2640 759ba9632b5087cf
evidence program head buster-opt+3168 a3f37f539384ec7b
evidence program head buster-opt+3696 923cec96f9b8087b
evidence program head buster-opt+528 8d8c56888c6e4f4e
evidence end

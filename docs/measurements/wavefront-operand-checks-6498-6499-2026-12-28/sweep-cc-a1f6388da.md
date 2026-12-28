`buster-cc`, head `a1f6388da` over its base `9662e1a38` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6b14d70739a9b169`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9989 (17 rounds) | 1.0033 (17 rounds) | 0.9974 (17 rounds) | 1.0001 (17 rounds) | 1.0021 (15 rounds) | 1.0014 (15 rounds) | 0.9979 (15 rounds) | 0.9970 (15 rounds) | **0.9998** | 1.0033 | 1.0001 | 1.75% |
| shell | 1.0034 (17 rounds) | 1.0000 (17 rounds) | 0.9969 (19 rounds) | 1.0037 (19 rounds) | 1.0024 (17 rounds) | 1.0052 (19 rounds) | 0.9996 (17 rounds) | 0.9945 (17 rounds) | **1.0007** | 1.0052 | 1.0031 | 1.25% |
| lua33 | 0.9988 (15 rounds) | 1.0097 (first 1.0103) | 1.0034 (15 rounds) | 0.9994 (15 rounds) | 0.9943 (15 rounds) | 1.0077 | 1.0069 (23 rounds) | 0.9896 (15 rounds) | **1.0012** | 1.0097 | 1.0022 | 0.99% |
| musl1336 | 1.0026 (17 rounds) | 1.0026 (17 rounds) | 0.9992 (19 rounds) | 0.9984 (21 rounds) | 0.9971 (17 rounds) | 1.0033 (15 rounds) | 0.9986 (19 rounds) | 0.9952 (17 rounds) | **0.9996** | 1.0033 | 0.9995 | 1.10% |
| ctest220 | 1.0048 (21 rounds) | 1.0087 | 1.0026 (19 rounds) | 1.0030 (23 rounds) | 1.0001 (19 rounds) | 1.0045 (first 1.0139) | 1.0054 (21 rounds) | 1.0004 (21 rounds) | **1.0037** | 1.0087 | 1.0067 | 1.15% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p528 | 1.0097 | 1.0032 | 0.89% |
| ctest220 at p2640 | 1.0045 | 1.0078 | 1.25% |

Within the 1% gate: the slowest placement reads 1.0097.
evidence result speed buster-cc sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0052
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0097
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0033
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0087
evidence input ctest220 0b1828ccf6750458

Compared: base `9662e1a3854b6c28327e29301f1289c4462b1479` with the tree `863bc9ed23668bc7416dc99e3146337a7210988e`, head `a1f6388da19a9b2bd92cf6e4623ef9142c9f0234` with the tree `2e410f7a271384970ce247f0abeff0f7c0bdccf7`. The manifest `6b14d70739a9b169` has the hashes of what was compared.
evidence base 9662e1a3854b6c28327e29301f1289c4462b1479 863bc9ed23668bc7416dc99e3146337a7210988e
evidence head a1f6388da19a9b2bd92cf6e4623ef9142c9f0234 2e410f7a271384970ce247f0abeff0f7c0bdccf7
evidence program base buster-cc+0 877cb3f79b881609
evidence program base buster-cc+1056 4e624c735ab5b42e
evidence program base buster-cc+1584 90c69fd279b72dba
evidence program base buster-cc+2112 bc8d13affbde8770
evidence program base buster-cc+2640 6d9d1a2affbf000f
evidence program base buster-cc+3168 24d42b0a0660dce2
evidence program base buster-cc+3696 057135f787e83e2a
evidence program base buster-cc+528 c93897864b4d866f
evidence program head buster-cc+0 ce3f32d0afe25011
evidence program head buster-cc+1056 b03c42aef342cbde
evidence program head buster-cc+1584 7a8050782e038a48
evidence program head buster-cc+2112 2339e4c50fa08e8f
evidence program head buster-cc+2640 713ec18834092836
evidence program head buster-cc+3168 f5e3e9d086837996
evidence program head buster-cc+3696 d8ff2a5aeede7dac
evidence program head buster-cc+528 a2d1b3f0fba9f20f
evidence end

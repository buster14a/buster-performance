`buster-cc`, head `d3f1ffd62` over its base `f76995792` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a10727c9a2c8e956`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0004 (17 rounds) | 1.0021 (17 rounds) | 0.9948 (17 rounds) | 1.0013 (15 rounds) | 1.0001 (17 rounds) | 1.0015 (17 rounds) | 1.0009 (17 rounds) | 1.0017 (17 rounds) | **1.0004** | 1.0021 | 0.9992 | 0.95% |
| shell | 0.9965 (15 rounds) | 0.9991 (15 rounds) | 0.9983 (15 rounds) | 0.9977 (15 rounds) | 1.0022 (17 rounds) | 1.0026 (15 rounds) | 0.9983 (17 rounds) | 1.0013 (15 rounds) | **0.9995** | 1.0026 | 1.0016 | 2.26% |

Within the 1% gate: the slowest placement reads 1.0026.
evidence result speed buster-cc sqlite3 within 1.0021
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0026
evidence input shell 3c93cce10b411fd2

Compared: base `f76995792952c7bd3fd0cc9cb8de23e4b2696b4f` with the tree `8e811fec6081b02467a15d47551ef4e7b330094e`, head `d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c` with the tree `638c2d3d7b196649e391be1ed5d76b14e36eb2af`. The manifest `a10727c9a2c8e956` has the hashes of what was compared.
evidence base f76995792952c7bd3fd0cc9cb8de23e4b2696b4f 8e811fec6081b02467a15d47551ef4e7b330094e
evidence head d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c 638c2d3d7b196649e391be1ed5d76b14e36eb2af
evidence program base buster-cc+0 186017b353dc102a
evidence program base buster-cc+1056 993a50b867cc474a
evidence program base buster-cc+1584 60077bef73c95223
evidence program base buster-cc+2112 563d802668d782be
evidence program base buster-cc+2640 3ae96bdb2b67f7d4
evidence program base buster-cc+3168 35727f3e2393b213
evidence program base buster-cc+3696 34e265fe36627ca3
evidence program base buster-cc+528 b2fae8314125d852
evidence program head buster-cc+0 ccce4bd449c4f4b8
evidence program head buster-cc+1056 a0a474302a57617a
evidence program head buster-cc+1584 63822a99f79e4479
evidence program head buster-cc+2112 7a958dc37950d1df
evidence program head buster-cc+2640 1ab6fe1d2d6cdec0
evidence program head buster-cc+3168 6e8959d34ff1f131
evidence program head buster-cc+3696 0d9d9e42ec8fd069
evidence program head buster-cc+528 0ea9eb9d5f871f87
evidence end

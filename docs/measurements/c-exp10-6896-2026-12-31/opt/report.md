`buster-opt -O2`, head `e6bcd38b2` over its base `121f20e2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0d6abb9fc6bfbbb4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0032 (15 rounds) | 0.9990 (15 rounds) | 0.9982 (15 rounds) | 1.0010 (15 rounds) | 1.0059 (17 rounds) | 0.9980 (15 rounds) | 0.9993 (15 rounds) | 1.0002 (15 rounds) | **1.0006** | 1.0059 | 1.0000 | 0.79% |
| shell | 0.9964 (15 rounds) | 0.9995 (15 rounds) | 1.0013 (15 rounds) | 1.0013 (15 rounds) | 1.0003 (15 rounds) | 0.9996 (15 rounds) | 1.0015 (15 rounds) | 0.9946 (15 rounds) | **0.9993** | 1.0015 | 1.0006 | 1.32% |
| lua33 | 0.9997 (15 rounds) | 0.9995 (15 rounds) | 1.0008 (15 rounds) | 1.0017 (15 rounds) | 0.9995 (15 rounds) | 1.0019 (15 rounds) | 0.9993 (17 rounds) | 0.9987 (15 rounds) | **1.0001** | 1.0019 | 0.9995 | 0.73% |
| musl1336 | 0.9970 (17 rounds) | 1.0020 (17 rounds) | 1.0018 (17 rounds) | 0.9982 (17 rounds) | 0.9992 (17 rounds) | 0.9997 (15 rounds) | 0.9929 (19 rounds) | 1.0024 (17 rounds) | **0.9992** | 1.0024 | 1.0040 | 1.16% |
| ctest220 | 1.0007 (17 rounds) | 0.9988 (17 rounds) | 1.0004 (17 rounds) | 0.9984 (17 rounds) | 1.0027 (19 rounds) | 1.0020 (17 rounds) | 1.0005 (19 rounds) | 1.0018 (17 rounds) | **1.0007** | 1.0027 | 0.9984 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0059.
evidence result speed buster-opt sqlite3 within 1.0059
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0015
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0019
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0024
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0027
evidence input ctest220 0b1828ccf6750458

Compared: base `121f20e2cd45f65504e7a6a24e8e15cac48b23d1` with the tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`, head `e6bcd38b266f5020743cb1476d4c4b1e7885395d` with the tree `b498f8b3eaf41a8133524889f83908f91e3d3951`. The manifest `0d6abb9fc6bfbbb4` has the hashes of what was compared.
evidence base 121f20e2cd45f65504e7a6a24e8e15cac48b23d1 ea6109374d5db50ff94a8a8a7c79ac022ff44b61
evidence head e6bcd38b266f5020743cb1476d4c4b1e7885395d b498f8b3eaf41a8133524889f83908f91e3d3951
evidence program base buster-opt+0 f70e7174b4531744
evidence program base buster-opt+1056 2d61c322e0d30349
evidence program base buster-opt+1584 f43837ece5705d45
evidence program base buster-opt+2112 a253966bd04f65be
evidence program base buster-opt+2640 04d5ec39ef565025
evidence program base buster-opt+3168 bd0c52e273ea047e
evidence program base buster-opt+3696 a3771cdc7c77ed33
evidence program base buster-opt+528 ae2b85b3be5e9c83
evidence program head buster-opt+0 aa8379ad1f6c7c77
evidence program head buster-opt+1056 58fee7e9fff78e9a
evidence program head buster-opt+1584 496d1a9b38c57fcb
evidence program head buster-opt+2112 6e57210e7f16b552
evidence program head buster-opt+2640 2da976695a124fc3
evidence program head buster-opt+3168 57df6ab1f38e769b
evidence program head buster-opt+3696 ef3a64b3f937ca43
evidence program head buster-opt+528 b84aaf18c9439e9d
evidence end

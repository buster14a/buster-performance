`buster-cc`, head `e6bcd38b2` over its base `121f20e2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `289a1fa1754455e8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0017 (15 rounds) | 0.9975 (15 rounds) | 1.0021 (17 rounds) | 0.9997 (17 rounds) | 0.9982 (17 rounds) | 0.9970 (15 rounds) | 0.9991 (17 rounds) | 1.0010 (17 rounds) | **0.9995** | 1.0021 | 1.0005 | 1.01% |
| shell | 1.0020 (17 rounds) | 0.9993 (17 rounds) | 0.9977 (17 rounds) | 0.9993 (17 rounds) | 1.0026 (17 rounds) | 0.9991 (17 rounds) | 1.0004 (17 rounds) | 0.9982 (15 rounds) | **0.9998** | 1.0026 | 1.0006 | 0.82% |
| lua33 | 0.9988 (15 rounds) | 1.0018 (15 rounds) | 0.9964 (17 rounds) | 1.0011 (17 rounds) | 0.9985 (15 rounds) | 0.9991 (17 rounds) | 1.0000 (15 rounds) | 0.9995 (15 rounds) | **0.9994** | 1.0018 | 1.0009 | 1.43% |
| musl1336 | 0.9983 (17 rounds) | 0.9976 (17 rounds) | 1.0023 (17 rounds) | 1.0011 | 0.9973 (15 rounds) | 0.9972 (17 rounds) | 1.0035 (15 rounds) | 0.9988 (15 rounds) | **0.9995** | 1.0035 | 1.0002 | 0.60% |
| ctest220 | 1.0008 (19 rounds) | 0.9984 (19 rounds) | 0.9980 (19 rounds) | 1.0003 (19 rounds) | 0.9998 (21 rounds) | 0.9955 (21 rounds) | 1.0003 (21 rounds) | 0.9993 (19 rounds) | **0.9990** | 1.0008 | 1.0019 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0035.
evidence result speed buster-cc sqlite3 within 1.0021
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0026
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0018
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0035
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0008
evidence input ctest220 0b1828ccf6750458

Compared: base `121f20e2cd45f65504e7a6a24e8e15cac48b23d1` with the tree `ea6109374d5db50ff94a8a8a7c79ac022ff44b61`, head `e6bcd38b266f5020743cb1476d4c4b1e7885395d` with the tree `b498f8b3eaf41a8133524889f83908f91e3d3951`. The manifest `289a1fa1754455e8` has the hashes of what was compared.
evidence base 121f20e2cd45f65504e7a6a24e8e15cac48b23d1 ea6109374d5db50ff94a8a8a7c79ac022ff44b61
evidence head e6bcd38b266f5020743cb1476d4c4b1e7885395d b498f8b3eaf41a8133524889f83908f91e3d3951
evidence program base buster-cc+0 7c1560bf1a1debe5
evidence program base buster-cc+1056 b2f38ba824207fc5
evidence program base buster-cc+1584 73a530bb93c06060
evidence program base buster-cc+2112 19c2586d46a5bda5
evidence program base buster-cc+2640 19f82f695861209d
evidence program base buster-cc+3168 41654bd72bcb8744
evidence program base buster-cc+3696 a15f1e69ee930e94
evidence program base buster-cc+528 17909fb881d44fca
evidence program head buster-cc+0 7e115b5719e09750
evidence program head buster-cc+1056 2c4b59b2653c1b4a
evidence program head buster-cc+1584 28cbcd528739c586
evidence program head buster-cc+2112 3a9da97e72561199
evidence program head buster-cc+2640 8aeca8600a7bffd2
evidence program head buster-cc+3168 799b11db48b3922f
evidence program head buster-cc+3696 bc172ed7b91f4028
evidence program head buster-cc+528 d84ba1dcd0d12aac
evidence end

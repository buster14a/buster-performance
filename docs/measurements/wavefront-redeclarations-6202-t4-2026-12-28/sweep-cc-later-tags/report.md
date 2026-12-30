`buster-cc`, head `097e13554` over its base `b697bdf1d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `48c6c4c5cb77388d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9982 (19 rounds) | 1.0006 (19 rounds) | 1.0002 (19 rounds) | 0.9988 (19 rounds) | 0.9999 (19 rounds) | 1.0001 (19 rounds) | 0.9978 (19 rounds) | 0.9974 (19 rounds) | **0.9991** | 1.0006 | 1.0017 | 1.48% |
| shell | 0.9949 (23 rounds) | 1.0017 (19 rounds) | 1.0023 (17 rounds) | 1.0010 (19 rounds) | 0.9976 (17 rounds) | 1.0016 (19 rounds) | 1.0009 (17 rounds) | 0.9984 (17 rounds) | **0.9998** | 1.0023 | 1.0032 | 0.91% |
| lua33 | 1.0043 (23 rounds) | 1.0018 (17 rounds) | 1.0022 (17 rounds) | 1.0024 (17 rounds) | 0.9974 (17 rounds) | 1.0025 (17 rounds) | 1.0022 (21 rounds) | 1.0007 (17 rounds) | **1.0017** | 1.0043 | 1.0004 | 0.83% |
| musl1336 | 0.9983 (21 rounds) | 0.9968 (21 rounds) | 1.0028 (19 rounds) | 1.0001 (19 rounds) | 0.9992 (21 rounds) | 1.0049 (23 rounds) | 1.0003 (17 rounds) | 0.9981 (19 rounds) | **1.0001** | 1.0049 | 0.9997 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0049.
evidence result speed buster-cc sqlite3 within 1.0006
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0023
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0043
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0049
evidence input musl1336 704cedacf9b758d1

Compared: base `b697bdf1d6cd04f865f5edf4ebee26f49ac8a800` with the tree `f2e1141c64a55702d33182dac0402e3c1351b231`, head `097e13554ebeebbb0b2abf34159db3792bd2e3b8` with the tree `73f958184c530c183d0ce771522e82298ff4235d`. The manifest `48c6c4c5cb77388d` has the hashes of what was compared.
evidence base b697bdf1d6cd04f865f5edf4ebee26f49ac8a800 f2e1141c64a55702d33182dac0402e3c1351b231
evidence head 097e13554ebeebbb0b2abf34159db3792bd2e3b8 73f958184c530c183d0ce771522e82298ff4235d
evidence program base buster-cc+0 67ef8785cb429470
evidence program base buster-cc+1056 e7a525182ec963ba
evidence program base buster-cc+1584 854b7d314f1ffffc
evidence program base buster-cc+2112 2166bde091c95229
evidence program base buster-cc+2640 7bb3b5a6aed62cde
evidence program base buster-cc+3168 0f10333e5bce37ad
evidence program base buster-cc+3696 46a9b03e596cfb77
evidence program base buster-cc+528 e5cdd7c3ee851693
evidence program head buster-cc+0 7179973922121fe3
evidence program head buster-cc+1056 6c3b40d4ae341df9
evidence program head buster-cc+1584 5bb8e1d90079defa
evidence program head buster-cc+2112 41b58db99f7c89a3
evidence program head buster-cc+2640 5ef4ae1059f91b5d
evidence program head buster-cc+3168 19264c0519e0bc99
evidence program head buster-cc+3696 294c2cc682b6560a
evidence program head buster-cc+528 5ed548d434b250f1
evidence end

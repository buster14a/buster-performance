`buster-opt -O2`, head `398d89625` over its base `886c9a140` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `81c4e65e70883cc5`): after-itself medians in the order main, head, head-again, main-again (even sets) and head-again, main-again, main, head (odd sets), 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9939 (15 rounds) | 0.9977 (15 rounds) | 0.9942 (15 rounds) | 0.9920 (15 rounds) | 0.9922 (13 rounds) | 0.9929 (15 rounds) | 0.9953 (15 rounds) | 0.9894 (15 rounds) | **0.9935** | 0.9977 | 1.0001 | 0.67% |
| shell | 0.9966 (15 rounds) | 0.9986 (15 rounds) | 0.9977 (15 rounds) | 0.9966 (15 rounds) | 1.0004 (15 rounds) | 1.0014 (15 rounds) | 1.0005 (15 rounds) | 0.9975 (15 rounds) | **0.9987** | 1.0014 | 0.9999 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0014.
evidence result speed buster-opt sqlite3 within 0.9977
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0014
evidence input shell 3c93cce10b411fd2

Compared: base `886c9a1408d7c34f16e556ddbc3d32ce63b24ddb` with the tree `d4f41a476bd160707fcabf05ae68f893185f6be8`, head `398d896259fee78ce7d6070f7c6666730c3d4cff` with the tree `33e583446b3f6e08e16dc72c28987e30d4e66c89`. The manifest `81c4e65e70883cc5` has the hashes of what was compared.
evidence base 886c9a1408d7c34f16e556ddbc3d32ce63b24ddb d4f41a476bd160707fcabf05ae68f893185f6be8
evidence head 398d896259fee78ce7d6070f7c6666730c3d4cff 33e583446b3f6e08e16dc72c28987e30d4e66c89
evidence program base buster-opt+0 162fc02ad723c33c
evidence program base buster-opt+1056 a87f01752f536282
evidence program base buster-opt+1584 02a1ab53b948950f
evidence program base buster-opt+2112 1b6c45ef36bf9152
evidence program base buster-opt+2640 209e0dbe5e297a33
evidence program base buster-opt+3168 9475ebf443454fdf
evidence program base buster-opt+3696 d5a447262a68730f
evidence program base buster-opt+528 b15d10fd9c0686a2
evidence program head buster-opt+0 ff9cb3e3f5cb9ce0
evidence program head buster-opt+1056 c7d125ab326154ec
evidence program head buster-opt+1584 af75c5242a97df3c
evidence program head buster-opt+2112 bfce4197dce37b3e
evidence program head buster-opt+2640 ce2bdd6ae1b4eef1
evidence program head buster-opt+3168 0f9a5a10e33103ae
evidence program head buster-opt+3696 f07520fac33fbf5d
evidence program head buster-opt+528 65cfee1b3806e2eb
evidence end

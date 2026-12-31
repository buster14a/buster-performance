`buster-opt -O2`, head `ac86a5d09` over its base `2b43a623b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1a81d86cb708d752`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0016 (15 rounds) | 1.0018 (15 rounds) | 1.0014 (15 rounds) | 0.9991 (15 rounds) | 1.0005 (15 rounds) | 1.0024 (15 rounds) | 1.0026 (15 rounds) | 0.9995 (15 rounds) | **1.0011** | 1.0026 | 1.0012 | 0.92% |
| shell | 1.0011 (13 rounds) | 1.0000 (15 rounds) | 0.9990 (15 rounds) | 1.0002 (15 rounds) | 0.9992 (15 rounds) | 0.9978 (15 rounds) | 1.0017 (15 rounds) | 1.0011 (15 rounds) | **1.0000** | 1.0017 | 0.9979 | 1.42% |

Within the 1% gate: the slowest placement reads 1.0026.
evidence result speed buster-opt sqlite3 within 1.0026
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0017
evidence input shell 3c93cce10b411fd2

Compared: base `2b43a623bb14fc6b0488c6b25960444bfe9bf47a` with the tree `b21092390b7ebbf967574fa9954c1df62aa533d0`, head `ac86a5d097471474ba7fbbcf6f5e9861525f5bde` with the tree `5e5b02a00198753415becfda52e4b8e4c393ef1a`. The manifest `1a81d86cb708d752` has the hashes of what was compared.
evidence base 2b43a623bb14fc6b0488c6b25960444bfe9bf47a b21092390b7ebbf967574fa9954c1df62aa533d0
evidence head ac86a5d097471474ba7fbbcf6f5e9861525f5bde 5e5b02a00198753415becfda52e4b8e4c393ef1a
evidence program base buster-opt+0 7d1e56f3fce80163
evidence program base buster-opt+1056 54e914e31b2ee5a9
evidence program base buster-opt+1584 876c675e0cf57c77
evidence program base buster-opt+2112 0988c313d56d7883
evidence program base buster-opt+2640 fe9b9f5f0d14f9ba
evidence program base buster-opt+3168 3d24f1239ed2d03f
evidence program base buster-opt+3696 1a5d26c4869e6327
evidence program base buster-opt+528 4914c106c5afd3e1
evidence program head buster-opt+0 5998a508145265d9
evidence program head buster-opt+1056 319b33b5b2f41af8
evidence program head buster-opt+1584 2ca78d13cf1c8ad2
evidence program head buster-opt+2112 4a2a04d927d1217f
evidence program head buster-opt+2640 ac154bcb687818d3
evidence program head buster-opt+3168 18556fd3eaffb4f7
evidence program head buster-opt+3696 d8a318bff2bfac7b
evidence program head buster-opt+528 6fb699bd3dd9fd3b
evidence end

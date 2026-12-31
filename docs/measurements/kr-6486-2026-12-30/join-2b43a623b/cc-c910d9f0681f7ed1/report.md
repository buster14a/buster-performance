`buster-cc`, head `ac86a5d09` over its base `2b43a623b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c910d9f0681f7ed1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9987 (17 rounds) | 1.0015 (19 rounds) | 1.0007 (17 rounds) | 1.0050 (21 rounds) | 0.9996 (17 rounds) | 0.9947 (23 rounds) | 0.9972 (17 rounds) | 0.9999 (17 rounds) | **0.9997** | 1.0050 | 1.0002 | 2.04% |
| shell | 0.9974 (15 rounds) | 1.0026 (15 rounds) | 1.0012 (15 rounds) | 0.9989 (15 rounds) | 0.9972 (19 rounds) | 0.9998 (15 rounds) | 1.0000 (17 rounds) | 1.0009 (17 rounds) | **0.9997** | 1.0026 | 1.0038 | 1.21% |

Within the 1% gate: the slowest placement reads 1.0050.
evidence result speed buster-cc sqlite3 within 1.0050
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0026
evidence input shell 3c93cce10b411fd2

Compared: base `2b43a623bb14fc6b0488c6b25960444bfe9bf47a` with the tree `b21092390b7ebbf967574fa9954c1df62aa533d0`, head `ac86a5d097471474ba7fbbcf6f5e9861525f5bde` with the tree `5e5b02a00198753415becfda52e4b8e4c393ef1a`. The manifest `c910d9f0681f7ed1` has the hashes of what was compared.
evidence base 2b43a623bb14fc6b0488c6b25960444bfe9bf47a b21092390b7ebbf967574fa9954c1df62aa533d0
evidence head ac86a5d097471474ba7fbbcf6f5e9861525f5bde 5e5b02a00198753415becfda52e4b8e4c393ef1a
evidence program base buster-cc+0 fc50aa2601730599
evidence program base buster-cc+1056 a34bc2edeadbd4b2
evidence program base buster-cc+1584 974aa772e88da545
evidence program base buster-cc+2112 3cc939cb3df5ec3b
evidence program base buster-cc+2640 736943e8badaa2a6
evidence program base buster-cc+3168 53ebfbf75c4bc592
evidence program base buster-cc+3696 e2eadb5d8ead5ced
evidence program base buster-cc+528 700613bf8d277828
evidence program head buster-cc+0 734f9ebc51462177
evidence program head buster-cc+1056 bc48eaceef2c3034
evidence program head buster-cc+1584 dfdfca298f6e019c
evidence program head buster-cc+2112 9a04d452aa7cf7f9
evidence program head buster-cc+2640 3c33d84923be92c7
evidence program head buster-cc+3168 922845a9c1968b63
evidence program head buster-cc+3696 408003fb673e2adc
evidence program head buster-cc+528 e60f955762ce4ca4
evidence end

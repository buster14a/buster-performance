`buster-cxx`, head `ac86a5d09` over its base `2b43a623b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `04b6c9d3a961f87c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0001 (17 rounds) | 0.9994 (17 rounds) | 1.0020 (15 rounds) | 0.9985 (17 rounds) | 0.9986 (17 rounds) | 0.9995 (15 rounds) | 1.0019 (17 rounds) | 0.9982 (17 rounds) | **0.9998** | 1.0020 | 0.9990 | 1.15% |

Within the 1% gate: the slowest placement reads 1.0020.
evidence result speed buster-cxx headers within 1.0020

Compared: base `2b43a623bb14fc6b0488c6b25960444bfe9bf47a` with the tree `b21092390b7ebbf967574fa9954c1df62aa533d0`, head `ac86a5d097471474ba7fbbcf6f5e9861525f5bde` with the tree `5e5b02a00198753415becfda52e4b8e4c393ef1a`. The manifest `04b6c9d3a961f87c` has the hashes of what was compared.
evidence base 2b43a623bb14fc6b0488c6b25960444bfe9bf47a b21092390b7ebbf967574fa9954c1df62aa533d0
evidence head ac86a5d097471474ba7fbbcf6f5e9861525f5bde 5e5b02a00198753415becfda52e4b8e4c393ef1a
evidence program base buster-cxx+0 80d6f5fe50b144c1
evidence program base buster-cxx+1056 b78e91423ec05233
evidence program base buster-cxx+1584 4e7a5d867a95852c
evidence program base buster-cxx+2112 2159535612a2fe69
evidence program base buster-cxx+2640 0ba8e62fa80b2396
evidence program base buster-cxx+3168 76208f0cea43827c
evidence program base buster-cxx+3696 2f12fe0732f63520
evidence program base buster-cxx+528 84ee632f3db6d913
evidence program head buster-cxx+0 80d6f5fe50b144c1
evidence program head buster-cxx+1056 b78e91423ec05233
evidence program head buster-cxx+1584 4e7a5d867a95852c
evidence program head buster-cxx+2112 2159535612a2fe69
evidence program head buster-cxx+2640 0ba8e62fa80b2396
evidence program head buster-cxx+3168 76208f0cea43827c
evidence program head buster-cxx+3696 2f12fe0732f63520
evidence program head buster-cxx+528 84ee632f3db6d913
evidence end

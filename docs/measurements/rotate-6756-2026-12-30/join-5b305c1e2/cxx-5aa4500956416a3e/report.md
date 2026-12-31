`buster-cxx`, head `013c230c4` over its base `5b305c1e2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5aa4500956416a3e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0008 (17 rounds) | 0.9991 (17 rounds) | 0.9982 (17 rounds) | 1.0007 (15 rounds) | 0.9995 (17 rounds) | 1.0002 (15 rounds) | 1.0007 (19 rounds) | 0.9991 (19 rounds) | **0.9998** | 1.0008 | 0.9997 | 0.70% |

Within the 1% gate: the slowest placement reads 1.0008.
evidence result speed buster-cxx headers within 1.0008

Compared: base `5b305c1e240813975f556cae2072967cc3e6d250` with the tree `14d45d459aad0beb0060e4d735204826d15231fc`, head `013c230c44f8c6e62836dfe320d775b7be9adf25` with the tree `b21092390b7ebbf967574fa9954c1df62aa533d0`. The manifest `5aa4500956416a3e` has the hashes of what was compared.
evidence base 5b305c1e240813975f556cae2072967cc3e6d250 14d45d459aad0beb0060e4d735204826d15231fc
evidence head 013c230c44f8c6e62836dfe320d775b7be9adf25 b21092390b7ebbf967574fa9954c1df62aa533d0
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

`buster-cc`, head `013c230c4` over its base `5b305c1e2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `396c2cad7b83e0f6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9996 (17 rounds) | 0.9992 (17 rounds) | 1.0048 (19 rounds) | 1.0018 (17 rounds) | 1.0011 (17 rounds) | 0.9999 (17 rounds) | 0.9994 (17 rounds) | 0.9996 (17 rounds) | **1.0007** | 1.0048 | 1.0001 | 1.07% |
| shell | 1.0033 (15 rounds) | 1.0034 (15 rounds) | 0.9986 (15 rounds) | 1.0022 (15 rounds) | 1.0005 (15 rounds) | 1.0021 (15 rounds) | 0.9964 (15 rounds) | 0.9980 (17 rounds) | **1.0006** | 1.0034 | 1.0041 | 0.90% |
| lua33 | 0.9978 (15 rounds) | 1.0069 (23 rounds) | 1.0019 (15 rounds) | 1.0019 (15 rounds) | 1.0000 (17 rounds) | 1.0034 (15 rounds) | 1.0023 (15 rounds) | 0.9993 (15 rounds) | **1.0017** | 1.0069 | 1.0023 | 0.78% |
| musl1336 | 0.9994 (15 rounds) | 1.0022 (15 rounds) | 1.0022 (15 rounds) | 0.9998 (15 rounds) | 0.9995 (15 rounds) | 1.0018 (15 rounds) | 1.0008 (15 rounds) | 0.9959 (15 rounds) | **1.0002** | 1.0022 | 0.9997 | 0.88% |
| ctest220 | 0.9994 (19 rounds) | 0.9992 (21 rounds) | 1.0024 (19 rounds) | 1.0017 (19 rounds) | 1.0003 (19 rounds) | 0.9992 (19 rounds) | 0.9991 (21 rounds) | 0.9980 (19 rounds) | **0.9999** | 1.0024 | 1.0082 | 1.53% |

Within the 1% gate: the slowest placement reads 1.0069.
evidence result speed buster-cc sqlite3 within 1.0048
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0034
evidence input shell 3c93cce10b411fd2
evidence result speed buster-cc lua33 within 1.0069
evidence input lua33 ae759aa057977678
evidence result speed buster-cc musl1336 within 1.0022
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-cc ctest220 within 1.0024
evidence input ctest220 0b1828ccf6750458

Compared: base `5b305c1e240813975f556cae2072967cc3e6d250` with the tree `14d45d459aad0beb0060e4d735204826d15231fc`, head `013c230c44f8c6e62836dfe320d775b7be9adf25` with the tree `b21092390b7ebbf967574fa9954c1df62aa533d0`. The manifest `396c2cad7b83e0f6` has the hashes of what was compared.
evidence base 5b305c1e240813975f556cae2072967cc3e6d250 14d45d459aad0beb0060e4d735204826d15231fc
evidence head 013c230c44f8c6e62836dfe320d775b7be9adf25 b21092390b7ebbf967574fa9954c1df62aa533d0
evidence program base buster-cc+0 41d18e68c3fffe20
evidence program base buster-cc+1056 0e919cd5841380db
evidence program base buster-cc+1584 6ac8be8d59617350
evidence program base buster-cc+2112 bb40e6fb36b35d34
evidence program base buster-cc+2640 a6ba6f19e225820f
evidence program base buster-cc+3168 99a6023411fe44eb
evidence program base buster-cc+3696 83f4edf350aa0b71
evidence program base buster-cc+528 d645e1903765543b
evidence program head buster-cc+0 fc50aa2601730599
evidence program head buster-cc+1056 a34bc2edeadbd4b2
evidence program head buster-cc+1584 974aa772e88da545
evidence program head buster-cc+2112 3cc939cb3df5ec3b
evidence program head buster-cc+2640 736943e8badaa2a6
evidence program head buster-cc+3168 53ebfbf75c4bc592
evidence program head buster-cc+3696 e2eadb5d8ead5ced
evidence program head buster-cc+528 700613bf8d277828
evidence end

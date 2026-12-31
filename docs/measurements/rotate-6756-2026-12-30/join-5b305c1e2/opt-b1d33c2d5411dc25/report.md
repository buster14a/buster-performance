`buster-opt -O2`, head `013c230c4` over its base `5b305c1e2` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b1d33c2d5411dc25`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0018 (17 rounds) | 1.0031 (15 rounds) | 1.0014 (15 rounds) | 0.9973 (15 rounds) | 0.9954 (15 rounds) | 0.9989 (13 rounds) | 1.0026 (15 rounds) | 0.9946 (15 rounds) | **0.9994** | 1.0031 | 1.0009 | 1.20% |
| shell | 0.9975 (15 rounds) | 1.0027 (15 rounds) | 1.0002 (15 rounds) | 1.0008 (15 rounds) | 0.9982 (15 rounds) | 1.0022 (15 rounds) | 1.0007 (15 rounds) | 0.9957 (15 rounds) | **0.9998** | 1.0027 | 0.9980 | 0.91% |
| lua33 | 1.0015 (15 rounds) | 1.0038 (15 rounds) | 0.9981 (15 rounds) | 0.9985 (15 rounds) | 1.0024 (17 rounds) | 1.0011 (15 rounds) | 0.9956 (15 rounds) | 0.9944 (15 rounds) | **0.9994** | 1.0038 | 0.9992 | 0.87% |
| musl1336 | 0.9986 (15 rounds) | 1.0024 (17 rounds) | 0.9975 (15 rounds) | 0.9951 (17 rounds) | 1.0009 (17 rounds) | 0.9991 (17 rounds) | 0.9988 (17 rounds) | 0.9965 (15 rounds) | **0.9986** | 1.0024 | 0.9985 | 1.20% |
| ctest220 | 0.9986 (17 rounds) | 1.0033 (17 rounds) | 0.9995 (17 rounds) | 0.9983 (19 rounds) | 1.0020 (17 rounds) | 1.0013 (17 rounds) | 1.0008 (17 rounds) | 0.9954 (17 rounds) | **0.9999** | 1.0033 | 1.0010 | 0.68% |

Within the 1% gate: the slowest placement reads 1.0038.
evidence result speed buster-opt sqlite3 within 1.0031
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0027
evidence input shell 3c93cce10b411fd2
evidence result speed buster-opt lua33 within 1.0038
evidence input lua33 ae759aa057977678
evidence result speed buster-opt musl1336 within 1.0024
evidence input musl1336 704cedacf9b758d1
evidence result speed buster-opt ctest220 within 1.0033
evidence input ctest220 0b1828ccf6750458

Compared: base `5b305c1e240813975f556cae2072967cc3e6d250` with the tree `14d45d459aad0beb0060e4d735204826d15231fc`, head `013c230c44f8c6e62836dfe320d775b7be9adf25` with the tree `b21092390b7ebbf967574fa9954c1df62aa533d0`. The manifest `b1d33c2d5411dc25` has the hashes of what was compared.
evidence base 5b305c1e240813975f556cae2072967cc3e6d250 14d45d459aad0beb0060e4d735204826d15231fc
evidence head 013c230c44f8c6e62836dfe320d775b7be9adf25 b21092390b7ebbf967574fa9954c1df62aa533d0
evidence program base buster-opt+0 bd5b2af3a3f37c3f
evidence program base buster-opt+1056 dbb760280d326909
evidence program base buster-opt+1584 18b69221b31be98f
evidence program base buster-opt+2112 5465b7beb667c309
evidence program base buster-opt+2640 0044967a51a3ab2f
evidence program base buster-opt+3168 5e0b45a4e237134e
evidence program base buster-opt+3696 a599ee3d5e7038ba
evidence program base buster-opt+528 903d53b998decfe0
evidence program head buster-opt+0 7d1e56f3fce80163
evidence program head buster-opt+1056 54e914e31b2ee5a9
evidence program head buster-opt+1584 876c675e0cf57c77
evidence program head buster-opt+2112 0988c313d56d7883
evidence program head buster-opt+2640 fe9b9f5f0d14f9ba
evidence program head buster-opt+3168 3d24f1239ed2d03f
evidence program head buster-opt+3696 1a5d26c4869e6327
evidence program head buster-opt+528 4914c106c5afd3e1
evidence end

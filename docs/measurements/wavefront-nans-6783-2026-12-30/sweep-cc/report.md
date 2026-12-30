`buster-cc`, head `209b7e99a` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `19eaadabd7aec2a3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9916 (17 rounds) | 1.0005 (17 rounds) | 1.0025 (17 rounds) | 0.9988 (17 rounds) | 0.9993 (17 rounds) | 1.0020 (19 rounds) | 1.0039 (19 rounds) | 0.9945 (17 rounds) | **0.9991** | 1.0039 | 1.0006 | 0.90% |
| shell | 0.9901 (17 rounds) | 0.9993 (17 rounds) | 1.0008 (17 rounds) | 0.9983 (17 rounds) | 1.0017 (17 rounds) | 1.0061 (19 rounds) | 0.9975 (17 rounds) | 0.9964 (17 rounds) | **0.9988** | 1.0061 | 1.0030 | 1.63% |

Within the 1% gate: the slowest placement reads 1.0061.
evidence result speed buster-cc sqlite3 within 1.0039
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0061
evidence input shell 3c93cce10b411fd2

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `209b7e99a56928c37c5bad96c700fcbf192b533a` with the tree `e4501efa8c33bc715979e5d4bb95ef7b6dafa4dd`. The manifest `19eaadabd7aec2a3` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 209b7e99a56928c37c5bad96c700fcbf192b533a e4501efa8c33bc715979e5d4bb95ef7b6dafa4dd
evidence program base buster-cc+0 e2edffc9e4e7d68b
evidence program base buster-cc+1056 62d3d32c532f7932
evidence program base buster-cc+1584 cec933f847023064
evidence program base buster-cc+2112 e709fab682ee5029
evidence program base buster-cc+2640 bfd2dfd481b50caf
evidence program base buster-cc+3168 1b060ef1e8cee19a
evidence program base buster-cc+3696 f5417dbf8ee1576a
evidence program base buster-cc+528 4cb84daf8df95381
evidence program head buster-cc+0 edecd57d4885c8b3
evidence program head buster-cc+1056 e4710bc28891a76e
evidence program head buster-cc+1584 2834030a9b8e8023
evidence program head buster-cc+2112 cccffe3cac62e1f8
evidence program head buster-cc+2640 e7de631300782ae6
evidence program head buster-cc+3168 797a4914da3470fc
evidence program head buster-cc+3696 511736930848a17e
evidence program head buster-cc+528 9b0871e324852fc5
evidence end

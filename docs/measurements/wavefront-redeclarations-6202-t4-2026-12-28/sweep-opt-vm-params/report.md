`buster-opt -O2`, head `69dafa57c` over its base `fa15a94c5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2e87389f8b72beba`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 (15 rounds) | 0.9963 (15 rounds) | 0.9962 (15 rounds) | 1.0019 (15 rounds) | 1.0008 (15 rounds) | 0.9969 (15 rounds) | 1.0031 (15 rounds) | 0.9997 (19 rounds) | **0.9996** | 1.0031 | 0.9996 | 0.61% |
| shell | 0.9983 (15 rounds) | 0.9968 (15 rounds) | 0.9960 (15 rounds) | 0.9986 (15 rounds) | 1.0034 (17 rounds) | 1.0021 | 0.9984 (15 rounds) | 0.9997 (17 rounds) | **0.9992** | 1.0034 | 0.9996 | 0.81% |

Within the 1% gate: the slowest placement reads 1.0034.
evidence result speed buster-opt sqlite3 within 1.0031
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0034
evidence input shell 3c93cce10b411fd2

Compared: base `fa15a94c584caec4a264022eb4e98f70e0b50974` with the tree `13295e867517cdf7e48177bb3e1b9c35e50d1b14`, head `69dafa57cd1b2de33d75ac5429248ee02f397271` with the tree `fdef9a98ca34a676d330f3a6df0df9fbf65ecbde`. The manifest `2e87389f8b72beba` has the hashes of what was compared.
evidence base fa15a94c584caec4a264022eb4e98f70e0b50974 13295e867517cdf7e48177bb3e1b9c35e50d1b14
evidence head 69dafa57cd1b2de33d75ac5429248ee02f397271 fdef9a98ca34a676d330f3a6df0df9fbf65ecbde
evidence program base buster-opt+0 9ed7d60aac21f712
evidence program base buster-opt+1056 048326e149a8d697
evidence program base buster-opt+1584 e02ee91e7da1fe4c
evidence program base buster-opt+2112 41ca4f4828cb7c0b
evidence program base buster-opt+2640 aa8e8ca434331880
evidence program base buster-opt+3168 4ce0ff32c1d3760e
evidence program base buster-opt+3696 39d434a61c59db53
evidence program base buster-opt+528 367854362d4862b8
evidence program head buster-opt+0 08d50c4fc662f09b
evidence program head buster-opt+1056 628edf0381c07543
evidence program head buster-opt+1584 675e3683162db0ee
evidence program head buster-opt+2112 c5c95d781fb2bae2
evidence program head buster-opt+2640 c822a45e4adc794e
evidence program head buster-opt+3168 c8e1bb95999f834d
evidence program head buster-opt+3696 982a247da769cded
evidence program head buster-opt+528 08c2427d5f0c7c5e
evidence end

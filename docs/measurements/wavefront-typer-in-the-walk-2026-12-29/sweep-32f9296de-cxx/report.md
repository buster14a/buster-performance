`buster-cxx`, head `32f9296de` over its base `fa15a94c5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ef417f9383831df8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0002 | 0.9970 (21 rounds) | 0.9997 (21 rounds) | 1.0007 (17 rounds) | 0.9961 (21 rounds) | 0.9955 (19 rounds) | 1.0002 (21 rounds) | 1.0030 (19 rounds) | **0.9991** | 1.0030 | 1.0000 | 1.12% |

Within the 1% gate: the slowest placement reads 1.0030.
evidence result speed buster-cxx headers within 1.0030

Compared: base `fa15a94c584caec4a264022eb4e98f70e0b50974` with the tree `13295e867517cdf7e48177bb3e1b9c35e50d1b14`, head `32f9296de66e72d605b7c8c6b9dec8e7632ce8dc` with the tree `99e07f15dfa00560370feee86e04397d2e45cf3b`. The manifest `ef417f9383831df8` has the hashes of what was compared.
evidence base fa15a94c584caec4a264022eb4e98f70e0b50974 13295e867517cdf7e48177bb3e1b9c35e50d1b14
evidence head 32f9296de66e72d605b7c8c6b9dec8e7632ce8dc 99e07f15dfa00560370feee86e04397d2e45cf3b
evidence program base buster-cxx+0 7df3d8c4e7fefa62
evidence program base buster-cxx+1056 3ba1704f4b99375b
evidence program base buster-cxx+1584 724f50c073d9244c
evidence program base buster-cxx+2112 15e94e1dcaa8814c
evidence program base buster-cxx+2640 ec6c42af7553ae90
evidence program base buster-cxx+3168 20b2fd43e7701c3f
evidence program base buster-cxx+3696 1982cafa83f10e00
evidence program base buster-cxx+528 195db6eb8d4c3064
evidence program head buster-cxx+0 36fa57d682228c67
evidence program head buster-cxx+1056 59c58c0c258e8cbd
evidence program head buster-cxx+1584 7d7ef7a6caba4099
evidence program head buster-cxx+2112 e4f759c4b665927e
evidence program head buster-cxx+2640 891d4de445a6f7d7
evidence program head buster-cxx+3168 578f43ad60d85076
evidence program head buster-cxx+3696 9939bae6b00ea10e
evidence program head buster-cxx+528 802d40e72cc644e4
evidence end

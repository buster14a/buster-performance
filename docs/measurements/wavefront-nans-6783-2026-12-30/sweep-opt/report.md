`buster-opt -O2`, head `209b7e99a` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8e81a587659a5822`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9985 (15 rounds) | 0.9983 (15 rounds) | 1.0064 (21 rounds) | 0.9971 (15 rounds) | 0.9977 (15 rounds) | 1.0002 (15 rounds) | 1.0067 (19 rounds) | 0.9999 (15 rounds) | **1.0006** | 1.0067 | 1.0000 | 0.95% |
| shell | 0.9959 (15 rounds) | 1.0019 (15 rounds) | 1.0026 (15 rounds) | 0.9966 (15 rounds) | 0.9980 (15 rounds) | 1.0007 (15 rounds) | 1.0073 | 0.9996 (15 rounds) | **1.0003** | 1.0073 | 1.0002 | 0.71% |

Within the 1% gate: the slowest placement reads 1.0073.
evidence result speed buster-opt sqlite3 within 1.0067
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0073
evidence input shell 3c93cce10b411fd2

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `209b7e99a56928c37c5bad96c700fcbf192b533a` with the tree `e4501efa8c33bc715979e5d4bb95ef7b6dafa4dd`. The manifest `8e81a587659a5822` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 209b7e99a56928c37c5bad96c700fcbf192b533a e4501efa8c33bc715979e5d4bb95ef7b6dafa4dd
evidence program base buster-opt+0 8a601b5357dec6ac
evidence program base buster-opt+1056 c62b13af8bb66c5d
evidence program base buster-opt+1584 d2bc5c80c215f5eb
evidence program base buster-opt+2112 71cd2eddcb5868e7
evidence program base buster-opt+2640 fdfec795bb8741c2
evidence program base buster-opt+3168 2f33eea2fcda58d6
evidence program base buster-opt+3696 b469be693d1ecac7
evidence program base buster-opt+528 72b0c528bca37db5
evidence program head buster-opt+0 1578e8366626371a
evidence program head buster-opt+1056 cfa25e518b813ac8
evidence program head buster-opt+1584 7d7e5faa8e9fda70
evidence program head buster-opt+2112 baac9093a0662c2e
evidence program head buster-opt+2640 c3e17a6041d28dda
evidence program head buster-opt+3168 d40febeea79ed205
evidence program head buster-opt+3696 aea22da37b0a3338
evidence program head buster-opt+528 a8bae035c662100c
evidence end

`buster-opt -O0` over `buster-cc -O0` at revision `c69cbb5c1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `baa6cf2b5ab148bc`, diagnostic only): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0383 (first 1.0366) | 1.0456 (first 1.0429) | 1.0376 (first 1.0369) | 1.0381 (first 1.0306) | 1.0386 (first 1.0408) | 1.0418 (first 1.0391) | 1.0391 (first 1.0355) | 1.0346 (first 1.0364) | **1.0392** | 1.0456 | 0.9995 | 1.29% |
| shell | 1.0515 (first 1.0461) | 1.0588 (first 1.0550) | 1.0515 (first 1.0542) | 1.0485 (first 1.0470) | 1.0524 (first 1.0527) | 1.0527 (first 1.0527) | 1.0484 (first 1.0501) | 1.0462 (first 1.0469) | **1.0513** | 1.0588 | 1.0048 | 2.66% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p0 | 1.0383 | 0.9980 | 1.20% |
| sqlite3 at p528 | 1.0456 | 0.9993 | 0.43% |
| sqlite3 at p1056 | 1.0376 | 1.0016 | 0.51% |
| sqlite3 at p1584 | 1.0381 | 0.9968 | 0.59% |
| sqlite3 at p2112 | 1.0386 | 1.0014 | 1.14% |
| sqlite3 at p2640 | 1.0418 | 0.9992 | 0.86% |
| sqlite3 at p3168 | 1.0391 | 0.9992 | 0.21% |
| sqlite3 at p3696 | 1.0346 | 0.9967 | 1.12% |
| shell at p0 | 1.0515 | 1.0041 | 0.65% |
| shell at p528 | 1.0588 | 1.0034 | 0.57% |
| shell at p1056 | 1.0515 | 1.0018 | 0.42% |
| shell at p1584 | 1.0485 | 1.0052 | 1.22% |
| shell at p2112 | 1.0524 | 1.0032 | 0.64% |
| shell at p2640 | 1.0527 | 1.0026 | 0.73% |
| shell at p3168 | 1.0484 | 1.0005 | 0.98% |
| shell at p3696 | 1.0462 | 1.0035 | 0.75% |

**Over the 1% gate**: the slowest placement reads 1.0588.
Diagnostic comparison only: not pull-request speed evidence.

Compared: base `buster-cc -O0` (`c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191`, tree `a871eeae55434380dfd8c4148e4d96722c7caff5`), head `buster-opt -O0` (`c69cbb5c1330f8fa23b6ca1c4d49c6a9789ea191`, tree `a871eeae55434380dfd8c4148e4d96722c7caff5`). The manifest `baa6cf2b5ab148bc` has the hashes of what was compared.

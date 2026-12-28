`buster-opt -O2`, head `6b1578eee` over its base `9229b27d8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9ee4af38d77194e7`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9959 (19 rounds) | 0.9962 (15 rounds) | 0.9987 (15 rounds) | 1.0032 (15 rounds) | 1.0036 (15 rounds) | 0.9961 (15 rounds) | 0.9932 (15 rounds) | 1.0010 (17 rounds) | **0.9985** | 1.0036 | 0.9989 | 1.03% |
| shell | 0.9977 (21 rounds) | 0.9994 (19 rounds) | 1.0038 (15 rounds) | 0.9985 (17 rounds) | 0.9996 (15 rounds) | 0.9964 (17 rounds) | 1.0014 (15 rounds) | 0.9984 (15 rounds) | **0.9994** | 1.0038 | 1.0004 | 0.96% |

Within the 1% gate: the slowest placement reads 1.0038.
evidence result speed buster-opt sqlite3 within 1.0036
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0038
evidence input shell 3c93cce10b411fd2

Compared: base `9229b27d8dbc5ea828fffac8158dc29253173e36` with the tree `a452ad198ac5eca5eb6f8233f1f73d0d5d2e390b`, head `6b1578eeef2f5b21b32515c590692fb0276a0d56` with the tree `c528c2e783e04043eb13c2f86a20730b74d37151`. The manifest `9ee4af38d77194e7` has the hashes of what was compared.
evidence base 9229b27d8dbc5ea828fffac8158dc29253173e36 a452ad198ac5eca5eb6f8233f1f73d0d5d2e390b
evidence head 6b1578eeef2f5b21b32515c590692fb0276a0d56 c528c2e783e04043eb13c2f86a20730b74d37151
evidence program base buster-opt+0 d0ee728f07d55fa9
evidence program base buster-opt+1056 511625ab437a258f
evidence program base buster-opt+1584 2a32405aa73e563d
evidence program base buster-opt+2112 67c39211d45477e9
evidence program base buster-opt+2640 751b7e2a48ca9aeb
evidence program base buster-opt+3168 2dadef8ee2b01c0f
evidence program base buster-opt+3696 009fbb32f46d9ebd
evidence program base buster-opt+528 5c4178a2cb36ce09
evidence program head buster-opt+0 ea5587239a052a1d
evidence program head buster-opt+1056 858a066b6c5ed066
evidence program head buster-opt+1584 4b3875b564f49f36
evidence program head buster-opt+2112 03c6378bb40335db
evidence program head buster-opt+2640 825fc3265b5501b4
evidence program head buster-opt+3168 298c069a2ee3416f
evidence program head buster-opt+3696 25b4d107bf702256
evidence program head buster-opt+528 82f7aa75acc4acbe
evidence end

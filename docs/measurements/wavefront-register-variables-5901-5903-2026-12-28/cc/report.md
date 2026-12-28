`buster-cc`, head `6b1578eee` over its base `9229b27d8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `10797ec3fa8f843c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9986 (15 rounds) | 0.9964 (15 rounds) | 0.9998 (15 rounds) | 0.9995 (17 rounds) | 1.0011 (15 rounds) | 1.0030 (19 rounds) | 1.0020 (15 rounds) | 1.0012 (17 rounds) | **1.0002** | 1.0030 | 1.0001 | 0.45% |
| shell | 1.0028 (17 rounds) | 0.9982 (17 rounds) | 1.0004 (17 rounds) | 1.0009 (17 rounds) | 1.0028 (17 rounds) | 1.0003 (17 rounds) | 1.0001 (19 rounds) | 1.0038 (17 rounds) | **1.0012** | 1.0038 | 1.0017 | 0.45% |

Within the 1% gate: the slowest placement reads 1.0038.
evidence result speed buster-cc sqlite3 within 1.0030
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-cc shell within 1.0038
evidence input shell 3c93cce10b411fd2

Compared: base `9229b27d8dbc5ea828fffac8158dc29253173e36` with the tree `a452ad198ac5eca5eb6f8233f1f73d0d5d2e390b`, head `6b1578eeef2f5b21b32515c590692fb0276a0d56` with the tree `c528c2e783e04043eb13c2f86a20730b74d37151`. The manifest `10797ec3fa8f843c` has the hashes of what was compared.
evidence base 9229b27d8dbc5ea828fffac8158dc29253173e36 a452ad198ac5eca5eb6f8233f1f73d0d5d2e390b
evidence head 6b1578eeef2f5b21b32515c590692fb0276a0d56 c528c2e783e04043eb13c2f86a20730b74d37151
evidence program base buster-cc+0 ba22b584b9b6039a
evidence program base buster-cc+1056 3e1da2e12d7fc45a
evidence program base buster-cc+1584 2daef2d415f89415
evidence program base buster-cc+2112 30d3c23d6246007b
evidence program base buster-cc+2640 0419227febdf9d03
evidence program base buster-cc+3168 67fa41ee4037df7e
evidence program base buster-cc+3696 b24375a3fd0a8a16
evidence program base buster-cc+528 6f60624cf1f2d93e
evidence program head buster-cc+0 794f802a566119c2
evidence program head buster-cc+1056 dfc25e270a1d4ad3
evidence program head buster-cc+1584 966d3798374cc31b
evidence program head buster-cc+2112 4d913cbf2ca88507
evidence program head buster-cc+2640 cf1605d1341503bc
evidence program head buster-cc+3168 0eced31a744e5875
evidence program head buster-cc+3696 43b941932b75c611
evidence program head buster-cc+528 9c7b1adaf162181d
evidence end

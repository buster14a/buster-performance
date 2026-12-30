`buster-opt -O2`, head `0805d055f` over its base `1c5587696` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0d248c779eddc52c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9943 (15 rounds) | 1.0033 (15 rounds) | 0.9979 (15 rounds) | 0.9982 (15 rounds) | 0.9952 (15 rounds) | 1.0004 (15 rounds) | 1.0005 (15 rounds) | 0.9973 (13 rounds) | **0.9984** | 1.0033 | 0.9996 | 0.55% |
| shell | 1.0006 (17 rounds) | 1.0003 (15 rounds) | 0.9974 (17 rounds) | 0.9962 (15 rounds) | 0.9995 (15 rounds) | 1.0007 (15 rounds) | 1.0012 (15 rounds) | 0.9958 (15 rounds) | **0.9990** | 1.0012 | 1.0005 | 0.62% |

Within the 1% gate: the slowest placement reads 1.0033.
evidence result speed buster-opt sqlite3 within 1.0033
evidence input sqlite3 14a3058d7a4e2831
evidence result speed buster-opt shell within 1.0012
evidence input shell 3c93cce10b411fd2

Compared: base `1c55876969719d3eedacc71ac22f4bda737e7f53` with the tree `836a8a58ed59c5cc70afc32403f6b1513d09af21`, head `0805d055f9fbc7f8c52b567434eb54ace3e48cbf` with the tree `2dac8b42c5c65ee6d6799a43cc67e265caa48d1d`. The manifest `0d248c779eddc52c` has the hashes of what was compared.
evidence base 1c55876969719d3eedacc71ac22f4bda737e7f53 836a8a58ed59c5cc70afc32403f6b1513d09af21
evidence head 0805d055f9fbc7f8c52b567434eb54ace3e48cbf 2dac8b42c5c65ee6d6799a43cc67e265caa48d1d
evidence program base buster-opt+0 128c33f5e9ffd7d6
evidence program base buster-opt+1056 86638e62ab5eac87
evidence program base buster-opt+1584 783384ef9155dd6d
evidence program base buster-opt+2112 d5d0e94df07c170c
evidence program base buster-opt+2640 b68e07278afc609c
evidence program base buster-opt+3168 b29ffe06e202bcd4
evidence program base buster-opt+3696 ce19db453fe3917a
evidence program base buster-opt+528 862f06cdeb7f0c60
evidence program head buster-opt+0 6bb72a63815a880d
evidence program head buster-opt+1056 0d772ef89c46f9c8
evidence program head buster-opt+1584 5efeec4ec7a8a516
evidence program head buster-opt+2112 07e78a49afa80120
evidence program head buster-opt+2640 606a702bcd6c7f8a
evidence program head buster-opt+3168 80d222d2bec26e1d
evidence program head buster-opt+3696 94bbfc9b445daf90
evidence program head buster-opt+528 e1c921001d08bf1b
evidence end

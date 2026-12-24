`buster-wf-cc`, head `e97ca3b02` over its base `c6f32de76` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `78205c6af9739abe`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 | 0.9994 | 1.0003 | 0.9997 (first 1.0113) | 1.0028 | 1.0011 | 1.0012 | 1.0009 | **1.0010** | 1.0028 | 1.0003 | 0.27% |
| shell | 0.9994 | 1.0012 | 0.9999 | 0.9986 | 0.9995 | 1.0083 | 1.0008 | 1.0019 | **1.0012** | 1.0083 | 1.0032 | 0.60% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1584 | 0.9997 | 1.0013 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0083.

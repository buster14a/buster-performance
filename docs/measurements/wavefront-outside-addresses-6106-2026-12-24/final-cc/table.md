`buster-wf-cc`, head `a96425c4c` over its base `6453e1db8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5a96ed1ae3fd4fdf`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 | 1.0005 | 0.9999 | 0.9992 | 0.9954 | 0.9992 | 0.9994 | 1.0036 | **0.9998** | 1.0036 | 1.0000 | 0.60% |
| shell | 1.0038 | 0.9985 | 0.9996 | 1.0040 | 1.0015 | 0.9995 | 0.9995 | 0.9978 | **1.0005** | 1.0040 | 1.0033 | 2.23% |

Within the 1% gate: the slowest placement reads 1.0040.

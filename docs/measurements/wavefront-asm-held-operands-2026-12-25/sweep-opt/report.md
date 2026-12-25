`buster-wf-opt -O2`, head `f271cb035` over its base `e91559581` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `77e87c95ff85654d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0010 | 1.0039 | 1.0013 | 1.0021 | 0.9980 | 0.9988 | 0.9979 | 1.0023 | **1.0007** | 1.0039 | 0.9993 | 0.68% |
| shell | 0.9996 | 1.0026 | 0.9996 | 0.9982 | 0.9980 | 0.9965 | 0.9994 | 1.0021 | **0.9995** | 1.0026 | 1.0006 | 0.94% |
| musl1336 | 1.0004 | 1.0075 | 1.0029 | 1.0028 | 1.0015 | 1.0078 | 1.0005 | 1.0079 | **1.0039** | 1.0079 | 0.9989 | 0.95% |

Within the 1% gate: the slowest placement reads 1.0079.

`buster-wf-cc`, head `503a69b8c` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1584471322190edb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0041 | 1.0018 | 1.0006 (first 1.0106) | 0.9912 | 0.9982 | 1.0006 | 0.9972 | 0.9976 | **0.9989** | 1.0041 | 0.9980 | 3.67% |
| shell | 1.0024 | 0.9999 | 1.0022 | 0.9987 | 1.0010 | 0.9930 | 0.9973 | 0.9962 | **0.9989** | 1.0024 | 1.0009 | 3.24% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1056 | 1.0006 | 0.9977 | 0.88% |

Within the 1% gate: the slowest placement reads 1.0041.

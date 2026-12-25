`buster-wf-opt -O2`, head `ea9f513c5` over its base `597acf929` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ab8147d48b88868c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9813 | 0.9783 | 0.9791 | 0.9785 | 0.9786 | 0.9779 | 0.9801 | 0.9822 | **0.9795** | 0.9822 | 1.0004 | 0.47% |
| shell | 0.9807 | 0.9801 | 0.9792 | 0.9802 | 0.9794 | 0.9788 | 0.9789 | 0.9823 | **0.9800** | 0.9823 | 0.9994 | 0.58% |

Within the 1% gate: the slowest placement reads 0.9823.

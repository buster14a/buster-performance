`buster-wf-cc`, head `53dc0dcf4` over its base `6b009f654` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `66e8159c45c27a67`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0027 | 1.0059 | 1.0028 | 1.0053 | 0.9974 | 1.0022 | 1.0049 | 1.0050 | **1.0033** | 1.0059 | 1.0001 | 0.84% |
| shell | 1.0029 | 1.0051 | 0.9984 | 1.0005 | 0.9972 | 1.0060 | 1.0081 | 1.0068 | **1.0031** | 1.0081 | 1.0026 | 1.71% |

Within the 1% gate: the slowest placement reads 1.0081.

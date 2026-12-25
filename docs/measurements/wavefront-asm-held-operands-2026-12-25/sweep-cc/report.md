`buster-wf-cc`, head `d8bdb15f1` over its base `e91559581` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `d269a23bc105017e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9966 | 0.9977 | 0.9997 | 0.9983 | 0.9985 | 0.9988 | 0.9961 | 1.0025 | **0.9985** | 1.0025 | 1.0010 | 2.00% |
| shell | 0.9955 | 1.0024 | 0.9976 | 0.9993 | 0.9973 | 1.0015 | 0.9994 | 0.9960 | **0.9986** | 1.0024 | 1.0006 | 1.25% |
| musl1336 | 0.9974 | 1.0038 | 0.9986 | 1.0012 | 0.9982 | 1.0004 | 0.9977 | 0.9973 | **0.9993** | 1.0038 | 0.9983 | 0.88% |

Within the 1% gate: the slowest placement reads 1.0038.

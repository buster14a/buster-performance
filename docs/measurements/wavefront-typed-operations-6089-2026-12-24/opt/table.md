`buster-wf-opt -O2`, head `6878d612e` over its base `6699acfa1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `42bf543f2e59d240`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9982 | 0.9996 | 0.9977 | 0.9988 | 0.9981 | 0.9968 | 0.9978 | 0.9977 | **0.9981** | 0.9996 | 1.0007 | 0.90% |
| lua33 | 0.9963 | 0.9961 | 0.9934 | 0.9940 | 0.9967 | 0.9953 | 0.9988 | 0.9901 | **0.9951** | 0.9988 | 1.0000 | 0.95% |
| radbin | 1.0026 | 0.9963 | 1.0032 | 1.0006 | 0.9976 | 0.9966 | 1.0007 | 0.9952 | **0.9991** | 1.0032 | 0.9999 | 0.49% |
| lnk | 1.0011 | 0.9973 | 1.0037 | 0.9990 | 0.9962 | 0.9989 | 1.0011 | 0.9946 | **0.9990** | 1.0037 | 0.9996 | 0.91% |

Within the 1% gate: the slowest placement reads 1.0037.

`buster-wf-cc`, head `7bbdc0b8a` over its base `6699acfa1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7f2b9dd2e3058542`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0008 | 1.0076 | 1.0048 | 1.0016 | 1.0000 | 0.9998 | 0.9982 | 0.9987 | **1.0014** | 1.0076 | 1.0006 | 0.89% |
| shell | 1.0062 | 1.0033 | 1.0018 | 1.0004 | 0.9990 | 1.0019 | 1.0007 | 1.0012 | **1.0018** | 1.0062 | 1.0018 | 0.79% |
| lua33 | 1.0059 | 1.0018 | 1.0021 | 1.0004 | 0.9931 | 1.0047 | 1.0008 | 1.0013 | **1.0013** | 1.0059 | 1.0006 | 0.73% |
| raddbg | 1.0019 | 1.0022 | 0.9997 | 1.0000 | 1.0024 | 1.0007 | 1.0015 | 0.9997 | **1.0010** | 1.0024 | 1.0011 | 1.23% |

Within the 1% gate: the slowest placement reads 1.0076.

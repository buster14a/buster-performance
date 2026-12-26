`buster-wf-opt -O2`, head `cee521df8` over its base `1ddb37edc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e10b6746a115523d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9983 | 0.9941 | 0.9979 | 0.9910 | 0.9992 | 0.9967 | 0.9953 | 0.9971 | **0.9962** | 0.9992 | 0.9986 | 0.86% |
| shell | 0.9977 | 0.9957 | 0.9962 | 0.9931 | 0.9991 | 0.9957 | 0.9937 | 0.9929 | **0.9955** | 0.9991 | 1.0013 | 0.69% |

Within the 1% gate: the slowest placement reads 0.9992.

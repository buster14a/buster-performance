`buster-wf-opt -O2`, head `11112b980` over its base `d4857bbeb` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `77958f11756ce95c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9973 | 0.9991 | 0.9978 | 0.9989 | 0.9979 | 0.9985 | 0.9962 | 0.9973 | **0.9979** | 0.9991 | 1.0000 | 0.69% |
| shell | 0.9989 | 1.0004 | 1.0011 | 0.9994 | 0.9992 | 0.9956 | 0.9985 | 0.9975 | **0.9988** | 1.0011 | 0.9997 | 0.36% |

Within the 1% gate: the slowest placement reads 1.0011.

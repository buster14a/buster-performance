`buster-wf-opt -O2`, head `3e5e229b5` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9ac12242a030ceda`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0013 | 0.9960 | 1.0024 | 0.9970 | 0.9972 | 0.9944 | 1.0010 | 1.0007 | **0.9987** | 1.0024 | 1.0008 | 0.66% |
| shell | 0.9976 | 0.9972 | 0.9997 | 1.0020 | 0.9987 | 0.9974 | 0.9988 | 1.0004 | **0.9990** | 1.0020 | 1.0006 | 0.69% |

Within the 1% gate: the slowest placement reads 1.0024.

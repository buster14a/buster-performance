`buster-wf-cc`, head `c5c9b3f4d` over its base `6c0e48538` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3ee70ecc0ffc3b75`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0024 | 0.9981 | 1.0013 | 0.9956 | 0.9993 | 0.9983 | 1.0042 | 0.9991 | **0.9998** | 1.0042 | 0.9996 | 1.54% |
| shell | 0.9992 | 1.0018 | 1.0030 | 0.9998 | 1.0002 | 0.9929 | 1.0005 | 1.0003 | **0.9997** | 1.0030 | 1.0029 | 1.72% |

Within the 1% gate: the slowest placement reads 1.0042.

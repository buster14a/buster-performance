`buster-wf-cc`, head `30e63a3db` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6add83cc22dde788`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0004 | 1.0019 | 0.9995 | 1.0014 | 1.0034 | 1.0018 | 1.0000 | 1.0056 | **1.0018** | 1.0056 | 0.9995 | 0.53% |
| shell | 0.9971 | 1.0017 | 0.9991 | 1.0010 | 1.0008 | 0.9993 | 1.0018 | 1.0039 | **1.0006** | 1.0039 | 1.0009 | 1.47% |

Within the 1% gate: the slowest placement reads 1.0056.

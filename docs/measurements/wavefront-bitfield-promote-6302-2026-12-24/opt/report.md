`buster-wf-opt -O2`, head `a9d16d5a9` over its base `1b28bb59b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dfbad95d990248bd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0027 | 0.9979 | 1.0020 | 1.0022 | 1.0000 | 1.0014 | 1.0010 | 1.0032 | **1.0013** | 1.0032 | 0.9993 | 0.65% |
| shell | 1.0025 | 1.0011 | 0.9981 | 1.0019 | 1.0030 | 1.0005 | 1.0009 | 0.9996 | **1.0010** | 1.0030 | 1.0002 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0032.

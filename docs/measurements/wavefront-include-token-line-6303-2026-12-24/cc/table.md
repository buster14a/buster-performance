`buster-wf-cc`, head `bfa05b675` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6abfafb159d24c4d`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0074 | 1.0005 | 1.0020 | 0.9987 | 0.9996 | 0.9962 | 1.0009 | 0.9978 | **1.0004** | 1.0074 | 0.9998 | 0.89% |
| shell | 1.0061 | 0.9997 | 1.0028 | 0.9952 | 0.9993 | 1.0015 | 0.9987 | 0.9977 | **1.0001** | 1.0061 | 1.0022 | 1.17% |
| lua33 | 1.0110 (first 1.0106) | 0.9995 | 1.0024 | 1.0005 | 0.9989 | 1.0015 | 1.0000 | 0.9978 | **1.0015** | 1.0110 | 1.0012 | 0.70% |
| musl1336 | 1.0038 | 1.0017 | 0.9982 | 1.0006 | 0.9975 | 0.9964 | 1.0008 | 0.9989 | **0.9997** | 1.0038 | 0.9991 | 1.16% |
| ctest220 | 1.0026 | 1.0022 | 0.9956 | 0.9952 | 0.9996 | 1.0007 | 1.0001 | 0.9997 | **0.9995** | 1.0026 | 1.0055 | 1.34% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p0 | 1.0110 | 1.0017 | 0.64% |

**Over the 1% gate**: the slowest placement reads 1.0110.

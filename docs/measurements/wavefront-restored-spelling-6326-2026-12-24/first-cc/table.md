`buster-wf-cc`, head `029f809fb` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1509e5d2ded77ce8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0068 | 1.0019 | 1.0043 | 1.0033 | 1.0027 | 1.0028 | 0.9969 | 1.0031 | **1.0027** | 1.0068 | 0.9996 | 1.13% |
| shell | 1.0012 | 1.0001 | 1.0017 | 1.0055 | 0.9977 | 0.9988 | 0.9999 | 1.0017 | **1.0008** | 1.0055 | 1.0015 | 0.98% |
| lua33 | 1.0025 | 1.0098 | 1.0061 | 1.0109 (first 1.0116) | 1.0099 (first 1.0111) | 1.0074 | 1.0066 | 1.0121 (first 1.0124) | **1.0082** | 1.0121 | 0.9996 | 1.01% |
| musl1336 | 0.9951 | 1.0001 | 0.9979 | 1.0027 | 1.0038 | 1.0014 | 0.9962 | 0.9991 | **0.9995** | 1.0038 | 1.0000 | 0.73% |
| ctest220 | 1.0003 | 0.9997 | 1.0004 | 1.0033 | 1.0019 | 1.0016 | 0.9995 | 1.0021 | **1.0011** | 1.0033 | 1.0033 | 0.80% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p1584 | 1.0109 | 1.0008 | 0.41% |
| lua33 at p2112 | 1.0099 | 1.0009 | 0.36% |
| lua33 at p3696 | 1.0121 | 1.0004 | 0.17% |

**Over the 1% gate**: the slowest placement reads 1.0121.

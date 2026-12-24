# buster#5914 / PR 6344: control bytes are stray; 9700X sweeps

`buster-wf-cc`, head `fe75b5aac` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `454fd108df7754c3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0020 | 1.0028 | 0.9975 | 0.9994 | 0.9774 | 1.0013 | 0.9979 (first 1.0137) | 1.0022 | **0.9976** | 1.0028 | 0.9977 | 6.36% |
| shell | 1.0059 | 1.0011 | 1.0027 | 1.0011 | 0.9967 | 0.9957 | 1.0016 | 1.0035 | **1.0010** | 1.0059 | 1.0047 | 2.58% |
| lua33 | 1.0095 | 0.9989 | 0.9970 | 0.9945 | 1.0050 | 0.9976 | 0.9977 | 0.9996 | **1.0000** | 1.0095 | 1.0003 | 1.70% |
| musl1336 | 1.0047 | 0.9980 | 1.0019 | 0.9996 | 1.0018 | 0.9955 | 0.9982 | 1.0007 | **1.0001** | 1.0047 | 1.0007 | 1.02% |
| ctest220 | 1.0026 | 1.0037 | 0.9986 | 1.0003 | 1.0021 | 0.9965 | 1.0005 | 0.9991 | **1.0004** | 1.0037 | 1.0031 | 0.73% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p3168 | 0.9979 | 1.0022 | 0.88% |

Within the 1% gate: the slowest placement reads 1.0095.

`buster-wf-opt -O2`, head `9189edcad` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1f111a10cba8aac9`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9973 | 0.9985 | 0.9993 | 1.0009 | 0.9978 | 0.9979 | 1.0004 | 1.0022 | **0.9993** | 1.0022 | 1.0002 | 0.81% |
| shell | 0.9968 | 0.9983 | 0.9997 | 1.0021 | 1.0002 | 1.0004 | 0.9975 | 0.9989 | **0.9993** | 1.0021 | 1.0009 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0022.

Reproduce: the gate-9700x skill, at the revisions above; raw/ and manifest are the sweep's.

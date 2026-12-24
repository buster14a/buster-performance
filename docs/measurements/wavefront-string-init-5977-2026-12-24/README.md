# String literals and function addresses in initializers (buster#5977, buster#6164, PR buster#6345), 2026-12-24

`wf_bench --sweep` of both drivers on the Ryzen 7 9700X under its lock, at buster `bcdde2ad7` over its base `717997137`. The head `9bc515caf` adds only tests. Each directory has its `manifest`, samples (`raw/`) and log.

## `wf-cc/`

`buster-wf-cc`, head `bcdde2ad7` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `96512931b05f84a8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0066 | 0.9999 | 0.9987 | 0.9976 | 1.0001 | 1.0002 | 0.9932 | 0.9994 | **0.9995** | 1.0066 | 1.0006 | 0.95% |
| shell | 1.0052 | 0.9996 | 0.9982 | 0.9979 | 1.0015 | 1.0008 | 0.9955 | 0.9944 | **0.9991** | 1.0052 | 1.0050 | 2.83% |

Within the 1% gate: the slowest placement reads 1.0066.

## `wf-opt/`

`buster-wf-opt -O2`, head `bcdde2ad7` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `da37df9d77ba2167`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0057 | 1.0008 | 1.0003 | 1.0028 | 0.9991 | 0.9982 | 1.0090 | 1.0064 | **1.0028** | 1.0090 | 0.9991 | 0.87% |
| shell | 1.0051 | 0.9954 | 1.0013 | 1.0021 | 0.9989 | 0.9961 | 1.0034 | 1.0030 | **1.0007** | 1.0051 | 1.0004 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0090.

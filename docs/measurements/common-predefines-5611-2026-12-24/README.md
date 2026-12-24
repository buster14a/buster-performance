# The last common predefines (buster#5611, PR buster#6328), 2026-12-24

`wf_bench --sweep` of both drivers on the Ryzen 7 9700X under its lock, at buster `9e95c122c` over its base `5e70e5afd`. The head `7d852160d` adds only a test. Each directory has its `manifest`, samples (`raw/`) and log.

## `wf-cc/`

`buster-wf-cc`, head `9e95c122c` over its base `5e70e5afd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `91e6db178e6b0a3e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9961 | 0.9988 | 0.9983 | 0.9996 | 0.9993 | 0.9991 | 0.9989 | 0.9900 | **0.9975** | 0.9996 | 0.9997 | 2.35% |
| shell | 0.9953 | 0.9994 | 0.9996 | 1.0016 | 0.9989 | 0.9997 | 0.9987 | 0.9992 | **0.9991** | 1.0016 | 1.0022 | 1.42% |
| lua33 | 0.9971 | 1.0002 | 1.0082 | 1.0023 | 0.9967 | 0.9984 | 1.0004 | 1.0061 | **1.0012** | 1.0082 | 1.0000 | 0.74% |
| musl1336 | 1.0026 | 1.0012 | 1.0068 | 0.9982 | 0.9990 | 1.0007 | 1.0048 | 1.0022 | **1.0019** | 1.0068 | 1.0012 | 0.77% |
| ctest220 | 0.9950 | 0.9968 | 0.9997 | 1.0002 | 1.0011 | 0.9947 | 0.9981 | 1.0017 | **0.9984** | 1.0017 | 1.0064 | 3.11% |

Within the 1% gate: the slowest placement reads 1.0082.

## `wf-opt/`

`buster-wf-opt -O2`, head `9e95c122c` over its base `5e70e5afd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7281d055b3c76558`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0026 | 1.0020 | 0.9979 | 1.0012 | 1.0031 | 0.9984 | 1.0007 | 1.0030 | **1.0011** | 1.0031 | 1.0000 | 0.52% |
| shell | 1.0026 | 1.0008 | 1.0013 | 1.0024 | 1.0035 | 0.9987 | 0.9972 | 1.0008 | **1.0009** | 1.0035 | 0.9992 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0035.

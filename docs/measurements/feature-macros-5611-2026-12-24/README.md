# Feature macros say what the engine has (buster#5611, PR buster#6320), 2026-12-24

`wf_bench --sweep` of both drivers on the Ryzen 7 9700X under its lock, at buster `3b45859e4` over its base `c43eb09ba`. The merged head `225167b5d` adds `main` and a change to the tests only. Each directory has its `manifest`, samples (`raw/`) and log.

## `wf-cc/`

`buster-wf-cc`, head `3b45859e4` over its base `c43eb09ba` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fd49784db455b578`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0008 | 1.0011 | 1.0009 | 1.0002 | 1.0028 | 1.0082 | 0.9993 | 1.0020 | **1.0019** | 1.0082 | 1.0006 | 0.42% |
| shell | 0.9986 | 1.0059 | 1.0015 | 1.0002 | 1.0018 | 0.9973 | 0.9999 | 0.9994 | **1.0006** | 1.0059 | 1.0014 | 0.89% |

Within the 1% gate: the slowest placement reads 1.0082.

## `wf-opt/`

`buster-wf-opt -O2`, head `3b45859e4` over its base `c43eb09ba` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4585d9b860092abd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9986 | 0.9963 | 0.9981 | 1.0011 | 1.0024 | 0.9981 | 1.0019 | 1.0020 | **0.9998** | 1.0024 | 0.9989 | 1.26% |
| shell | 1.0036 | 0.9974 | 1.0008 | 1.0035 | 0.9980 | 0.9979 | 1.0033 | 1.0019 | **1.0008** | 1.0036 | 1.0010 | 0.81% |

Within the 1% gate: the slowest placement reads 1.0036.

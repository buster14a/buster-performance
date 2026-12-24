# A compare-exchange that succeeds leaves `*expected` alone (buster#6259, PR buster#6386)

`wf_bench --sweep` of `1b988bd1c` over `681421d57`, for `buster-wf-opt`. The PR's two later commits, up to `7652b89fe`, change tests only. `opt/` has the raw samples, the binaries' hashes and the machine's state.

`buster-wf-cc` wasn't timed: both trees build the same file, byte for byte. Neither unit below has a compare-exchange, so their objects are `main`'s, and what this times is what the new code costs other functions.

`buster-wf-opt -O2`, head `1b988bd1c` over its base `681421d57` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `457d439e1172deeb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0022 | 1.0008 | 0.9987 | 1.0028 | 1.0008 | 0.9999 | 0.9962 | 0.9985 | **1.0000** | 1.0028 | 1.0011 | 0.81% |
| shell | 1.0037 | 0.9991 | 0.9990 | 1.0021 | 1.0018 | 1.0025 | 0.9978 | 0.9976 | **1.0004** | 1.0037 | 0.9999 | 1.14% |

Within the 1% gate: the slowest placement reads 1.0037.

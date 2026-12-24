# A condition tests all bits of a wide bit-field (buster#6260, PR buster#6395)

`wf_bench --sweep` of `5f8b68d32` over `681421d57`, for both drivers. The PR's head is `90d57516b`: its two later commits change tests and `wf_gates` only, no source of a driver. `cc/` and `opt/` have the raw samples, the binaries' hashes and the machine's state.

`buster-wf-cc`, head `5f8b68d32` over its base `681421d57` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `93a7c1c40748b06a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9993 | 1.0008 | 1.0003 | 0.9973 | 0.9992 | 1.0004 | 0.9975 | 1.0056 | **1.0001** | 1.0056 | 1.0007 | 0.62% |
| shell | 0.9988 | 0.9986 | 1.0013 | 1.0010 | 0.9986 | 0.9967 | 1.0000 | 0.9967 | **0.9990** | 1.0013 | 1.0021 | 0.87% |

Within the 1% gate: the slowest placement reads 1.0056.

`buster-wf-opt -O2`, head `5f8b68d32` over its base `681421d57` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f35c08be5465ecc6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0011 | 0.9950 | 0.9989 | 1.0018 | 1.0040 | 0.9970 | 1.0049 | 0.9975 | **1.0000** | 1.0049 | 1.0001 | 0.52% |
| shell | 0.9991 | 0.9974 | 0.9988 | 1.0031 | 1.0028 | 0.9956 | 1.0027 | 0.9992 | **0.9998** | 1.0031 | 0.9996 | 0.59% |

Within the 1% gate: the slowest placement reads 1.0049.

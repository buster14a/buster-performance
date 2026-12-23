`buster-wf-opt -O2`, head `4bafae535` over its base `626b6db2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `64e55a2ac4095183`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9970 | 1.0021 | 0.9965 | 1.0018 | 0.9950 | 0.9968 | 0.9999 | 1.0041 | **0.9992** | 1.0041 | 0.9997 | 1.06% |
| shell | 0.9911 | 0.9964 | 0.9923 | 0.9998 | 0.9929 | 0.9919 | 0.9970 | 0.9988 | **0.9950** | 0.9998 | 1.0001 | 0.28% |
| lua33 | 1.0006 | 1.0020 | 1.0016 | 0.9988 | 0.9952 | 0.9952 | 0.9999 | 1.0008 | **0.9993** | 1.0020 | 0.9997 | 0.96% |
| raddbg | 0.9933 | 0.9967 | 0.9944 | 0.9987 | 0.9901 | 0.9968 | 0.9974 | 1.0016 | **0.9961** | 1.0016 | 0.9996 | 0.72% |
| radbin | 0.9911 | 0.9966 | 0.9928 | 0.9924 | 0.9879 | 0.9953 | 0.9952 | 0.9987 | **0.9937** | 0.9987 | 1.0008 | 0.78% |
| lnk | 1.0081 | 1.0115 (first 1.0127) | 1.0067 | 1.0097 | 1.0021 | 1.0089 | 1.0095 | 1.0137 (first 1.0129) | **1.0088** | 1.0137 | 1.0000 | 0.64% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lnk at p528 | 1.0115 | 1.0010 | 0.47% |
| lnk at p3696 | 1.0137 | 1.0010 | 0.50% |

**Over the 1% gate**: the slowest placement reads 1.0137.

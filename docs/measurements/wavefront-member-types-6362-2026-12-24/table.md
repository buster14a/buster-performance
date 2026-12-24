`buster-wf-opt -O2`, head `f2af08533` over its base `6b009f654` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `fee47abb4263c1a5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9829 | 0.9839 | 0.9855 | 0.9872 | 0.9822 | 0.9873 | 0.9838 | 0.9813 | **0.9842** | 0.9873 | 0.9992 | 0.86% |
| lua33 | 0.9948 | 0.9953 | 0.9958 | 0.9955 | 0.9963 | 0.9978 | 0.9955 | 0.9958 | **0.9958** | 0.9978 | 1.0004 | 0.83% |
| radbin | 0.9966 | 0.9989 | 0.9977 | 0.9996 | 0.9962 | 0.9974 | 0.9956 | 0.9969 | **0.9974** | 0.9996 | 0.9996 | 0.39% |
| lnk | 0.9947 | 0.9955 | 0.9935 | 0.9957 | 0.9929 | 0.9960 | 0.9932 | 0.9924 | **0.9942** | 0.9960 | 1.0008 | 0.77% |

Within the 1% gate: the slowest placement reads 0.9996.

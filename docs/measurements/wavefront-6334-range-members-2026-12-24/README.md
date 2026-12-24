# A value without braces for a range leaves the other members (buster#6334)

`fuzz.py SCRATCH SEED ARRAYS DRIVER...` compares generated initializers with clang, which compiles them written member by member.

`buster-wf-cc`, head `a5cac498d` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ce84201aa066639c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0029 | 1.0019 | 0.9999 | 0.9988 | 0.9984 | 1.0002 | 1.0011 | 0.9981 | **1.0002** | 1.0029 | 0.9989 | 0.96% |
| shell | 1.0056 | 1.0003 | 1.0016 | 0.9979 | 1.0019 | 1.0064 | 1.0005 | 0.9995 | **1.0017** | 1.0064 | 1.0007 | 0.56% |

Within the 1% gate: the slowest placement reads 1.0064.

`buster-wf-opt -O2`, head `a5cac498d` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `11dbcae40e0fe62f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9966 | 0.9988 | 1.0031 | 1.0014 | 0.9978 | 0.9987 | 0.9975 | 1.0017 | **0.9994** | 1.0031 | 1.0009 | 0.56% |
| shell | 0.9980 | 1.0010 | 1.0011 | 1.0037 | 0.9983 | 0.9999 | 1.0015 | 1.0039 | **1.0009** | 1.0039 | 1.0003 | 0.72% |

Within the 1% gate: the slowest placement reads 1.0039.

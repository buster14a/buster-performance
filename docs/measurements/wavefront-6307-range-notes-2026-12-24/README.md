# A value for a range forgets the notes of each of its elements (buster#6307)

The generator that compares initializers with clang is `fuzz.py` in [the record of #6254](../wavefront-6254-replaced-values-2026-12-24).

`buster-wf-cc`, head `2857366e2` over its base `26bee6f9d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bc004acd59b44d73`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0038 | 0.9994 | 0.9975 | 1.0002 | 0.9963 | 1.0037 | 0.9989 | 1.0002 | **1.0000** | 1.0038 | 1.0001 | 0.92% |
| shell | 1.0021 | 1.0032 | 0.9951 | 1.0029 | 1.0007 | 1.0040 | 1.0018 | 1.0003 | **1.0013** | 1.0040 | 1.0007 | 0.92% |

Within the 1% gate: the slowest placement reads 1.0040.

`buster-wf-opt -O2`, head `2857366e2` over its base `26bee6f9d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2ae7faaf52383f98`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0046 | 1.0013 | 1.0021 | 1.0002 | 0.9933 | 0.9957 | 1.0026 | 0.9947 | **0.9993** | 1.0046 | 1.0010 | 0.71% |
| shell | 1.0023 | 0.9984 | 0.9992 | 0.9980 | 0.9973 | 0.9979 | 1.0023 | 0.9960 | **0.9989** | 1.0023 | 1.0009 | 0.54% |

Within the 1% gate: the slowest placement reads 1.0046.

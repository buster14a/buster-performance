`buster-wf-opt -O2`, head `b813b8f28` over its base `e91559581` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `177fd230b47e50f1`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 | 1.0021 | 1.0101 (first 1.0101) | 1.0056 | 1.0056 | 1.0017 | 1.0082 | 1.0002 | **1.0045** | 1.0101 | 1.0005 | 1.01% |
| shell | 1.0025 | 1.0031 | 1.0064 | 1.0073 | 1.0040 | 1.0033 | 1.0085 (first 1.0101) | 1.0041 | **1.0049** | 1.0085 | 0.9998 | 0.70% |
| lua33 | 1.0063 | 1.0106 (first 1.0133) | 1.0112 (first 1.0148) | 1.0066 | 1.0059 | 1.0078 | 1.0087 | 1.0045 | **1.0077** | 1.0112 | 0.9993 | 0.63% |
| musl1336 | 1.0026 | 1.0134 (first 1.0142) | 1.0125 (first 1.0116) | 1.0068 (first 1.0103) | 1.0076 | 1.0132 (first 1.0122) | 1.0016 | 0.9995 | **1.0072** | 1.0134 | 0.9985 | 2.06% |
| ctest220 | 0.9651 | 0.9802 | 0.9678 | 0.9688 | 0.9688 | 0.9798 | 0.9734 | 0.9717 | **0.9720** | 0.9802 | 1.0049 | 2.25% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1056 | 1.0101 | 1.0008 | 0.51% |
| shell at p3168 | 1.0085 | 1.0020 | 1.35% |
| lua33 at p528 | 1.0106 | 0.9984 | 0.80% |
| lua33 at p1056 | 1.0112 | 0.9996 | 0.43% |
| musl1336 at p528 | 1.0134 | 0.9993 | 1.08% |
| musl1336 at p1056 | 1.0125 | 0.9980 | 0.52% |
| musl1336 at p1584 | 1.0068 | 1.0016 | 1.13% |
| musl1336 at p2640 | 1.0132 | 1.0015 | 1.09% |

**Over the 1% gate**: the slowest placement reads 1.0134.

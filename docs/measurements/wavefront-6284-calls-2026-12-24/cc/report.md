`buster-wf-cc`, head `bcc76e502` over its base `6ffb083ca` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `333a51704b2cc5ab`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0025 (first 1.0118) | 1.0006 | 1.0002 | 0.9937 | 0.9983 | 0.9997 | 0.9976 | 1.0011 | **0.9992** | 1.0025 | 1.0002 | 2.10% |
| shell | 1.0026 | 0.9999 | 1.0000 | 0.9985 | 0.9974 | 0.9999 | 0.9996 | 1.0028 | **1.0001** | 1.0028 | 1.0008 | 1.53% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p0 | 1.0025 | 0.9988 | 0.55% |

Within the 1% gate: the slowest placement reads 1.0028.

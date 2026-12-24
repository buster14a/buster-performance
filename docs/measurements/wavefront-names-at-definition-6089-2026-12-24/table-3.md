`buster-wf-opt -O2`, head `123263194` over its base `1f59c3852` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `bdff997de909cd30`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0068 | 1.0045 | 0.9991 | 1.0030 | 1.0060 | 1.0075 | 1.0061 | 1.0072 | **1.0050** | 1.0075 | 1.0001 | 0.48% |
| lua33 | 1.0070 | 1.0045 | 1.0046 | 1.0064 | 1.0084 (first 1.0112) | 1.0099 | 1.0052 | 1.0055 | **1.0064** | 1.0099 | 1.0004 | 0.49% |
| radbin | 1.0046 | 1.0074 | 1.0061 | 1.0050 | 0.9994 | 1.0049 | 1.0060 | 1.0057 | **1.0049** | 1.0074 | 0.9996 | 0.29% |
| lnk | 1.0046 | 1.0058 | 1.0030 | 1.0064 | 0.9999 | 1.0053 | 1.0034 | 1.0074 | **1.0045** | 1.0074 | 1.0000 | 0.49% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p2112 | 1.0084 | 0.9994 | 0.40% |

Within the 1% gate: the slowest placement reads 1.0099.

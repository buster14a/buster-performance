`buster-wf-opt -O2`, head `038cd0ea3` over its base `bd8de32dd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f5fed9aad87c5f29`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9983 | 0.9995 | 1.0007 | 1.0014 | 0.9945 | 0.9997 | 0.9966 | 0.9936 | **0.9980** | 1.0014 | 1.0008 | 1.02% |
| lua33 | 1.0006 | 1.0085 | 1.0058 | 1.0058 | 0.9966 | 1.0043 | 1.0053 | 1.0041 | **1.0039** | 1.0085 | 0.9999 | 0.71% |
| radbin | 1.0024 | 1.0003 | 1.0057 | 1.0056 | 0.9975 | 1.0012 | 0.9970 | 1.0010 | **1.0013** | 1.0057 | 1.0004 | 0.33% |
| lnk | 1.0007 | 1.0009 | 1.0011 | 1.0033 | 0.9959 | 1.0034 | 0.9932 | 0.9990 | **0.9997** | 1.0034 | 1.0001 | 0.48% |

Within the 1% gate: the slowest placement reads 1.0085.

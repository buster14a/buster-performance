# buster-cc qualification for #6762

`buster-cc`, head `5b460ebbe` over its base `5de6907c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7f145ffeaa1deee4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0051 (17 rounds) | 0.9992 (15 rounds) | 1.0052 (17 rounds) | 0.9941 (15 rounds) | 0.9989 (17 rounds) | 1.0026 (15 rounds) | 1.0015 (17 rounds) | 0.9973 (17 rounds) | **1.0005** | 1.0052 | 0.9990 | 2.31% |
| shell | 1.0050 (19 rounds) | 1.0031 (17 rounds) | 1.0006 (17 rounds) | 0.9980 (17 rounds) | 1.0036 (17 rounds) | 1.0061 (21 rounds) | 1.0006 (19 rounds) | 0.9991 (17 rounds) | **1.0020** | 1.0061 | 1.0024 | 0.73% |
| lua33 | 1.0094 | 0.9994 (15 rounds) | 1.0042 (17 rounds) | 1.0043 (17 rounds) | 1.0042 (19 rounds) | 1.0028 (17 rounds) | 1.0049 (17 rounds) | 1.0068 (23 rounds) | **1.0045** | 1.0094 | 1.0012 | 0.99% |
| musl1336 | 1.0054 (17 rounds) | 1.0020 (15 rounds) | 0.9993 (15 rounds) | 0.9963 (17 rounds) | 1.0032 (17 rounds) | 1.0043 (17 rounds) | 0.9985 (17 rounds) | 1.0063 (23 rounds) | **1.0019** | 1.0063 | 1.0001 | 0.97% |
| ctest220 | 1.0048 (21 rounds) | 0.9990 (21 rounds) | 0.9959 (21 rounds) | 1.0003 (19 rounds) | 0.9976 (19 rounds) | 0.9949 (23 rounds) | 1.0028 (19 rounds) | 1.0015 (19 rounds) | **0.9996** | 1.0048 | 1.0051 | 1.52% |
| raddbg | 1.0030 (15 rounds) | 1.0009 (15 rounds) | 1.0004 (15 rounds) | 1.0003 (15 rounds) | 1.0020 (17 rounds) | 0.9985 (17 rounds) | 1.0004 (17 rounds) | 1.0005 (17 rounds) | **1.0007** | 1.0030 | 1.0000 | 0.48% |
| radbin | 1.0031 (15 rounds) | 0.9986 (15 rounds) | 0.9991 (15 rounds) | 1.0011 (19 rounds) | 1.0004 (21 rounds) | 1.0009 (19 rounds) | 1.0008 (21 rounds) | 0.9983 (19 rounds) | **1.0003** | 1.0031 | 1.0015 | 0.61% |
| lnk | 1.0065 (21 rounds) | 1.0022 (17 rounds) | 1.0001 (15 rounds) | 1.0007 (19 rounds) | 1.0023 (19 rounds) | 1.0011 (19 rounds) | 1.0013 (21 rounds) | 0.9880 (19 rounds) | **1.0003** | 1.0065 | 1.0028 | 2.20% |

Within the 1% gate: the slowest placement reads 1.0094.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples
and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was
unset. No manual timing or trial comparison was used.

The request log reported no busy-process warning. The shared controller
does not snapshot /proc/loadavg. The machine and exact cell inputs are
recorded in the receipts.

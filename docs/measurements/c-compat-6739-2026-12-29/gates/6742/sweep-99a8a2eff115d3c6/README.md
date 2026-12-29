# buster-cc qualification for #6784

`buster-cc`, head `164e4e38a` over its base `5de6907c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `99a8a2eff115d3c6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0043 (17 rounds) | 1.0015 (15 rounds) | 1.0015 (15 rounds) | 1.0039 (17 rounds) | 0.9979 (15 rounds) | 0.9986 (15 rounds) | 0.9995 (17 rounds) | 1.0021 (15 rounds) | **1.0012** | 1.0043 | 1.0010 | 2.02% |
| shell | 1.0013 (19 rounds) | 0.9998 (17 rounds) | 1.0041 (17 rounds) | 1.0031 (17 rounds) | 1.0022 (17 rounds) | 0.9994 (17 rounds) | 1.0027 (19 rounds) | 0.9998 (17 rounds) | **1.0016** | 1.0041 | 1.0007 | 1.10% |
| lua33 | 1.0099 | 0.9969 (17 rounds) | 1.0017 (15 rounds) | 1.0007 (15 rounds) | 1.0006 (15 rounds) | 0.9996 (17 rounds) | 1.0011 (17 rounds) | 0.9997 (15 rounds) | **1.0013** | 1.0099 | 1.0011 | 0.60% |
| musl1336 | 1.0047 (19 rounds) | 1.0017 (19 rounds) | 0.9981 (15 rounds) | 1.0006 (15 rounds) | 0.9994 (15 rounds) | 1.0021 (15 rounds) | 0.9973 (15 rounds) | 0.9994 (15 rounds) | **1.0004** | 1.0047 | 0.9990 | 0.88% |
| ctest220 | 1.0003 (first 1.0127) | 1.0003 (23 rounds) | 0.9979 (21 rounds) | 0.9954 (23 rounds) | 1.0011 (19 rounds) | 0.9901 (21 rounds) | 1.0004 (19 rounds) | 1.0063 (21 rounds) | **0.9990** | 1.0063 | 1.0041 | 1.17% |
| raddbg | 1.0017 (15 rounds) | 0.9989 (17 rounds) | 1.0015 (15 rounds) | 1.0012 (15 rounds) | 0.9979 (15 rounds) | 1.0004 (15 rounds) | 0.9978 (15 rounds) | 0.9926 (15 rounds) | **0.9990** | 1.0017 | 0.9987 | 1.63% |
| radbin | 0.9999 (17 rounds) | 0.9965 (17 rounds) | 1.0004 (17 rounds) | 1.0014 (19 rounds) | 0.9978 (15 rounds) | 0.9989 (17 rounds) | 0.9976 (17 rounds) | 1.0005 (17 rounds) | **0.9991** | 1.0014 | 0.9992 | 0.94% |
| lnk | 0.9992 (15 rounds) | 0.9984 (17 rounds) | 0.9997 (15 rounds) | 1.0023 (17 rounds) | 0.9968 (15 rounds) | 0.9990 (15 rounds) | 1.0019 (15 rounds) | 0.9964 (17 rounds) | **0.9992** | 1.0023 | 0.9999 | 1.07% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p0 | 1.0003 | 1.0052 | 0.93% |

Within the 1% gate: the slowest placement reads 1.0099.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples
and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was
unset. No manual timing or trial comparison was used.

The request log reported no busy-process warning. The shared controller
does not snapshot /proc/loadavg. The machine and exact cell inputs are
recorded in the receipts.

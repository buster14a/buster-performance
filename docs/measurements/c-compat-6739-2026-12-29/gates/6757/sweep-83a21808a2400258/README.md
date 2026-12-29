# buster-cc qualification for #6794

`buster-cc`, head `489b8a128` over its base `c7289836d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `83a21808a2400258`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0000 (15 rounds) | 1.0000 (15 rounds) | 1.0002 (15 rounds) | 0.9964 (15 rounds) | 0.9984 (15 rounds) | 0.9990 (15 rounds) | 0.9980 (15 rounds) | 1.0008 (15 rounds) | **0.9991** | 1.0008 | 1.0015 | 0.85% |
| shell | 0.9996 (17 rounds) | 0.9992 (15 rounds) | 1.0020 (17 rounds) | 0.9977 (17 rounds) | 1.0001 (17 rounds) | 0.9993 (17 rounds) | 0.9973 (17 rounds) | 0.9987 (17 rounds) | **0.9992** | 1.0020 | 1.0017 | 0.75% |
| lua33 | 1.0015 (15 rounds) | 0.9968 (15 rounds) | 0.9964 (15 rounds) | 0.9992 (15 rounds) | 0.9986 (15 rounds) | 0.9992 (17 rounds) | 0.9975 (15 rounds) | 1.0012 (15 rounds) | **0.9988** | 1.0015 | 1.0010 | 0.74% |
| musl1336 | 0.9980 (15 rounds) | 0.9992 (15 rounds) | 0.9965 (15 rounds) | 0.9984 (15 rounds) | 0.9966 (15 rounds) | 0.9997 (17 rounds) | 0.9989 (15 rounds) | 0.9965 (17 rounds) | **0.9980** | 0.9997 | 0.9999 | 1.11% |
| ctest220 | 1.0013 (21 rounds) | 0.9994 (21 rounds) | 0.9931 (23 rounds) | 1.0013 (19 rounds) | 0.9990 (19 rounds) | 0.9930 | 0.9972 (15 rounds) | 0.9996 (17 rounds) | **0.9980** | 1.0013 | 1.0072 | 2.52% |
| raddbg | 1.0010 (15 rounds) | 0.9961 (15 rounds) | 0.9998 (15 rounds) | 0.9973 (15 rounds) | 0.9988 (15 rounds) | 1.0007 (17 rounds) | 1.0016 (15 rounds) | 0.9981 (15 rounds) | **0.9992** | 1.0016 | 0.9997 | 1.02% |
| radbin | 0.9999 (17 rounds) | 0.9987 (17 rounds) | 0.9987 (15 rounds) | 0.9968 (17 rounds) | 0.9945 (15 rounds) | 0.9985 (17 rounds) | 0.9992 (17 rounds) | 0.9989 (15 rounds) | **0.9982** | 0.9999 | 0.9973 | 1.58% |
| lnk | 0.9983 (15 rounds) | 0.9994 (15 rounds) | 0.9977 (15 rounds) | 0.9962 (17 rounds) | 0.9971 (17 rounds) | 0.9998 (15 rounds) | 1.0037 (17 rounds) | 0.9975 (15 rounds) | **0.9987** | 1.0037 | 0.9998 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0037.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was unset.

The request log reported no busy-process warning. The shared controller does not snapshot /proc/loadavg. Machine and cell inputs are recorded in the receipts.

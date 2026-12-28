`buster-cc`, head `8e897b542` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `90f2c013c911bc4c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0047 (17 rounds) | 1.0041 (17 rounds) | 1.0073 | 1.0064 (23 rounds) | 1.0109 (first 1.0130) | 1.0075 | 1.0034 (17 rounds) | 1.0053 (19 rounds) | **1.0062** | 1.0109 | 1.0022 | 1.96% |
| shell | 1.0050 (19 rounds) | 1.0042 (17 rounds) | 1.0008 (17 rounds) | 1.0071 (23 rounds) | 1.0019 (17 rounds) | 1.0038 (19 rounds) | 1.0029 (17 rounds) | 1.0045 (19 rounds) | **1.0038** | 1.0071 | 1.0018 | 0.47% |
| lua33 | 1.0011 (15 rounds) | 1.0013 (15 rounds) | 1.0040 (17 rounds) | 1.0014 (15 rounds) | 1.0035 (15 rounds) | 1.0029 (17 rounds) | 1.0024 (15 rounds) | 1.0019 (15 rounds) | **1.0023** | 1.0040 | 0.9994 | 0.77% |
| musl1336 | 1.0080 | 1.0049 (19 rounds) | 1.0100 (first 1.0127) | 1.0027 (17 rounds) | 1.0090 | 1.0051 (19 rounds) | 1.0022 | 1.0047 (19 rounds) | **1.0058** | 1.0100 | 0.9976 | 0.84% |
| ctest220 | 1.0019 (21 rounds) | 0.9985 (19 rounds) | 1.0022 (17 rounds) | 1.0053 (23 rounds) | 1.0015 (19 rounds) | 1.0050 (first 1.0113) | 1.0008 (21 rounds) | 1.0003 (19 rounds) | **1.0019** | 1.0053 | 1.0063 | 1.22% |
| raddbg | 1.0023 (15 rounds) | 1.0018 (15 rounds) | 1.0014 (15 rounds) | 1.0012 (15 rounds) | 1.0001 (15 rounds) | 1.0007 (19 rounds) | 0.9989 (15 rounds) | 0.9950 (15 rounds) | **1.0002** | 1.0023 | 1.0019 | 2.43% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p2112 | 1.0109 | 1.0022 | 1.27% |
| musl1336 at p1056 | 1.0100 | 1.0021 | 0.71% |
| ctest220 at p2640 | 1.0050 | 1.0043 | 0.74% |

**Over the 1% gate**: the slowest placement reads 1.0109.

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `8e897b5425e3f93df3c51062139102b2c8dd7ae4` with the tree `b0ec552121a91cf970beca426123f98c5f71431f`. The manifest `90f2c013c911bc4c` has the hashes of what was compared.

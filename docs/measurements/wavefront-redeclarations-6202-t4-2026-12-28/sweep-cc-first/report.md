`buster-cc`, head `1f4400d16` over its base `5f6794715` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a4a42a224ac52c69`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0083 | 1.0050 (21 rounds) | 0.9996 (21 rounds) | 1.0083 | 1.0074 | 1.0058 (23 rounds) | 1.0008 (17 rounds) | 1.0056 (21 rounds) | **1.0051** | 1.0083 | 0.9992 | 1.54% |
| shell | 1.0036 (17 rounds) | 1.0038 (19 rounds) | 1.0018 (19 rounds) | 1.0003 (17 rounds) | 1.0043 (19 rounds) | 0.9984 (19 rounds) | 1.0017 (19 rounds) | 1.0001 (17 rounds) | **1.0018** | 1.0043 | 1.0024 | 0.90% |
| lua33 | 1.0006 (17 rounds) | 1.0112 (first 1.0120) | 0.9936 (17 rounds) | 1.0027 (17 rounds) | 1.0038 (17 rounds) | 1.0004 (17 rounds) | 0.9970 (17 rounds) | 1.0031 (15 rounds) | **1.0016** | 1.0112 | 1.0014 | 0.72% |
| musl1336 | 1.0007 (17 rounds) | 1.0079 | 1.0026 (19 rounds) | 1.0038 (15 rounds) | 1.0053 (19 rounds) | 1.0035 (19 rounds) | 1.0081 | 1.0037 (15 rounds) | **1.0044** | 1.0081 | 0.9996 | 0.68% |
| ctest220 | 1.0015 (19 rounds) | 1.0071 | 1.0014 (21 rounds) | 0.9938 (19 rounds) | 1.0047 (21 rounds) | 1.0006 (21 rounds) | 1.0026 (21 rounds) | 1.0036 (17 rounds) | **1.0019** | 1.0071 | 1.0028 | 1.90% |
| raddbg | 1.0000 (19 rounds) | 1.0009 (19 rounds) | 1.0004 (17 rounds) | 1.0046 (19 rounds) | 1.0021 (17 rounds) | 1.0012 (19 rounds) | 1.0032 (15 rounds) | 1.0009 (15 rounds) | **1.0017** | 1.0046 | 0.9987 | 1.85% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p528 | 1.0112 | 1.0002 | 0.28% |

**Over the 1% gate**: the slowest placement reads 1.0112.

Compared: base `5f6794715eb6b8986384b1de8f17ccb9046aaa60` with the tree `e4c856f46237838cd56b3e0234ac8ccacf1df34a`, head `1f4400d163e8613128c31c263f6b8fb1230fba8e` with the tree `9247800e58f41b20e2a9ce4bc7c1fbf961276d67`. The manifest `a4a42a224ac52c69` has the hashes of what was compared.

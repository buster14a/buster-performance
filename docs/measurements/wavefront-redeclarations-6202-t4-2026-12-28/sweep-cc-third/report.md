`buster-cc`, head `061352c98` over its base `e0c6b1fbe` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `05af332b7d9b5159`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0047 (17 rounds) | 1.0033 (15 rounds) | 0.9993 (17 rounds) | 1.0073 | 1.0014 (15 rounds) | 1.0051 (19 rounds) | 1.0038 (15 rounds) | 1.0052 (21 rounds) | **1.0038** | 1.0073 | 1.0017 | 1.15% |
| shell | 0.9962 (17 rounds) | 1.0033 (17 rounds) | 1.0000 (17 rounds) | 1.0000 (17 rounds) | 1.0033 (17 rounds) | 1.0022 (17 rounds) | 1.0048 (19 rounds) | 0.9978 (17 rounds) | **1.0009** | 1.0048 | 1.0038 | 2.07% |
| lua33 | 1.0013 (15 rounds) | 0.9972 (15 rounds) | 1.0020 (17 rounds) | 0.9946 (15 rounds) | 1.0004 (15 rounds) | 1.0039 (17 rounds) | 1.0070 (23 rounds) | 0.9983 (15 rounds) | **1.0006** | 1.0070 | 0.9999 | 2.13% |
| musl1336 | 1.0053 (17 rounds) | 1.0060 (21 rounds) | 1.0032 (23 rounds) | 1.0073 | 1.0050 (17 rounds) | 1.0038 (15 rounds) | 1.0085 | 1.0100 | **1.0061** | 1.0100 | 1.0007 | 0.78% |
| ctest220 | 1.0052 (21 rounds) | 1.0015 (19 rounds) | 1.0063 (23 rounds) | 1.0054 (21 rounds) | 1.0050 (21 rounds) | 1.0023 (17 rounds) | 1.0066 (23 rounds) | 1.0023 (19 rounds) | **1.0043** | 1.0066 | 1.0068 | 1.12% |

Within the 1% gate: the slowest placement reads 1.0100.

Compared: base `e0c6b1fbe1df9c3a02f333fe59e630254b242e7d` with the tree `aa5767b78a06734e8e2d69fb2d509e4e4861b88b`, head `061352c98439483e44a19bdb08b5740d8a6b2689` with the tree `0e8f8e3a464eff5e82f6004b251f888296b2e21e`. The manifest `05af332b7d9b5159` has the hashes of what was compared.

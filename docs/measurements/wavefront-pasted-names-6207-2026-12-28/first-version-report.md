`buster-cc`, head `2a07640c3` over its base `1fc44f11d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5c7e41818b0cff56`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9982 (19 rounds) | 0.9981 (17 rounds) | 0.9982 (19 rounds) | 1.0013 (17 rounds) | 1.0028 (15 rounds) | 1.0055 (23 rounds) | 0.9990 (17 rounds) | 1.0011 (17 rounds) | **1.0005** | 1.0055 | 1.0011 | 1.57% |
| shell | 1.0049 (21 rounds) | 1.0018 (17 rounds) | 1.0030 (19 rounds) | 1.0027 (17 rounds) | 1.0035 (17 rounds) | 1.0050 (21 rounds) | 1.0010 (19 rounds) | 1.0029 (15 rounds) | **1.0031** | 1.0050 | 1.0009 | 0.57% |
| lua33 | 1.0044 (19 rounds) | 1.0035 (19 rounds) | 0.9968 (17 rounds) | 1.0006 (17 rounds) | 0.9999 (17 rounds) | 1.0055 (21 rounds) | 1.0017 (17 rounds) | 1.0013 (15 rounds) | **1.0017** | 1.0055 | 1.0013 | 1.76% |
| musl1336 | 0.9996 (19 rounds) | 1.0003 (19 rounds) | 1.0022 (17 rounds) | 0.9990 (21 rounds) | 1.0008 (15 rounds) | 1.0021 (21 rounds) | 1.0050 (19 rounds) | 0.9977 (15 rounds) | **1.0008** | 1.0050 | 0.9991 | 0.67% |
| ctest220 | 1.0031 (19 rounds) | 1.0038 (19 rounds) | 1.0053 (23 rounds) | 1.0033 (23 rounds) | 1.0008 (19 rounds) | 1.0016 (21 rounds) | 1.0011 (19 rounds) | 1.0021 (first 1.0120) | **1.0026** | 1.0053 | 1.0033 | 1.28% |
| raddbg | 1.0007 (17 rounds) | 1.0009 (17 rounds) | 1.0010 (17 rounds) | 1.0022 (17 rounds) | 1.0014 (15 rounds) | 1.0052 (21 rounds) | 1.0027 (17 rounds) | 1.0055 (21 rounds) | **1.0024** | 1.0055 | 0.9985 | 0.92% |
| radbin | 1.0115 (first 1.0103) | 1.0096 (first 1.0108) | 1.0093 | 1.0053 (23 rounds) | 1.0081 (first 1.0103) | 1.0076 (first 1.0108) | 1.0088 (first 1.0101) | 1.0068 | **1.0084** | 1.0115 | 0.9994 | 0.98% |
| lnk | 1.0026 (21 rounds) | 1.0060 | 1.0008 (19 rounds) | 1.0017 (21 rounds) | 1.0058 (23 rounds) | 1.0040 (21 rounds) | 1.0069 (23 rounds) | 1.0051 (23 rounds) | **1.0041** | 1.0069 | 0.9984 | 1.10% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p3696 | 1.0021 | 1.0041 | 0.64% |
| radbin at p0 | 1.0115 | 1.0005 | 0.37% |
| radbin at p528 | 1.0096 | 0.9997 | 0.50% |
| radbin at p2112 | 1.0081 | 1.0005 | 0.74% |
| radbin at p2640 | 1.0076 | 0.9997 | 0.53% |
| radbin at p3168 | 1.0088 | 0.9992 | 0.47% |

**Over the 1% gate**: the slowest placement reads 1.0115.

Compared: base `1fc44f11dd867409e3801f3e7290f31cc3a9ff7c` with the tree `ef1de7305548f5123af80713fd7830c70f6b0ed0`, head `2a07640c3c244596fcd65ab42ce6af69278fbb1e` with the tree `94157bc9519fb2a1a65bde53a5beeeedf964cec9`. The manifest `5c7e41818b0cff56` has the hashes of what was compared.

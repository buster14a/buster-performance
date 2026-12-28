`buster-cc`, head `940e5be71` over its base `ae2a72ab9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5556c360606da3ac`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0021 (21 rounds) | 1.0034 (19 rounds) | 0.9999 (17 rounds) | 1.0007 (17 rounds) | 0.9986 (17 rounds) | 1.0018 (19 rounds) | 1.0031 (17 rounds) | 1.0008 (17 rounds) | **1.0013** | 1.0034 | 1.0010 | 1.45% |
| shell | 0.9999 (17 rounds) | 0.9993 (17 rounds) | 0.9981 (17 rounds) | 1.0052 (19 rounds) | 1.0024 (19 rounds) | 1.0022 (17 rounds) | 1.0011 (17 rounds) | 1.0050 (19 rounds) | **1.0016** | 1.0052 | 1.0019 | 0.86% |
| lua33 | 0.9980 (15 rounds) | 0.9963 (15 rounds) | 0.9999 (15 rounds) | 1.0056 (19 rounds) | 1.0010 (17 rounds) | 1.0038 (15 rounds) | 0.9999 (15 rounds) | 1.0061 (21 rounds) | **1.0013** | 1.0061 | 1.0005 | 0.75% |
| musl1336 | 1.0005 (15 rounds) | 0.9986 (15 rounds) | 1.0010 (17 rounds) | 0.9973 (15 rounds) | 0.9980 (15 rounds) | 1.0011 (15 rounds) | 0.9981 (19 rounds) | 1.0017 (17 rounds) | **0.9995** | 1.0017 | 1.0024 | 0.97% |
| ctest220 | 0.9957 (19 rounds) | 1.0014 (19 rounds) | 1.0014 (19 rounds) | 1.0010 (21 rounds) | 0.9986 (17 rounds) | 1.0064 (23 rounds) | 1.0014 (19 rounds) | 1.0045 (21 rounds) | **1.0013** | 1.0064 | 1.0065 | 1.29% |
| raddbg | 1.0047 (17 rounds) | 1.0047 (17 rounds) | 1.0006 (23 rounds) | 0.9990 (15 rounds) | 1.0013 (15 rounds) | 1.0056 (17 rounds) | 1.0062 (23 rounds) | 1.0017 (17 rounds) | **1.0030** | 1.0062 | 0.9999 | 0.59% |
| radbin | 1.0032 (17 rounds) | 1.0015 (21 rounds) | 1.0021 (17 rounds) | 1.0032 (19 rounds) | 1.0024 (17 rounds) | 1.0077 | 1.0033 (21 rounds) | 1.0049 (21 rounds) | **1.0035** | 1.0077 | 1.0024 | 0.99% |
| lnk | 1.0023 (15 rounds) | 1.0041 (19 rounds) | 1.0057 (21 rounds) | 1.0036 (19 rounds) | 1.0031 (21 rounds) | 1.0053 (19 rounds) | 1.0060 | 1.0024 (21 rounds) | **1.0041** | 1.0060 | 0.9983 | 1.02% |

Within the 1% gate: the slowest placement reads 1.0077.

Compared: base `ae2a72ab943770af56b7a17021971683152c487e` with the tree `16454a8a1d665004e1109f3be2cf9da11e021ea8`, head `940e5be71745512aa53ed668a969084fb1d5bbf8` with the tree `ffa82313b7e9dde7a5a0f5c6cf0d60f88efefb28`. The manifest `5556c360606da3ac` has the hashes of what was compared.

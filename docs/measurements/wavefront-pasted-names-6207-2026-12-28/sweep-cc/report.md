`buster-cc`, head `c166ec0d5` over its base `1c4e6c05d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `918fde0957f3bc54`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0035 (15 rounds) | 0.9988 (15 rounds) | 1.0045 (first 1.0110) | 1.0020 (15 rounds) | 1.0013 (15 rounds) | 0.9985 (15 rounds) | 1.0029 (15 rounds) | 1.0039 (17 rounds) | **1.0019** | 1.0045 | 0.9995 | 1.01% |
| shell | 1.0035 (17 rounds) | 1.0032 (17 rounds) | 1.0027 (17 rounds) | 1.0047 (19 rounds) | 1.0020 (17 rounds) | 1.0023 (17 rounds) | 1.0007 (17 rounds) | 1.0017 (17 rounds) | **1.0026** | 1.0047 | 1.0017 | 0.84% |
| lua33 | 1.0012 (15 rounds) | 1.0009 (15 rounds) | 1.0069 (23 rounds) | 0.9987 (15 rounds) | 1.0026 (15 rounds) | 1.0034 (15 rounds) | 1.0022 (15 rounds) | 1.0021 (15 rounds) | **1.0023** | 1.0069 | 1.0004 | 0.47% |
| musl1336 | 0.9999 (15 rounds) | 0.9997 (15 rounds) | 1.0037 (15 rounds) | 0.9983 (17 rounds) | 0.9969 (15 rounds) | 0.9957 (17 rounds) | 0.9997 (17 rounds) | 0.9989 (15 rounds) | **0.9991** | 1.0037 | 1.0006 | 0.64% |
| ctest220 | 1.0029 (19 rounds) | 1.0022 (19 rounds) | 0.9979 (17 rounds) | 1.0036 (21 rounds) | 1.0055 (21 rounds) | 1.0037 (21 rounds) | 0.9999 (17 rounds) | 1.0036 (19 rounds) | **1.0024** | 1.0055 | 1.0055 | 1.14% |
| raddbg | 1.0021 (15 rounds) | 0.9975 (15 rounds) | 0.9992 (15 rounds) | 1.0007 (21 rounds) | 1.0016 (15 rounds) | 0.9995 (15 rounds) | 0.9983 (15 rounds) | 1.0016 (19 rounds) | **1.0001** | 1.0021 | 1.0009 | 0.97% |
| radbin | 1.0033 (17 rounds) | 0.9959 (15 rounds) | 1.0011 (17 rounds) | 1.0042 (19 rounds) | 1.0028 (17 rounds) | 1.0019 (15 rounds) | 0.9965 (15 rounds) | 1.0015 (19 rounds) | **1.0009** | 1.0042 | 1.0009 | 1.60% |
| lnk | 1.0006 (15 rounds) | 0.9977 (15 rounds) | 0.9987 (17 rounds) | 1.0041 (15 rounds) | 1.0022 (15 rounds) | 0.9996 (15 rounds) | 0.9973 (15 rounds) | 1.0008 (17 rounds) | **1.0001** | 1.0041 | 1.0006 | 0.93% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1056 | 1.0045 | 0.9996 | 0.56% |

Within the 1% gate: the slowest placement reads 1.0069.

Compared: base `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` with the tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`, head `c166ec0d50490db00abfa145ad3daace384bfd06` with the tree `c65fab49c75f4647cace5ebcb73650c04223cc79`. The manifest `918fde0957f3bc54` has the hashes of what was compared.

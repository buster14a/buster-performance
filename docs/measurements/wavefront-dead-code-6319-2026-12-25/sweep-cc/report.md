`buster-wf-cc`, head `b813b8f28` over its base `e91559581` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dfb385700d3c1a0a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 | 1.0058 | 1.0026 | 1.0036 | 1.0029 | 1.0062 | 1.0036 | 1.0009 | **1.0031** | 1.0062 | 1.0022 | 1.24% |
| shell | 1.0060 | 1.0084 | 1.0063 | 1.0069 (first 1.0129) | 1.0040 | 1.0075 | 1.0071 | 1.0059 | **1.0065** | 1.0084 | 1.0008 | 0.54% |
| lua33 | 1.0074 | 1.0105 (first 1.0102) | 1.0058 | 1.0007 | 1.0009 | 1.0063 | 1.0080 | 1.0082 (first 1.0107) | **1.0060** | 1.0105 | 1.0002 | 0.83% |
| musl1336 | 1.0047 | 1.0007 | 0.9999 | 1.0057 | 0.9985 | 1.0035 | 1.0063 | 1.0053 | **1.0031** | 1.0063 | 0.9999 | 0.81% |
| ctest220 | 1.0080 | 1.0082 | 1.0108 (first 1.0125) | 1.0092 (first 1.0100) | 1.0096 | 1.0093 | 1.0113 (first 1.0189) | 1.0069 | **1.0092** | 1.0113 | 1.0057 | 1.13% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| shell at p1584 | 1.0069 | 1.0012 | 0.30% |
| lua33 at p528 | 1.0105 | 1.0001 | 0.29% |
| lua33 at p3696 | 1.0082 | 1.0026 | 0.76% |
| ctest220 at p1056 | 1.0108 | 1.0120 | 1.34% |
| ctest220 at p1584 | 1.0092 | 1.0038 | 0.54% |
| ctest220 at p3168 | 1.0113 | 1.0023 | 0.67% |

**Over the 1% gate**: the slowest placement reads 1.0113.

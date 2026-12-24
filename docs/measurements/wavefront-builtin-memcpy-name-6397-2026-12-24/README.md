# The library's names for `__builtin_memcpy`, `memmove` and `memset` (buster#6191, PR buster#6397)

`wf_bench --sweep` of `f516ba23c` over `85204429f` for `buster-wf-opt`. `buster-wf-cc` has the same machine code with and without the
change (`same-code`), so it wasn't timed. `opt/` has the raw samples, the binaries' hashes and the machine's state.

`buster-wf-opt -O2`, head `f516ba23c` over its base `85204429f` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e8fbc10b40c4e047`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0005 | 0.9977 | 0.9992 | 1.0006 | 1.0006 | 1.0017 | 0.9974 | 0.9991 | **0.9996** | 1.0017 | 1.0007 | 0.72% |
| shell | 1.0006 | 1.0009 | 1.0010 | 1.0022 | 1.0040 | 1.0002 | 0.9941 | 1.0010 | **1.0005** | 1.0040 | 1.0006 | 0.70% |

Within the 1% gate: the slowest placement reads 1.0040.

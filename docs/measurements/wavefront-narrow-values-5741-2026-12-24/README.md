# Four fixes of wrong code (buster#6358)

2026-12-24, Ryzen 7 9700X. **Compiling takes the same time:** 1.0011 and 1.0033 of `main`'s cycles for `buster-wf-cc` over `sqlite3.c` and `shell.c`, and 1.0000 and 0.9995 for `buster-wf-opt -O2`, over eight placements each. The slowest placement is 1.0072.

buster#6358 has the values of narrow assignments (buster#5741) and of unary operators (buster#5839, buster#5853), commas in braces and brackets, and initializer lists that run again (buster#6323). On the hot path is a test of three flags at each assignment in `wf_eval_expr`,
the evaluator of `-O0`. The rest is in cold functions.

## The final head

`buster-wf-cc`, head `f6c5f805e` over its base `af6a0f9e9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a5a1f2e83f1465c2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9995 | 1.0000 | 1.0010 | 0.9997 | 1.0048 | 1.0022 | 0.9981 | 1.0034 | **1.0011** | 1.0048 | 1.0018 | 2.08% |
| shell | 0.9970 | 1.0011 | 1.0067 | 1.0030 | 1.0072 | 1.0064 | 1.0014 | 1.0032 | **1.0033** | 1.0072 | 1.0028 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0072.

`buster-wf-opt -O2`, head `f6c5f805e` over its base `af6a0f9e9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5f2da5855f1bec4e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0027 | 1.0023 | 0.9971 | 0.9970 | 0.9957 | 1.0041 | 1.0022 | 0.9985 | **1.0000** | 1.0041 | 1.0010 | 0.94% |
| shell | 1.0005 | 1.0032 | 0.9950 | 0.9994 | 0.9995 | 1.0005 | 0.9995 | 0.9981 | **0.9995** | 1.0032 | 1.0000 | 0.66% |

Within the 1% gate: the slowest placement reads 1.0041.

## The first head

`e97ca3b02` had only the first two fixes:

`buster-wf-cc`, head `e97ca3b02` over its base `c6f32de76` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `78205c6af9739abe`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 | 0.9994 | 1.0003 | 0.9997 (first 1.0113) | 1.0028 | 1.0011 | 1.0012 | 1.0009 | **1.0010** | 1.0028 | 1.0003 | 0.27% |
| shell | 0.9994 | 1.0012 | 0.9999 | 0.9986 | 0.9995 | 1.0083 | 1.0008 | 1.0019 | **1.0012** | 1.0083 | 1.0032 | 0.60% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p1584 | 0.9997 | 1.0013 | 0.53% |

Within the 1% gate: the slowest placement reads 1.0083.

`buster-wf-opt -O2`, head `e97ca3b02` over its base `c6f32de76` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dd4b43b663d647cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9978 | 1.0000 | 1.0017 | 1.0008 | 1.0016 | 1.0026 | 0.9999 | 0.9994 | **1.0005** | 1.0026 | 0.9996 | 0.70% |
| shell | 0.9955 | 0.9989 | 0.9995 | 1.0001 | 0.9997 | 0.9992 | 0.9992 | 0.9994 | **0.9989** | 1.0001 | 0.9999 | 0.54% |

Within the 1% gate: the slowest placement reads 1.0026.

## Files

`buster-wf-cc/`, `buster-wf-opt/` and the same two in `first/` have each sweep's `raw/` samples, its `manifest` with the hashes of the drivers and inputs, the machine's state and the run's log. All were made with `wf_bench --sweep build`, `send` and `report` as buster's guide says.

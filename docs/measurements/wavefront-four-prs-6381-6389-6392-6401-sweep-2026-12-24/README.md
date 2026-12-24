# buster PRs 6381, 6389, 6392 and 6401, timed together on the 9700X

One sweep of each driver for four pull requests, instead of one of each for every one of them: David approved that on
24 December 2026, when about 40 jobs waited for the machine.

- **Base:** `main` at `ee9bb872c`.
- **Head:** `7bbef2fe2`, a trial merge that isn't on GitHub. It is the base with these heads merged in this order, all
  without a conflict: #6381 at `d1915bbf2`, #6389 at `2b05722fd`, #6392 at `6b86c72aa`, #6401 at `a22d07da9`.
- **What it says about one of the four:** that the sum of them is within 1%. A cost of one could hide behind a gain of
  another. #6389 and #6392 have sweeps of their own as well (their pull requests).
- **Correctness of the merge:** `build`, `self`, `sqlite`, `lua`, `musl`, `opt`, `calls` and `gen` of `wf_gates` pass on it in
  a container, `self` with `BUSTER_WF_ER_UNITS` raised to 4,096, as #6381 does since `ad422729a`.

`buster-wf-cc`, head `7bbef2fe2` over its base `ee9bb872c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c3c8484be667364f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0025 | 1.0020 | 0.9995 | 0.9975 | 0.9990 (first 1.0105) | 1.0031 | 1.0070 | 1.0009 | **1.0014** | 1.0070 | 1.0003 | 0.54% |
| shell | 0.9995 | 1.0047 | 0.9976 | 1.0011 | 1.0024 | 1.0012 | 0.9984 | 0.9993 | **1.0005** | 1.0047 | 1.0026 | 2.44% |
| lua33 | 0.9986 | 1.0043 | 0.9968 | 0.9979 | 0.9973 | 1.0024 | 1.0049 | 1.0024 | **1.0006** | 1.0049 | 1.0016 | 0.59% |
| musl1336 | 1.0041 | 1.0036 | 1.0032 | 0.9988 | 0.9996 | 1.0016 | 1.0023 | 1.0026 | **1.0020** | 1.0041 | 1.0004 | 0.74% |
| ctest220 | 1.0027 | 1.0020 | 1.0025 | 1.0019 | 1.0024 | 1.0048 | 1.0050 | 1.0020 | **1.0029** | 1.0050 | 1.0059 | 1.07% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p2112 | 0.9990 | 1.0005 | 1.30% |

Within the 1% gate: the slowest placement reads 1.0070.

`buster-wf-opt -O2`, head `7bbef2fe2` over its base `ee9bb872c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `1f18116f3491e142`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0031 | 0.9952 | 0.9958 | 0.9986 | 0.9984 | 0.9952 | 0.9964 | 1.0016 | **0.9980** | 1.0031 | 0.9998 | 1.11% |
| shell | 1.0039 | 0.9966 | 0.9977 | 0.9998 | 1.0002 | 0.9952 | 0.9996 | 1.0028 | **0.9995** | 1.0039 | 1.0016 | 1.07% |

Within the 1% gate: the slowest placement reads 1.0039.

Reproduce: merge the four heads onto the base, then `wf_bench --sweep build`, `send` and `report`; `manifest` and `raw/` are the sweep's.

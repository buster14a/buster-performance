# Priority names and unevaluated arguments (buster#6009, buster#6088), 2026-12-24

The 1% gate of [buster#6342](https://github.com/buster14a/buster/pull/6342): `wf_bench --sweep` with its default corpora, `sqlite3` and `shell`, for both drivers. Below 1 the head is faster. `cc/` and `opt/` have the samples (`raw/`) and the `manifest`.

`buster-wf-cc`, head `885ec6c45` over its base `c3812e55e` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `eb12c81d7b8bc68c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9960 | 0.9991 | 0.9958 | 0.9990 | 1.0010 | 1.0008 | 1.0006 | 0.9983 | **0.9988** | 1.0010 | 1.0027 | 2.10% |
| shell | 0.9925 | 1.0007 | 0.9976 | 1.0024 | 0.9961 | 0.9957 | 1.0011 | 0.9993 | **0.9982** | 1.0024 | 1.0008 | 1.67% |

Within the 1% gate: the slowest placement reads 1.0024.

`buster-wf-opt -O2`, head `885ec6c45` over its base `c3812e55e` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e089e95947b1a62e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0055 | 0.9974 | 0.9963 | 1.0001 | 1.0009 | 0.9971 | 1.0012 | 1.0028 | **1.0002** | 1.0055 | 0.9983 | 0.83% |
| shell | 1.0043 | 1.0004 | 0.9967 | 1.0023 | 1.0020 | 0.9996 | 0.9984 | 1.0014 | **1.0006** | 1.0043 | 1.0010 | 0.54% |

Within the 1% gate: the slowest placement reads 1.0055.

To make them again, at the head in a buster checkout: `build/wf_bench --sweep build DIR INPUTS`, then `send` and `report`; `BUSTER_SWEEP_DRIVER=buster-wf-opt` for the second.

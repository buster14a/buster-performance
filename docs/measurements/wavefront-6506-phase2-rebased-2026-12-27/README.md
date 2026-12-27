# Wavefront `#6506` Phase 2 (Post-`#6552` Rebase) — 9700X Qualification Record (2026-12-27)

Final qualification record for **buster14a/buster#6506** Phase 2 rebased onto `5160460ab` (incorporating `#6552`'s `BUSTER_WF_WARM_FE` section placements on `wf_inl_store_body_packed_cold`, `wf_fs_listed_decl`, and `wf_fs_inline_run`). Prior pre-`#6552` sweeps (`afae25a2c` vs `8d8f423dd`) plus `--perf-stages 5` and 5x cold `perf stat` / `ru_maxrss` records are preserved at [`../wavefront-6506-phase2-2026-12-27/`](../wavefront-6506-phase2-2026-12-27/) (commit `3c3f62f1b9`).

- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, pinned core 2, under `exclusive.sh`)
- **Toolchain:** staged CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`, `c336d48383874cff`), `BUSTER_HOST_ARCH=znver5`
- **Base commit:** `5160460ab17416493582f3a9b00ae73c2e239dc5` (tree `0f9199d029259374cc48bd3c98d416347e99dc1a`)
- **Head commit:** `c45256d72c108540175db5d0dd68b4877d7f5775` (tree `1203e8433ecbd43fba72e59ea1546a6a70c09ad7`)
- **Correctness & Object Parity:** `wf_gates` passed across `build,self,tile,ctest,sqlite,lua,musl,rad,skip` (`58.52s`), `objcheck` (`26.58s`, **1,837/1,837 objects byte-for-byte identical at `-O0` and `-O2`** vs `5160460ab`), `opt,cxx,calls` (`82.54s`), `san` (`72.40s`, ASan+UBSan+LSan), and `v3` (`27.51s`).

## 1. Official 8x8 `buster-cc` (`-O0`) Sweep (`356cd801ce866beb`)

Raw samples, manifest, run log, and table: [`cc/`](cc/).

`buster-cc`, head `c45256d72` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `356cd801ce866beb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0009 (15 rounds) | 1.0035 (17 rounds) | 1.0001 (15 rounds) | 1.0008 (17 rounds) | 0.9980 (15 rounds) | 1.0009 (15 rounds) | 1.0040 (17 rounds) | 1.0004 (17 rounds) | **1.0011** | 1.0040 | 1.0017 | 1.41% |
| shell | 1.0034 (17 rounds) | 1.0006 (17 rounds) | 0.9973 (17 rounds) | 1.0018 (17 rounds) | 1.0030 (17 rounds) | 1.0036 (19 rounds) | 1.0004 (17 rounds) | 0.9999 (19 rounds) | **1.0013** | 1.0036 | 1.0017 | 0.92% |
| lua33 | 1.0035 (15 rounds) | 1.0017 (15 rounds) | 0.9971 (17 rounds) | 0.9985 (17 rounds) | 0.9963 (15 rounds) | 0.9980 (15 rounds) | 0.9965 (15 rounds) | 0.9974 (15 rounds) | **0.9986** | 1.0035 | 1.0028 | 0.70% |
| musl1336 | 0.9976 (17 rounds) | 0.9985 (15 rounds) | 0.9995 (15 rounds) | 1.0000 (15 rounds) | 0.9945 (15 rounds) | 1.0010 (17 rounds) | 1.0010 (17 rounds) | 0.9977 (15 rounds) | **0.9987** | 1.0010 | 0.9995 | 1.13% |
| ctest220 | 0.9995 (23 rounds) | 1.0008 (17 rounds) | 1.0035 (first 1.0159) | 1.0060 (first 1.0140) | 1.0022 (first 1.0141) | 1.0019 (17 rounds) | 0.9986 (19 rounds) | 1.0084 | **1.0026** | 1.0084 | 1.0063 | 1.25% |
| raddbg | 0.9993 (17 rounds) | 0.9990 (15 rounds) | 0.9950 (15 rounds) | 0.9970 (15 rounds) | 0.9979 (17 rounds) | 0.9972 (15 rounds) | 0.9983 (15 rounds) | 0.9964 (15 rounds) | **0.9975** | 0.9993 | 0.9993 | 0.64% |
| radbin | 0.9986 (21 rounds) | 0.9946 (21 rounds) | 0.9900 (21 rounds) | 0.9974 (21 rounds) | 0.9970 (21 rounds) | 0.9933 (21 rounds) | 0.9930 (21 rounds) | 0.9937 (19 rounds) | **0.9947** | 0.9986 | 1.0014 | 0.75% |
| lnk | 1.0005 (21 rounds) | 0.9956 (19 rounds) | 1.0012 (21 rounds) | 1.0022 (21 rounds) | 0.9990 (19 rounds) | 0.9985 (21 rounds) | 0.9991 (21 rounds) | 0.9999 (19 rounds) | **0.9995** | 1.0022 | 1.0019 | 1.90% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| ctest220 at p1056 | 1.0035 | 1.0062 | 1.00% |
| ctest220 at p1584 | 1.0060 | 1.0062 | 0.95% |
| ctest220 at p2112 | 1.0022 | 1.0050 | 1.04% |

Within the 1% gate: the slowest placement reads `1.0084` (64/64 cells passed).

## 2. Official 8x8 `buster-opt -O2` Sweep (`451dab847e897c6f`)

Raw samples, manifest, run log, and table: [`opt/`](opt/).

`buster-opt -O2`, head `c45256d72` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `451dab847e897c6f`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0079 | 0.9998 (15 rounds) | 1.0013 (15 rounds) | 1.0009 (15 rounds) | 1.0026 (15 rounds) | 1.0007 (15 rounds) | 1.0048 (17 rounds) | 1.0006 (15 rounds) | **1.0023** | 1.0079 | 0.9991 | 0.85% |
| shell | 1.0000 (15 rounds) | 0.9966 (15 rounds) | 1.0069 | 0.9990 (15 rounds) | 1.0028 (15 rounds) | 0.9983 (15 rounds) | 1.0030 (15 rounds) | 1.0002 (15 rounds) | **1.0009** | 1.0069 | 1.0013 | 0.75% |
| lua33 | 0.9982 (15 rounds) | 0.9986 (15 rounds) | 1.0048 (15 rounds) | 1.0011 (15 rounds) | 1.0015 (15 rounds) | 1.0017 (15 rounds) | 0.9978 (15 rounds) | 0.9975 (15 rounds) | **1.0001** | 1.0048 | 0.9994 | 0.67% |
| musl1336 | 0.9754 (17 rounds) | 1.0024 (17 rounds) | 1.0006 (17 rounds) | 0.9976 (17 rounds) | 1.0000 (17 rounds) | 0.9972 (17 rounds) | 0.9895 (15 rounds) | 1.0014 (17 rounds) | **0.9955** | 1.0024 | 1.0035 | 6.37% |
| ctest220 | 0.9970 (19 rounds) | 1.0033 (17 rounds) | 0.9956 (19 rounds) | 1.0006 (17 rounds) | 0.9943 (19 rounds) | 0.9961 (17 rounds) | 1.0030 (19 rounds) | 0.9987 (17 rounds) | **0.9986** | 1.0033 | 1.0036 | 3.09% |
| raddbg | 0.9973 (17 rounds) | 1.0003 (15 rounds) | 1.0037 (15 rounds) | 0.9962 (15 rounds) | 0.9981 (15 rounds) | 0.9986 (15 rounds) | 1.0003 (15 rounds) | 0.9990 (15 rounds) | **0.9992** | 1.0037 | 0.9990 | 0.63% |
| radbin | 0.9955 (23 rounds) | 1.0011 (15 rounds) | 1.0043 (15 rounds) | 0.9956 (15 rounds) | 0.9938 (15 rounds) | 0.9973 (17 rounds) | 0.9977 (15 rounds) | 0.9999 (19 rounds) | **0.9982** | 1.0043 | 1.0001 | 0.63% |
| lnk | 0.9952 (15 rounds) | 1.0015 (21 rounds) | 1.0027 (15 rounds) | 0.9971 (15 rounds) | 0.9975 (15 rounds) | 1.0010 (15 rounds) | 0.9991 (15 rounds) | 1.0017 (15 rounds) | **0.9995** | 1.0027 | 0.9997 | 0.53% |

Within the 1% gate: the slowest placement reads `1.0079` (64/64 cells passed on first pass).

# Wavefront `#6506` Phase 2 (Post-Review Final) — 9700X Qualification Record (2026-12-27)

Final qualification record for **buster14a/buster#6506** Phase 2 (PR `#6564`) after addressing the review findings (`issuecomment-8129027395`) and Clang Static Analyzer warning:

- Direct `eng->ident_sym_idx[id]` seeding inside the deferred-inline hash-table build loop, removing the initial `syms[]` scan, with an upfront bailout to the scalar scan when any deferred definition has `ident_asm_off[id] != 0u`.
- Visibility-masked `wf_sym_type(&syms[s])` in incremental symbol discovery with immediate cursor-relative refresh of `ready[]`/`next_ready[]` if an untagged undefined function/notype symbol appears mid-emission, preserving exact pass order.
- Removed dead store `use_ht = false` flagged by Clang Static Analyzer (`deadcode.DeadStores`).
- Added targeted regression fixtures (`deferred_asm_asc.c`, `deferred_asm_desc.c`, and `wf_vl_deferred_worklist` covering 63/64/65-def boundaries, ascending/descending far-store passes, single-tile vs `--tile-target 256` byte-identical `.o`, default and hidden `__asm__` labels direct and transitive, and strict `.text` symbol ordering).

Earlier pre-review records (`afae25a2c` vs `8d8f423dd` including `--perf-stages 5` and 5x cold `perf stat` / `ru_maxrss`, and `5160460ab` vs `c45256d72`) are preserved at [`../wavefront-6506-phase2-2026-12-27/`](../wavefront-6506-phase2-2026-12-27/) (`3c3f62f1b9`) and [`../wavefront-6506-phase2-rebased-2026-12-27/`](../wavefront-6506-phase2-rebased-2026-12-27/) (`88398ce1da`).

- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, pinned core 2, under `exclusive.sh`)
- **Toolchain:** staged CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`, `c336d48383874cff`), `BUSTER_HOST_ARCH=znver5`
- **Base commit:** `5160460ab17416493582f3a9b00ae73c2e239dc5` (tree `0f9199d029259374cc48bd3c98d416347e99dc1a`)
- **Head commit:** `14edcc5040bface4366eeccf7bf7cb86426c408d` (tree `bb9d0d4d8556327d34c52fcf0d0114829f3728f6`)
- **Correctness & Object Parity:**
  - Staged Clang `23.1.4` `--analyze -Xclang -analyzer-werror` on `cc.c` and `driver.c`: PASS (0 warnings/errors).
  - `wf_gates --only build,self,tile,ctest,sqlite,lua,musl,rad,skip`: ALL PASS (`58.62s`), including `deferred_asm_asc`, `deferred_asm_desc`, and all 12 `wf_vl_deferred_worklist` cases.
  - `wf_gates --only objcheck` vs `5160460ab`: ALL PASS (`26.55s`), **1,839/1,839 objects byte-for-byte identical at `-O0` and `-O2`** (including `deferred_asm_asc.c` and `deferred_asm_desc.c`; `buster-cc` hash `78b357aea0b3bef5`, `buster-opt` hash `e35bc50aadcd8b2b`).
  - `wf_gates --only san` (ASan+UBSan+LSan): ALL PASS (`72.26s`).
  - `wf_gates --only build,tile,ctest,sqlite,lua,musl --arch v3 --linker clang`: ALL PASS (`27.52s`).

## 1. Official 8x8 `buster-cc` (`-O0`) Sweep (`7407dc52d9405bd8`)

Raw samples, manifest, run log, and verbatim report (including `evidence` receipts): [`cc/`](cc/).

`buster-cc`, head `14edcc504` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `7407dc52d9405bd8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0026 (17 rounds) | 1.0013 (17 rounds) | 1.0041 (17 rounds) | 1.0066 (23 rounds) | 1.0021 (15 rounds) | 1.0011 (17 rounds) | 0.9990 (15 rounds) | 1.0018 (15 rounds) | **1.0023** | 1.0066 | 1.0004 | 0.56% |
| shell | 0.9957 (17 rounds) | 1.0018 (17 rounds) | 0.9998 (17 rounds) | 1.0041 (19 rounds) | 1.0022 (17 rounds) | 0.9951 (17 rounds) | 1.0002 (17 rounds) | 1.0002 (17 rounds) | **0.9999** | 1.0041 | 1.0032 | 1.94% |
| lua33 | 0.9967 (17 rounds) | 0.9996 (15 rounds) | 0.9966 (17 rounds) | 0.9988 (19 rounds) | 0.9975 (17 rounds) | 0.9982 (15 rounds) | 0.9948 (17 rounds) | 0.9955 (17 rounds) | **0.9972** | 0.9996 | 0.9997 | 1.21% |
| musl1336 | 0.9947 (17 rounds) | 1.0027 (15 rounds) | 0.9988 (19 rounds) | 0.9986 (15 rounds) | 0.9959 (17 rounds) | 0.9989 (15 rounds) | 1.0006 (17 rounds) | 1.0018 (15 rounds) | **0.9990** | 1.0027 | 1.0000 | 0.84% |
| ctest220 | 0.9976 (21 rounds) | 1.0057 | 1.0037 (21 rounds) | 1.0035 (17 rounds) | 1.0018 (19 rounds) | 1.0092 | 0.9915 (23 rounds) | 0.9990 (15 rounds) | **1.0015** | 1.0092 | 1.0062 | 2.04% |
| raddbg | 0.9990 (17 rounds) | 0.9963 (15 rounds) | 0.9977 (17 rounds) | 0.9964 (17 rounds) | 0.9986 (17 rounds) | 0.9942 (15 rounds) | 0.9989 (17 rounds) | 0.9949 (15 rounds) | **0.9970** | 0.9990 | 1.0003 | 1.14% |
| radbin | 0.9936 (21 rounds) | 1.0036 (21 rounds) | 0.9959 (21 rounds) | 0.9966 (23 rounds) | 0.9960 (19 rounds) | 0.9943 (21 rounds) | 0.9943 (21 rounds) | 0.9940 (21 rounds) | **0.9960** | 1.0036 | 1.0000 | 0.69% |
| lnk | 1.0007 (21 rounds) | 1.0036 (21 rounds) | 0.9986 (21 rounds) | 1.0026 (21 rounds) | 0.9976 (21 rounds) | 1.0032 (21 rounds) | 0.9987 (21 rounds) | 0.9988 (21 rounds) | **1.0005** | 1.0036 | 1.0015 | 0.86% |

Within the 1% gate: the slowest placement reads `1.0092` (64/64 cells passed on first pass).

## 2. Official 8x8 `buster-opt -O2` Sweep (`e92e915e1b015a97`)

Raw samples, manifest, run log, and verbatim report (including `evidence` receipts): [`opt/`](opt/).

`buster-opt -O2`, head `14edcc504` over its base `5160460ab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e92e915e1b015a97`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0036 (15 rounds) | 0.9972 (15 rounds) | 1.0014 (15 rounds) | 0.9988 (15 rounds) | 1.0014 (15 rounds) | 0.9989 (15 rounds) | 1.0015 (15 rounds) | 1.0028 (15 rounds) | **1.0007** | 1.0036 | 1.0012 | 0.71% |
| shell | 1.0026 (17 rounds) | 0.9957 (17 rounds) | 1.0009 (17 rounds) | 0.9994 (17 rounds) | 1.0007 (15 rounds) | 0.9972 (15 rounds) | 1.0024 (15 rounds) | 1.0040 (19 rounds) | **1.0004** | 1.0040 | 0.9995 | 0.50% |
| lua33 | 1.0002 (17 rounds) | 1.0022 (15 rounds) | 1.0062 (19 rounds) | 1.0003 (15 rounds) | 1.0020 (15 rounds) | 1.0004 (15 rounds) | 1.0021 (15 rounds) | 1.0021 (15 rounds) | **1.0019** | 1.0062 | 0.9998 | 0.42% |
| musl1336 | 1.0050 (19 rounds) | 1.0057 (21 rounds) | 1.0070 | 1.0029 (17 rounds) | 1.0019 (19 rounds) | 1.0009 (17 rounds) | 0.9833 (17 rounds) | 1.0045 (19 rounds) | **1.0014** | 1.0070 | 1.0003 | 2.59% |
| ctest220 | 0.9983 (19 rounds) | 0.9960 (19 rounds) | 1.0029 (19 rounds) | 1.0008 (19 rounds) | 0.9977 (21 rounds) | 0.9931 (19 rounds) | 0.9996 (19 rounds) | 1.0029 (19 rounds) | **0.9989** | 1.0029 | 1.0016 | 1.74% |
| raddbg | 1.0008 (15 rounds) | 0.9958 (15 rounds) | 1.0017 (15 rounds) | 0.9995 (13 rounds) | 0.9970 (15 rounds) | 0.9972 (15 rounds) | 1.0044 (15 rounds) | 1.0012 (15 rounds) | **0.9997** | 1.0044 | 0.9990 | 0.54% |
| radbin | 0.9942 (15 rounds) | 0.9938 (19 rounds) | 1.0021 (15 rounds) | 0.9977 (15 rounds) | 0.9948 (23 rounds) | 0.9977 (17 rounds) | 0.9969 (17 rounds) | 1.0020 (17 rounds) | **0.9974** | 1.0021 | 1.0010 | 1.42% |
| lnk | 0.9988 (21 rounds) | 0.9969 (15 rounds) | 1.0052 (17 rounds) | 0.9992 (17 rounds) | 0.9981 (15 rounds) | 0.9969 (15 rounds) | 0.9968 (15 rounds) | 1.0049 (17 rounds) | **0.9996** | 1.0052 | 0.9995 | 0.38% |

Within the 1% gate: the slowest placement reads `1.0070` (64/64 cells passed on first pass).

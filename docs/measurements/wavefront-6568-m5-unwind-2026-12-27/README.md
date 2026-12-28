# Wavefront M5: Unwinding at every instruction in `-O0` and `-O2` (#6568, Part of #6180)

Qualification measurements for [buster14a/buster#6568](https://github.com/buster14a/buster/issues/6568) (M5 of [#6180](https://github.com/buster14a/buster/issues/6180)), run on the Ryzen 7 9700X (`benchpress`, AMD Ryzen 7 9700X 8-Core Processor, Zen 5, SMT sibling offline, under `exclusive.sh`).

## Revisions compared

- **Base:** `703deb72c2ab403a902c382efd7ca4311764371c` (tree `b98d102ad1cef04d5934240ad3f4c5b8fb0e51da`)
- **Head:** `3d3ec76fdbb378a121820b10f6f1848e776c84cf` (tree `1c0f4e22199dc52d23550bc66061aac695f2a5d7`)

## 1. Five-corpus × 8-placement 9700X sweeps (`wf_bench --sweep`)

### `buster-cc` (`-O0`, manifest `8122f5e2df0de2b6`) — **PASS (within 1% gate)**

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9943 (15) | 0.9993 (15) | 1.0002 (15) | 1.0028 (17) | 1.0036 (15) | 1.0014 (15) | 1.0028 (15) | 1.0014 (15) | **1.0007** | 1.0036 | 1.0007 | 1.61% |
| shell | 1.0043 (19) | 0.9978 (17) | 0.9995 (17) | 0.9993 (17) | 1.0042 (19) | 1.0023 (17) | 1.0025 (17) | 1.0006 (17) | **1.0013** | 1.0043 | 1.0007 | 0.48% |
| lua33 | 1.0031 (15) | 0.9994 (15) | 1.0024 (15) | 1.0028 (17) | 1.0015 (17) | 1.0073 | 1.0030 (15) | 1.0013 (15) | **1.0026** | 1.0073 | 1.0018 | 1.00% |
| musl1336 | 1.0025 (15) | 1.0009 (17) | 1.0054 (19) | 0.9991 (17) | 1.0032 (17) | 1.0016 (15) | 1.0023 (15) | 1.0013 (15) | **1.0020** | 1.0054 | 1.0008 | 0.96% |
| ctest220 | 1.0021 (19) | 1.0017 (19) | 1.0010 (21) | 1.0019 (17) | 1.0085 | 0.9972 (15) | 1.0028 | 0.9931 (23) | **1.0010** | 1.0085 | 1.0028 | 1.35% |

Slowest placement across all 40 cells: **`1.0085`** (`cc/report.txt`, `cc/raw/*.raw`, `cc/manifest`).

### `buster-opt -O2` (manifest `d909222b6bdecc0f`) — **PASS (within 1% gate)**

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0073 | 1.0091 | 1.0098 | 1.0085 | 1.0100 | 1.0033 (15) | 1.0045 (15) | 1.0024 (15) | **1.0068** | 1.0100 | 1.0004 | 0.66% |
| shell | 1.0063 (21) | 1.0037 (17) | 1.0043 (17) | 1.0038 (17) | 1.0052 (19) | 1.0031 (15) | 1.0032 (17) | 1.0035 (17) | **1.0041** | 1.0063 | 1.0000 | 1.00% |
| lua33 | 1.0063 (19) | 0.9997 (15) | 1.0030 (13) | 1.0056 (17) | 1.0076 | 1.0001 (15) | 1.0027 (15) | 1.0035 (15) | **1.0036** | 1.0076 | 1.0001 | 1.00% |
| musl1336 | 1.0081 | 1.0078 | 0.9918 (17) | 1.0070 | 1.0096 (first 1.0117) | 1.0053 (19) | 1.0027 (17) | 0.9990 (15) | **1.0039** | 1.0096 | 0.9977 | 3.15% |
| ctest220 | 0.9967 (19) | 1.0033 (19) | 1.0071 | 1.0015 (17) | 1.0062 (23) | 1.0034 (19) | 1.0032 (19) | 1.0026 (19) | **1.0030** | 1.0071 | 1.0004 | 0.91% |

Retested with 2x copies: `musl1336 at p2112` = `1.0096` (`main again` `0.9996`, spread `1.29%`).
Slowest placement across all 40 cells: **`1.0100`** (`opt/report.txt`, `opt/raw/*.raw`, `opt/manifest`).

## 2. Balanced `sqlite3.c` paired wall-time and whole-core-cycle checks (`--pair --core-cycles --copies 8 --reps 15`, `p0`)

Each run interleaves 8 fresh copies per arm (`base`, `head`, and an identical `base` A/A `ctrl`) on CPU 2 with SMT sibling offline.

### 2a. Existing output (`--out-state existing`: `pair/sqlite3_existing.txt`, `pair/sqlite3_cc_existing.raw`, `pair/sqlite3_opt_existing.raw`)

| Driver | Metric | Base mean | Head mean | After-itself ratio | `copy-gmean` (95% CI) | `round-trim` (95% CI) | A/A `ctrl` `copy-gmean` |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| `buster-cc` (`-O0`) | Wall time | `9.191 ms` | `9.185 ms` | **`0.9994`** | `0.9994 [0.9976, 1.0012]` | `0.9995 [0.9977, 1.0014]` | `1.0016 [0.9974, 1.0059]` |
| `buster-cc` (`-O0`) | Whole-core cycles | `50.961M` | `50.934M` | **`0.9995`** | `0.9995 [0.9975, 1.0014]` | `0.9996 [0.9978, 1.0014]` | `1.0018 [0.9974, 1.0063]` |
| `buster-opt` (`-O2`) | Wall time | `36.742 ms` | `37.013 ms` | **`1.0074`** | `1.0074 [1.0059, 1.0088]` | `1.0075 [1.0070, 1.0080]` | `1.0006 [0.9990, 1.0023]` |
| `buster-opt` (`-O2`) | Whole-core cycles | `203.777M` | `205.264M` | **`1.0073`** | `1.0073 [1.0058, 1.0088]` | `1.0075 [1.0070, 1.0080]` | `1.0006 [0.9990, 1.0023]` |

### 2b. Fresh output (`--out-state new`: `pair/sqlite3_new*.txt`, `pair/sqlite3_*_new*.raw`)

Each run writes to a fresh non-existent output path in `/tmp` (deleted outside the timer). Because `wf_bench --pair` caps `--copies` at `8` per invocation and block `r1` had `#5789` 4 KiB physical page-cache copy-placement outliers (making `buster-cc`'s `ctrl` interval `±0.67%`, wider than the `±0.5%` repeat threshold in `docs/wavefront-debug-info.md`, and widening `buster-opt`'s 8-copy `copy-gmean` upper bound to `1.0114`), we kept `r1` untouched and collected balanced follow-up 8-copy blocks (`r2` for `buster-cc` and `buster-opt`, plus `r3` for `buster-opt`) on the exact same binaries at `p0`, yielding 16 fresh copies per arm for `buster-cc` (`1,440` timed rows) and 24 fresh copies per arm for `buster-opt` (`2,160` timed rows) with zero dropped runs or copies:

#### Combined balanced fresh-output intervals (all blocks pooled and block-stratified)

| Driver | Blocks / Copies | Metric | `copy-gmean` pooled (95% CI) | `copy-gmean` block-stratified (95% CI) | `round-trim` (95% CI) | A/A `ctrl` pooled (95% CI) |
| --- | --- | --- | --- | --- | --- | --- |
| `buster-cc` (`-O0`) | `r1+r2` (`16` copies, `30` rounds) | Wall time | `1.0011 [0.9990, 1.0031]` (`df=27.1`) | `1.0011 [0.9994, 1.0027]` (`df=14.2`) | `1.0010 [1.0005, 1.0015]` | `1.0031 [0.9998, 1.0064]` |
| `buster-cc` (`-O0`) | `r1+r2` (`16` copies, `30` rounds) | Whole-core cycles | `1.0010 [0.9990, 1.0031]` (`df=27.2`) | `1.0010 [0.9994, 1.0027]` (`df=14.0`) | `1.0009 [1.0005, 1.0014]` | `1.0030 [0.9997, 1.0063]` |
| `buster-opt` (`-O2`) | `r1+r2+r3` (`24` copies, `45` rounds) | Wall time | **`1.0074 [1.0055, 1.0094]`** (`df=45.9`) | **`1.0074 [1.0054, 1.0094]`** (`df=35.5`) | **`1.0073 [1.0068, 1.0078]`** | `0.9997 [0.9980, 1.0013]` |
| `buster-opt` (`-O2`) | `r1+r2+r3` (`24` copies, `45` rounds) | Whole-core cycles | **`1.0074 [1.0055, 1.0094]`** (`df=45.9`) | **`1.0074 [1.0054, 1.0095]`** (`df=36.1`) | **`1.0073 [1.0068, 1.0078]`** | `0.9997 [0.9980, 1.0013]` |

#### Individual 8-copy blocks (`--copies 8 --reps 15`, `p0`)

| Driver | Block | Metric | Base mean | Head mean | After-itself ratio | `copy-gmean` (95% CI) | `round-trim` (95% CI) | A/A `ctrl` `copy-gmean` |
| --- | --- | --- | ---: | ---: | ---: | --- | --- | --- |
| `buster-cc` (`-O0`) | `r1` | Wall time | `9.307 ms` | `9.313 ms` | `1.0007` | `1.0007 [0.9995, 1.0019]` | `1.0009 [1.0003, 1.0014]` | `1.0041 [0.9974, 1.0108]` |
| `buster-cc` (`-O0`) | `r1` | Whole-core cycles | `51.617M` | `51.653M` | `1.0007` | `1.0007 [0.9996, 1.0018]` | `1.0008 [1.0003, 1.0014]` | `1.0040 [0.9974, 1.0107]` |
| `buster-cc` (`-O0`) | `r2` | Wall time | `9.338 ms` | `9.352 ms` | `1.0014` | `1.0014 [0.9983, 1.0046]` | `1.0014 [0.9998, 1.0029]` | `1.0021 [0.9993, 1.0050]` |
| `buster-cc` (`-O0`) | `r2` | Whole-core cycles | `51.789M` | `51.861M` | `1.0014` | `1.0014 [0.9982, 1.0045]` | `1.0013 [0.9998, 1.0029]` | `1.0020 [0.9992, 1.0048]` |
| `buster-opt` (`-O2`) | `r1` | Wall time | `37.198 ms` | `37.458 ms` | `1.0070` | `1.0070 [1.0026, 1.0114]` | `1.0064 [1.0059, 1.0069]` | `0.9992 [0.9959, 1.0025]` |
| `buster-opt` (`-O2`) | `r1` | Whole-core cycles | `206.341M` | `207.779M` | `1.0070` | `1.0070 [1.0026, 1.0114]` | `1.0064 [1.0060, 1.0069]` | `0.9992 [0.9959, 1.0026]` |
| `buster-opt` (`-O2`) | `r2` | Wall time | `37.146 ms` | `37.436 ms` | `1.0078` | `1.0078 [1.0047, 1.0109]` | `1.0080 [1.0071, 1.0088]` | `0.9999 [0.9973, 1.0025]` |
| `buster-opt` (`-O2`) | `r2` | Whole-core cycles | `206.021M` | `207.633M` | `1.0078` | `1.0078 [1.0047, 1.0109]` | `1.0080 [1.0071, 1.0088]` | `0.9999 [0.9973, 1.0025]` |
| `buster-opt` (`-O2`) | `r3` | Wall time | `37.226 ms` | `37.504 ms` | `1.0075` | `1.0075 [1.0040, 1.0109]` | `1.0075 [1.0064, 1.0086]` | `0.9999 [0.9966, 1.0032]` |
| `buster-opt` (`-O2`) | `r3` | Whole-core cycles | `206.402M` | `207.949M` | `1.0075` | `1.0075 [1.0040, 1.0111]` | `1.0076 [1.0065, 1.0086]` | `0.9999 [0.9965, 1.0032]` |

## 3. `.eh_frame` size impact on `sqlite3.c` (`.text` byte-identical)

| Driver | Base `.eh_frame` | Head `.eh_frame` | Delta | FDEs | Object size |
| --- | ---: | ---: | ---: | ---: | --- |
| `buster-cc` (`-O0`) | `86,868 B` | `112,588 B` | `+25,720 B` (`+9.88 B/fn`) | `2,602` | `1,601,800 B -> 1,627,520 B` |
| `buster-opt` (`-O2`) | `55,704 B` | `97,620 B` | `+41,916 B` (`+23.98 B/fn`; `2,501` mid-ret transitions) | `1,748` | `1,344,408 B -> 1,386,328 B` |

## 4. `buster-opt -O2` tuning progression (9700X `perf stat` root causes)

1. **v1 (`7dc759d67`, failed 1% gate: `sqlite3` mean `1.0120`, slowest `1.0147`):** setting `label_off != NULL` on every mid-ret function forced `wf_opt_enc_places` to resolve all ~45K basic-block labels (`+2.95M` cycles, `+4.34M` insns, `+30.4K` branch misses).
2. **v2 (`db946361c`, `sqlite3` mean `1.0076`, slowest `1.0124`):** stored `op_idx` directly in `WfOptEmitEh` with an 8-entry inline buffer, resolving only EH ops via `wf_opt_enc_offset`. Remaining overhead traced via `llvm-objdump` to: (a) `__attribute__((cold))` on `.eh_frame` writers emitting >10K `callq memmove`/`memset`/`wf_eh_emit_adv` calls, (b) `wf_ke_note_eh` inlined 7x into `wf_ke_ops`/`wf_opt_emit_func` plus hot-field offset shifts in `WfEmit`/`WfOptEmitOut`.
3. **v3 (`226cc69e9`, `sqlite3` mean `1.0075`, 39/40 cells PASS, `p2112-sqlite3 = 1.0114`):** moved EH fields to struct tails, skipped zeroing `eh_inline`, marked `wf_ke_note_eh` `noinline`, batched `wf_eh_append_events`, added 16-byte SIMD `wf_eh_ret_cfi`/`wf_eh_mid_ret_cfi` templates and branchless `wf_eh_emit_adv`. Remaining `+3.80M` insns / `+1.23M` branches / `+25.9K` bmiss on `p2112-sqlite3` pinned via 9700X `perf stat` to `wf_eh_ev_range_cursor`: `sqlite3.c -O2` has 468 backwards `.text` jumps across its 1,748 symbols, causing 624,744 linear skip steps (~1.25M branches) across the two `.eh_frame` passes.
4. **v4 (`3d3ec76fd`, PASS on both `buster-cc` and `buster-opt`):** replaced `wf_eh_ev_range_cursor` with branchless fixed-trip `cmov` lower-bound `wf_eh_ev_range`, bringing `buster-opt` `sqlite3` mean to `1.0068` (slowest `1.0100`, all 40 cells within 1%) and `buster-cc` `sqlite3` mean to `1.0007` (existing `-0.06%`, fresh `+0.11%` wall time and whole-core cycles).

## Layout

- `cc/`: `buster-cc` (`-O0`) 5-corpus × 8-placement sweep (`manifest`, `report.txt`, `raw/*.raw`)
- `opt/`: `buster-opt` (`-O2`) 5-corpus × 8-placement sweep (`manifest`, `report.txt`, `raw/*.raw`)
- `pair/`: balanced `sqlite3.c` paired wall-time & whole-core-cycle runs, both existing output (`sqlite3_existing.txt`, `sqlite3_cc_existing.raw`, `sqlite3_opt_existing.raw`) and fresh output (`sqlite3_new.txt`, `sqlite3_new_r2.txt`, `sqlite3_opt_new_r3.txt`, `sqlite3_cc_new*.raw`, `sqlite3_opt_new*.raw`)
- `sha256sums.txt`: SHA-256 digests of all files in this record

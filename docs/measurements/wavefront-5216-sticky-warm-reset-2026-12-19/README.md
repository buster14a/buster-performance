# Wavefront `#5216`: Scoped Sticky Warm Reset, Partial-Prefix Admission Gate, and Adaptive Small-Batch Breaker

- **Date:** 2026-12-19
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, SMT off / CPU 2 pinned, under `~/buster-fast-bench/exclusive.sh`)
- **Toolchain:** Clang 23.1.4 (`-O3 -march=znver5 -fno-strict-aliasing -DNDEBUG`, static `buster-wf-cc` via `-Wl,-e,wf_cc_start`)
- **Base SHA:** `1af15fe29ac6700e0c259bf8f577c722ab7f3cbe` (`origin/main`)
- **Head SHA:** `5c90cfc1dd4681eb3950abc5c334860462456095` (`antigravity/wavefront-5216-sticky-warm-reset`)
- **Issue:** `buster14a/buster#5216` (Part of `#4961`)

## Summary of Changes

1. **O(post-preamble dirty) Scoped Sticky Warm Reset (`wf_engine_reset_sticky_cold`):**
   - Defers `wf_engine_reset_warm` across units in pooled batch mode (`deferred_warm_reset = true`) so consecutive units sharing the same preamble entry (`seen_ent == last_pre_ent`) roll back only post-preamble dirty slots and undo logs (`undo_binds`, `undo_syms`, `undo_tags`, `undo_ty_extras`, `undo_asms`, `undo_protos`, `undo_structs`, `undo_fn_sigs`, `undo_undefs`, `post_memb_slots`) instead of zeroing the entire engine and replaying the full snapshot.
   - Splits `wf_note_mac_mut` vs monotonic `wf_note_mac_cache_mut`, preserves `sticky_src_hwm` across `WF_MAC_LAZY` materializations in `[BUSTER_WF_PRE_SRC_BASE..+16 MiB]`, and permits `cond_ran_mask != 0` preambles (e.g. musl `<bits/alltypes.h>`) to stay sticky unless re-run post-preamble.
   - Packs preamble scalars into a single `WF_PRE_K_SCALARS` record (`WfPreScalars`) and copies it directly into `pool->sticky.hwm` during `wf_pre_restore_cold` (zero redundant re-pack).
   - Preserves zero `.text.wf_hot_*` / `.text.wf_warm_be` code growth via `BUSTER_WF_PRESERVE_COLD_OZ` undo helpers (`wf_pre_undo_*_cold`) taking `(eng, id, val)` and checking `old != 0u` before `last_pre_ent` in `wf_set_fn_proto_idx`.
2. **Trivial Partial-Prefix Admission Gate + Small-Batch Adaptive Breaker:**
   - Skips capturing trivial partial prefixes (`BUSTER_WF_PRE_SKIPPED`, e.g. single tiny header like Lua's `#include "lprefix.h"`).
   - Skips capturing on the last unit of a batch (`batch_rem_plus1 == 1u`).
   - Disables further preamble capture/scan on small batches with 16+ consecutive unique preambles, 0 restores, and `<= 24` units remaining (`Lua 33`: eliminates all 3 zero-reuse captures and 268 KB of unused snapshot store).
3. **Batch-Aware THP Policy for `WfPrePool`:**
   - Large batches (`in_count >= 256`, e.g. `musl 1,336`) keep `MADV_HUGEPAGE` on the full `WfPrePool` + store (`0` extra minor faults, `-15.2%` dTLB misses).
   - Small batches (`in_count < 256`, e.g. `Lua 33`, `ctest 220`) mark the first 2 MiB of `WfPrePool` `MADV_NOHUGEPAGE` and allocate `store` lazily (`-9%..-15.5%` kernel cycles from avoiding 2 MiB THP zeroing of unused pool slabs).

## 3-Placement 9700X A/B Wall-Time Results

Measured with `wf_bench --pair --cpu 2 --repeat 2 --reps 25` across 3 code placements (`WF_PAD_BYTES={0, 1040, 2096}`; raw files in `raw/pair_*.raw`).

| Corpus | `pad=0` (base -> head, ratio) | `pad=1040` (base -> head, ratio) | `pad=2096` (base -> head, ratio) | **3-pad median** | After-other median |
|---|---:|---:|---:|---:|---:|
| **`musl 1,336`** | `23.683 -> 23.382 ms` (**`0.9873`**) | `23.798 -> 23.462 ms` (**`0.9859`**) | `23.808 -> 23.562 ms` (**`0.9896`**) | **`0.9873` (`-1.27%`)** | **`0.9884` (`-1.16%`)** |
| **`Lua 33`** | `7.707 -> 7.551 ms` (**`0.9798`**) | `7.685 -> 7.584 ms` (**`0.9868`**) | `7.747 -> 7.561 ms` (**`0.9759`**) | **`0.9798` (`-2.02%`)** | **`0.9928`** (`base --no-preamble-pool`: `0.9687`) |
| **`ctest 220`** | `2.261 -> 2.232 ms` (**`0.9871`**) | `2.248 -> 2.240 ms` (**`0.9962`**) | `2.261 -> 2.234 ms` (**`0.9879`**) | **`0.9879` (`-1.21%`)** | **`0.9879` (`-1.21%`)** |
| **`sqlite3.c`** (1-TU control) | `8.772 -> 8.767 ms` (`0.9994`) | `8.731 -> 8.781 ms` (`1.0057`) | `8.743 -> 8.759 ms` (`1.0018`) | **`1.0018` (`+0.18%`)** | **`1.0016` (`+0.16%`)** |
| **`raddbg_main.c`** (1-TU control) | `31.533 -> 31.577 ms` (`1.0014`) | `31.533 -> 31.587 ms` (`1.0017`) | `31.479 -> 31.593 ms` (`1.0036`) | **`1.0017` (`+0.17%`)** | **`1.0029` (`+0.29%`)** |

## Non-Multiplexed 4-PMC Zen 5 Hardware Counters (`base_p0` vs `head_p0`, CPU 2, 100% running share)

Raw logs: `raw/perf_batch.txt`, `raw/perf_ctest.txt`, `raw/perf_single.txt`.

| Corpus | `cycles:u` | `cycles:k` | `instructions:u` | `L1D misses:u` | `L1I misses:u` | `branches:u` | `branch-misses:u` | `dTLB misses:u` | `minor-faults` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl 1,336`** base | 107,062,430 | 26,966,078 | 291,682,457 | 7,776,777 | 1,277,959 | 44,503,774 | 969,891 | 3,796 | 664 |
| **`musl 1,336`** head | 105,205,899 (**`-1.73%`**) | 26,477,887 (**`-1.81%`**) | 281,505,568 (**`-3.49%`**) | 6,805,704 (**`-12.49%`**) | 1,274,615 (`-0.26%`) | 43,177,619 (**`-2.98%`**) | 994,192 (`+2.51%`) | 3,220 (**`-15.17%`**) | 665 (`+1`) |
| **`Lua 33`** base | 39,220,480 | 3,979,327 | 93,990,660 | 994,575 | — | — | — | — | 467 |
| **`Lua 33`** head | 38,283,344 (**`-2.39%`**) | 3,619,343 (**`-9.05%`**) | 92,933,152 (**`-1.13%`**) | 962,431 (**`-3.23%`**) | — | — | — | — | 473 (`+6`) |
| **`Lua 33`** base `--no-preamble-pool` | 37,874,681 (`-3.43%`) | 3,354,919 (`-15.69%`) | 92,261,365 (`-1.84%`) | 951,352 (`-4.35%`) | — | — | — | — | 449 |
| **`ctest 220`** base | 8,966,314 | 4,179,856 | 21,725,394 | 276,700 | 122,976 | 3,596,529 | 100,036 | 1,076 | 267 |
| **`ctest 220`** head | 8,794,418 (**`-1.92%`**) | 3,530,325 (**`-15.54%`**) | 21,004,468 (**`-3.32%`**) | 228,060 (**`-17.58%`**) | 107,966 (**`-12.21%`**) | 3,492,964 (`-2.88%`) | 100,724 (`+0.69%`) | 1,205 | 297 |
| **`sqlite3.c`** base | 45,097,569 | 3,039,993 | 102,575,341 | 813,787 | 300,498 | 13,865,670 | 654,288 | — | 300 |
| **`sqlite3.c`** head | 44,955,154 (`-0.32%`) | 3,043,360 (`+0.11%`) | 102,632,604 (`+0.06%`) | 814,926 (`+0.14%`) | 285,718 (**`-4.92%`**) | 13,886,854 (`+0.15%`) | 653,967 (`-0.05%`) | — | 300 (`0`) |
| **`raddbg_main.c`** base | 149,263,872 | 21,357,309 | 451,042,561 | 4,335,156 | 978,133 | 62,050,996 | 1,220,411 | — | 1,091 |
| **`raddbg_main.c`** head | 148,954,106 (`-0.21%`) | 21,333,751 (`-0.11%`) | 451,227,535 (`+0.04%`) | 4,338,684 (`+0.08%`) | 946,504 (**`-3.23%`**) | 62,114,356 (`+0.10%`) | 1,225,917 (`+0.45%`) | — | 1,091 (`0`) |

## Preamble Pool Telemetry (`raw/stats_*.txt`)

- **`musl 1,336`:** `restored=1091 sticky=408 captured=204 refused=2 first_sight=530 store=13,732,640 B` (vs base `restored=1092 captured=205 store=14,055,840 B`; `408/467` = `87.4%` consecutive same-preamble runs hit sticky reset; `-323 KB` snapshot store).
- **`Lua 33`:** `restored=0 sticky=0 captured=0 first_sight=16 store=5,008 B` (vs base `restored=23 captured=7 first_sight=32 store=272,832 B`; `-268 KB` store).
- **`ctest 220`:** `restored=57 sticky=45 captured=2 first_sight=9 store=88,464 B` (`45/57` = `78.9%` sticky reset).

## Code-Section Footprint (`raw/sections_*.txt`)

| Section | Base (`1af15fe29`) | Head (`5c90cfc1d`) | Delta |
|---|---:|---:|---:|
| `.text.wf_hot_fe` | `0x515d` (20,829 B) | `0x515d` (20,829 B) | **+0 B** |
| `.text.wf_hot_be` | `0x28da` (10,458 B) | `0x28da` (10,458 B) | **+0 B** |
| `.text.wf_hot_enc` | `0x0db5` (3,509 B) | `0x0db5` (3,509 B) | **+0 B** |
| `.text.wf_warm_be` | `0x45e8` (17,896 B) | `0x45e8` (17,896 B) | **+0 B** |
| `.text.wf_cold` | `0x3535` (13,621 B) | `0x3537` (13,623 B) | +2 B |
| `.text.wf_warm_fe` | `0x39d55` (236,885 B) | `0x39fe5` (237,541 B) | +656 B |
| `.text` | `0x13d2b` (81,195 B) | `0x1401b` (81,947 B) | +752 B |

## Correctness & Gate Verification

- **Exact SHA-256 `.o` parity (`head_p0` vs `base_p0`):** **`1,591 / 1,591`** exact match (`1,336/1,336` musl + `33/33` Lua + `220/220` ctest + `sqlite3.c` + `raddbg_main.c`).
- **`wf_gates` on `benchpress`:** `build, self, tile, ctest, sqlite, lua, musl, rad` — **ALL PASS** (`19.02s`).
- **Static & local verification:** `single_return check` (0 violations), `style check` (0 failures), `clang --analyze` (0 warnings), `check-call-graph` (0 disallowed cycles), `BUSTER_HOST_ARCH=vector` build PASS, `nm -u` glibc allowlist PASS, `tests/wavefront/preamble/check.sh` (incl. `sticky5216` 0/18 diffs and `triv5216` 0/4 diffs) PASS, ASan/UBSan + `BUSTER_WF_CHECK_LABELS=1` PASS, MSan (`track-origins=2`) PASS, TSan PASS.

# `#4273` Link-Foreign Full-Machine-Speed Pass (Waves 1–7)

- **Date:** 2026-12-10
- **Tracking Issue:** [`buster14a/buster#4273`](https://github.com/buster14a/buster/issues/4273)
- **Branch:** `antigravity/4273-full-machine-speed`
- **Baseline `main`:** `31cba965019cff6d0b1d91f69db0e5f58e0f134e`
- **Wave 7B measured commit:** `b5d7a7ea733905afad1e2be35fa88debbc711d53` (7 waves: `b25353317`..`b5d7a7ea7`)
- **Merged PR `HEAD` (verified post-merge):** `a4261022cb2b28fe85f716cfd39c1deb45883cc4` (clean merge with `origin/main` `48d06f329c3f047c94e03bf2214b047576afae15`, including `#4701` `BUSTER_LINK_CLASS_EXCEPT_TABLE` and `#4819` unsigned modulo-$2^{64}$ `ABS64` arithmetic)
- **Host:** AMD Ryzen 7 9700X (`benchpress`, 8 cores / 15 online CPUs `0-9,11-15`), Linux `6.18.50-2-lts` x86-64, transparent huge pages `[always]` (`defrag = [madvise]`), Clang `23.1.1`; all builds, tests, benchmarks, and `perf` runs gated per command via `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.

## Peer Tool Versions (`results/final_peers/versions.txt`)

- `clang version 23.1.1`
- `bald LLD 23.1.1 compatible (bald-1.0.1)` (`/home/david/buster-fast-bench/linkers-claude/bin/bald`)
- `Wild 0.10.0 non-git-build` (`/usr/bin/wild`)
- `mold 3.0.0 (8de38c35a2df16a25f7ff87ac3ad07156a925beb)` (`/usr/bin/mold`)
- `LLD 23.1.1` (`/usr/bin/ld.lld`)

---

## 1. Wave 1–7 Engineering Summary

1. **Wave 1 (`b25353317`) — Write, Chunk Streaming, & Debug Patching:**
   - Added VBMI 1-pass `executable_hash_stream_any`, `executable_hash_fill_bytes`, and `executable_hash_stream_fill` for unpatched chunks and gaps (`executable.c`, `executable_impl.c`).
   - Partitioned giant (`>= 256 MB`) mapped outputs into 2 MB PMD parts, pre-populated only warm mapped pages once per part, and retained mappings cleanly at terminal exit.
   - Staged pure-debug mapped chunks in L2 buffers (`MT`), padded string buckets (`+16 uint32_t`) for unmasked AVX-512 matching, and batched 16-wide filter tests.
2. **Wave 2 (`e83396d07`) — Debug String Merge & Relocation Checks:**
   - Vectorized/batched DWARF string deduplication (`foreign_debug_strings.c`), compact relocation batching/checks (`foreign_debug.c`), and `foreign_link_lanes.c` / `executable_impl.c` hot paths.
3. **Wave 3 (`5516549c8`) — Resolve Hashing, Compact Table Layout, Winner Folding, & Ordering:**
   - Inlined `foreign_entry` / `foreign_group_entry` with `noinline` cold grow paths, compact 16 B `ForeignEntry` head with lazy `ForeignEntryOwner`, and 16 B `ForeignObjectSymtab`.
   - Removed STLF/gathers in `foreign_symbols_vector` (`<= 16 B` inline hash fast path, unmasked stores, excluded count/bitset, 2-lane `link_hash_tail_scalar2`), fused `foreign_win_record` with a prefolded no-groups/no-discards fast path, switched section-name checks to YMM/3-tier `import_same_bytes`, and refined 11-bit vs 8-bit radix ordering in `foreign_order.c`.
4. **Wave 4 (`d6f44bf89`) — Convert Relocations, Fused Checks, Names/Maps, & Unwind Pruning:**
   - Split local/global bounds in `link_check_symbols_and_mark_special` and replaced `vpgatherdd` in `import_fixup_check_for_object` with AVX-512 range filtering + wait-free per-object caching.
   - Replaced microcoded `vpgatherqd` in `import_gather_targets_full/masked` with unbranched scalar `r_info` loads + SLP barriers, fast-pathed `all_kept = 0xff` stores, propagated fused relocation checks through sorted `.rela` sections, added 3-tier map copy (`ForeignUntypedUndefs`), avoided eager 2.8 MB `first_typed` lane allocations, and fused `foreign_unwind_prune` Passes 3/4.
5. **Wave 5 (`306e1ed59`) — Direct Fresh MT Staging, Patch Kernels, & DWARF Vector Checks:**
   - Restricted mapped L2 `stage` buffering in `executable_chunk_mapped` to warm (`non_temporal`) runs so fresh MT (`!non_temporal`) stages, patches, debug-relocates, and hashes directly in destination memory (`-10.66%` vs Wave 4 on `synthcpp_o` fresh MT).
   - Split `executable_patch_pc32` prefetch/tail, separated TLS offset math out of the general loop, run-split sparse non-PC32 fixup runs in `executable_patch_range`, padded string loads to unmasked 64 B reads, and accelerated `foreign_debug_check_vector_range` with `_mm512_alignr_epi64`.
6. **Wave 6 (`14031da6e`) — Anti-SLP `symbols_mode`, Hoisted Prefetches, Interleaved Hashing, & NUL/PC-Reloc Prunes:**
   - Eliminated GVN/SLP `vpgatherqd` in `import_vector_symbols_mode`, skipped trailing NUL scans via `names_nul_free`, tracked `non_pc_relocs` in `foreign_unwind_prune_mode` Pass 2, interleaved VAES-512 hash streams, and doubled branchless DWARF string byte prefetches.
7. **Wave 7B (`b5d7a7ea7`) — Anti-GVN Section Header Batch, Byte-1 Prefilter, & Cold-Only Group/Scan Prefetches:**
   - Added `__asm__("" : "+r"(p))` anti-GVN barrier in `import_section_name_rows_batch`, raised `BUSTER_FOREIGN_NAME_PREFETCH` to 64 sections (`synthcpp_o 1T` branch misses `-14.2%`, IPC `1.83 -> 1.95`), added 1-mask `special_cand` byte-1 prefilter in `import_name_matches`, prefetched `global_cache` columns in `import_vector_groups_cached`, hoisted 3-stage Round >= 1 prefetches (keeping Round 0 L1/L2-hot in `foreign_resolve_records` — confirmed necessary via A/B after rejecting `1T mmap`, Round 0 prefetch, and low-threshold 2048-bucket scatter), added branch-free 1 KB cross-4KB `scan_tile` prefetches (`foreign_debug_strings.c`), and added Pass 1 hints + Pass 2 section-atom prefetches (`foreign_unwind.c`).
8. **Post-Merge Sync (`a4261022c`) — Clean Merge with `origin/main` (`48d06f329`):**
   - Kept 16-wide `outside_mask` batching + `#4819` unsigned modulo-$2^{64}$ `.r_addend` in `executable_dynamic_relocations`, aligned Wave 1/5 `executable_patch_abs64` and `executable_patch_mixed` to unsigned modulo-$2^{64}$ arithmetic, and merged `#4701` (`BUSTER_LINK_CLASS_EXCEPT_TABLE`) cleanly.

---

## 2. Final Peer Matrix (Wave 7B `b5d7a7ea`, `results/final_peers`, `0` failures)

### Warm Output, 1 Lane (`1t`, CPU 2, median ms — `R=21` small, `R=11` large)

| Input | `#4273` open (`fe606dc70`) | `bald` | `wild` | `mold` | `lld` | **`buster` (`b5d7a7ea`)** | vs open | Fastest peer | vs peer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| hello, PIE | 0.680 | 2.335 | 1.641 | 2.762 | 6.380 | **0.592** | 1.15x | `wild` 1.641 | **2.77x** |
| hello, static | 1.790 | 4.976 | 4.414 | 6.387 | 9.911 | **1.488** | 1.20x | `wild` 4.414 | **2.97x** |
| SQLite `-O2` | 1.320 | 3.557 | 3.372 | 4.412 | 8.744 | **1.185** | 1.11x | `wild` 3.372 | **2.85x** |
| SQLite `-O2 -g` | 2.180 | 4.846 | 5.489 | 6.059 | 11.877 | **1.781** | 1.22x | `bald` 4.846 | **2.72x** |
| RAD Debugger `-O0 -g` | 3.130 | 7.465 | 8.994 | 9.696 | 16.684 | **2.558** | 1.22x | `bald` 7.465 | **2.92x** |
| 512 C objects `-O2` | 58.00 | 85.730 | 134.758 | 95.464 | 104.195 | **42.026** | 1.38x | `bald` 85.730 | **2.04x** |
| 512 C objects `-O2 -g` | 90.50 | 124.481 | 239.368 | 147.907 | 167.714 | **66.742** | 1.36x | `bald` 124.481 | **1.87x** |
| buster self static `-g` | 61.50 | 103.143 | 187.612 | 149.207 | 196.896 | **53.170** | 1.16x | `bald` 103.143 | **1.94x** |
| 128 C++ objects `-O2` | 57.90 | 43.824 | 67.198 | 47.415 | 57.499 | **28.751** | 2.01x | `bald` 43.824 | **1.52x** |
| 128 C++ objects `-O2 -g` | 379.0 | 261.272 | 444.851 | 301.600 | 470.019 | **154.197** | 2.46x | `bald` 261.272 | **1.69x** |
| **Geomean (all 10 / large 5)** | | | | | | | **1.38x / 1.61x** | | **2.26x / 1.80x** |

### Warm Output, Default Lanes (`mt`, median ms — `R=21` small, `R=11` large)

| Input | `#4273` open (`fe606dc70`) | `bald` | `wild` | `mold` | `lld` | **`buster` (`b5d7a7ea`)** | vs open | `1t -> mt` | Fastest peer | vs peer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| hello, PIE | 1.170 | 3.043 | 2.499 | 5.084 | 7.827 | **0.920** | 1.27x | 0.64x | `wild` 2.499 | **2.72x** |
| hello, static | 2.370 | 4.524 | 3.645 | 8.660 | 10.290 | **1.812** | 1.31x | 0.82x | `wild` 3.645 | **2.01x** |
| SQLite `-O2` | 2.130 | 3.627 | 3.384 | 7.270 | 9.413 | **1.573** | 1.35x | 0.75x | `wild` 3.384 | **2.15x** |
| SQLite `-O2 -g` | 2.880 | 5.127 | 4.365 | 8.460 | 9.726 | **2.067** | 1.39x | 0.86x | `wild` 4.365 | **2.11x** |
| RAD Debugger `-O0 -g` | 3.840 | 7.637 | 6.362 | 10.618 | 12.339 | **2.130** | 1.80x | 1.20x | `wild` 6.362 | **2.99x** |
| 512 C objects `-O2` | 30.20 | 27.433 | 25.703 | 37.870 | 60.141 | **15.941** | 1.89x | 2.64x | `wild` 25.703 | **1.61x** |
| 512 C objects `-O2 -g` | 56.30 | 40.629 | 43.715 | 49.307 | 78.276 | **23.355** | 2.41x | 2.86x | `bald` 40.629 | **1.74x** |
| buster self static `-g` | 49.30 | 51.285 | 55.475 | 77.685 | 92.693 | **21.895** | 2.25x | 2.43x | `bald` 51.285 | **2.34x** |
| 128 C++ objects `-O2` | 33.90 | 13.754 | 14.915 | 22.292 | 37.707 | **9.280** | 3.65x | 3.10x | `bald` 13.754 | **1.48x** |
| 128 C++ objects `-O2 -g` | 215.0 | 101.897 | 89.917 | 91.980 | 169.728 | **51.123** | 4.21x | 3.02x | `wild` 89.917 | **1.76x** |
| **Geomean (all 10 / large 5)** | | | | | | | **1.97x / 2.75x** | | | **2.04x / 1.76x** |

### Fresh Output, Default Lanes (`mt-fresh`, 7 rounds each, delete output every round, median ms)

| Input | `bald` | `wild` | `mold` | `lld` | **`buster` (`b5d7a7ea`)** | Fastest peer | vs peer |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| 512 C objects `-O2` | 27.26 | 26.29 | 38.16 | 58.94 | **15.39** | `wild` 26.29 | **1.71x** |
| 512 C objects `-O2 -g` | 40.45 | 45.87 | 50.83 | 76.56 | **25.99** | `bald` 40.45 | **1.56x** |
| buster self static `-g` | 51.84 | 58.06 | 77.96 | 93.18 | **24.70** | `bald` 51.84 | **2.10x** |
| 128 C++ objects `-O2` | 13.80 | 14.57 | 22.67 | 37.74 | **8.86** | `bald` 13.80 | **1.56x** |
| 128 C++ objects `-O2 -g` | 101.90 | 89.52 | 92.99 | 166.95 | **58.62** | `wild` 89.52 | **1.53x** |
| **Geomean (large 5)** | | | | | | | **1.68x** |

---

## 3. Interleaved A/B vs Baseline `main` (`31cba9650`, `results/wave7b` + `wave7b_confirm`)

| Input | `1t` base -> cur (`R`) | `1t` ratio (`confirm`) | `mt` base -> cur (`R`) | `mt` ratio (`confirm`) | `mt-fresh` base -> cur (`R`) | `mt-fresh` ratio (`confirm`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 355.8 -> 407.2 us (`31`) | `1.1445x` (`R=51: 399.0 -> 403.9 us, 1.0123x`) | 832.4 -> 849.6 us (`31`) | `1.0207x` | | |
| hello, static | 1292.7 -> 1330.8 us (`31`) | `1.0295x` | 1852.4 -> 1897.9 us (`31`) | `1.0246x` | | |
| SQLite `-O2` | 914.8 -> 915.3 us (`31`) | `1.0005x` | 1312.9 -> 1326.7 us (`31`) | `1.0105x` | | |
| SQLite `-O2 -g` | 1211.7 -> 1172.0 us (`31`) | `0.9672x` | 1322.8 -> 1228.1 us (`31`) | `0.9284x` | | |
| RAD Debugger `-O0 -g` | 1904.4 -> 1920.2 us (`31`) | `1.0083x` (`R=51: 2046.6 -> 1879.4 us, 0.9183x`) | 1941.3 -> 1883.3 us (`31`) | `0.9701x` | | |
| 512 C objects `-O2` | 48587.5 -> 41844.3 us (`15`) | **`0.8612x`** (`1.161x`) | 16925.8 -> 15749.7 us (`15`) | `0.9305x` (`R=31: 16499.7 -> 15697.3 us, 0.9514x`) | 17381.9 -> 16178.4 us (`11`) | **`0.9308x`** (`1.074x`) |
| 512 C objects `-O2 -g` | 77233.2 -> 68149.1 us (`15`) | **`0.8824x`** (`1.133x`) | 26530.7 -> 25014.0 us (`15`) | `0.9428x` (`R=31: 26594.8 -> 24318.9 us, 0.9144x`) | 28940.1 -> 26451.4 us (`11`) | **`0.9140x`** (`1.094x`) |
| buster self static `-g` | 60300.8 -> 55242.4 us (`15`) | **`0.9161x`** (`1.092x`) | 23451.4 -> 21885.3 us (`15`) | **`0.9332x`** (`1.072x`) | 26328.9 -> 25298.4 us (`11`) | `0.9609x` (`R=21: 26959.2 -> 24943.3 us, 0.9252x`) |
| 128 C++ objects `-O2` | 32414.2 -> 28448.9 us (`15`) | **`0.8777x`** (`1.139x`) | 10315.1 -> 9515.8 us (`15`) | **`0.9225x`** (`1.084x`) | 10551.8 -> 9609.6 us (`11`) | `0.9107x` (`R=21: 10644.4 -> 9628.0 us, 0.9045x`) |
| 128 C++ objects `-O2 -g` | 180288.4 -> 167247.7 us (`15`) | **`0.9277x`** (`1.078x`) | 57856.7 -> 51208.2 us (`15`) | **`0.8851x`** (`1.130x`) | 67057.3 -> 57750.3 us (`11`) | **`0.8612x`** (`1.161x`) |
| **Geomean (all 10 / large 5)** | | **`0.9581x` / `0.8927x`** | | **`0.9558x` / `0.9226x`** | | **— / `0.9149x`** |

Post-merge sanity warm A/B on `a4261022c` (`results/final_peers/postmerge_ab`, `R=7` vs `31cba9650`, 0 failures):
- `synth_o 1t`: `48,753.6 -> 41,801.5 us` (`0.8574x`) | `mt`: `16,715.5 -> 15,595.9 us` (`0.9330x`)
- `synthcpp_g 1t`: `179,894.5 -> 167,831.9 us` (`0.9330x`) | `mt`: `57,801.6 -> 51,729.7 us` (`0.8950x`)

---

## 4. Committed Wave-by-Wave Progression (`cur / base` Ratio & `cur` ms)

`wave1`–`wave4`, `wave5c` (committed Wave 5; `wave5` and `wave5b` in `results/` are pre-commit diagnostic probes), `wave6`, and `wave7b` (committed Wave 7):

| Wave | `synth_o` `1t` / `mt` | `synth_g` `1t` / `mt` | `buster_self` `1t` / `mt` | `synthcpp_o` `1t` / `mt` | `synthcpp_g` `1t` / `mt` |
| --- | --- | --- | --- | --- | --- |
| `wave1` | 0.9973 (48.23) / 0.9648 (16.14) | 0.9814 (74.89) / 0.9631 (26.00) | 0.9509 (57.02) / 0.9770 (23.12) | 0.9929 (32.35) / 0.9722 (10.35) | 0.9707 (174.89) / 0.9484 (55.07) |
| `wave2` | 0.9984 (48.60) / 0.9668 (16.32) | 0.9659 (74.56) / 0.9029 (25.71) | 0.9411 (56.95) / 0.9540 (23.11) | 0.9966 (32.48) / 0.8483 (10.29) | 0.9661 (174.00) / 0.9100 (52.65) |
| `wave3` | 0.8831 (43.09) / 0.9480 (16.22) | 0.9048 (69.88) / 0.9283 (24.96) | 0.9426 (56.93) / 0.9527 (22.82) | 0.8889 (28.88) / 0.9929 (9.67) | 0.9467 (170.37) / 0.8930 (51.63) |
| `wave4` | 0.8838 (43.13) / 1.0868 (17.95) | 0.9020 (69.72) / 0.9148 (24.39) | 0.9210 (55.63) / 0.9372 (22.37) | 0.8768 (28.60) / 0.9392 (9.73) | 0.9464 (170.54) / 0.9016 (52.25) |
| `wave5c` | 0.8846 (42.75) / 0.9424 (16.06) | 0.8990 (68.70) / 0.9420 (25.03) | 0.9232 (54.96) / 0.9533 (22.52) | 0.8727 (28.22) / 0.9452 (10.01) | 0.9462 (170.71) / 0.8824 (51.74) |
| `wave6` | 0.8579 (41.82) / 0.9021 (15.49) | 0.8846 (68.42) / 0.8972 (24.64) | 0.9168 (55.26) / 0.9319 (22.13) | 0.8695 (28.23) / 0.9604 (9.81) | 0.9370 (168.84) / 0.8925 (51.74) |
| `wave7b` | 0.8612 (41.84) / 0.9305 (15.75) | 0.8824 (68.15) / 0.9428 (25.01) | 0.9161 (55.24) / 0.9332 (21.89) | 0.8777 (28.45) / 0.9225 (9.52) | 0.9277 (167.25) / 0.8851 (51.21) |

*(In `wave7b_confirm`, `synth_o mt` R=31 confirmed `16.500 -> 15.697 ms` (`0.9514x`) and `synth_g mt` R=31 confirmed `26.595 -> 24.319 ms` (`0.9144x`).)*

---

## 5. Stage Timers (`results/wave7b/time_*.txt`) & Hardware Counters (`results/wave7b_perf/*.stat`)

Note: `--time` captures a single standalone invocation rather than interleaved multi-round `linkbench` medians, so single-run kernel variance affects short `mt` runs (e.g., `synth_g cur_ld` `time_warm_mt.txt` recorded a `4.013 ms` vs `0.817 ms` `convert.sections` outlier, whereas R=31 `linkbench` dropped `26.595 -> 24.319 ms`).

| Workload (`--time` warm) | Mode | total (`base` -> `cur` ms) | `resolve` (`base` -> `cur`) | `convert` (`base` -> `cur`) | `write` (`base` -> `cur`) |
| --- | --- | ---: | ---: | ---: | ---: |
| `synth_o` | `1t` | 47.99 -> **42.52** | 25.13 -> **21.26** | 11.18 -> **10.61** | 11.58 -> **10.56** |
| `synth_o` | `mt` | 13.95 -> 15.34 | 6.10 -> 7.26 | 3.33 -> 3.39 | 3.90 -> **3.79** |
| `synth_g` | `1t` | 75.17 -> **67.59** | 25.96 -> **22.14** | 22.71 -> **21.08** | 26.39 -> **24.26** |
| `synth_g` | `mt` | 26.43 -> 27.91 | 7.76 -> **7.58** | 8.35 -> 10.65 | 9.82 -> **9.09** |
| `buster_self` | `1t` | 59.50 -> **53.02** | 2.21 -> 2.33 | 20.36 -> **17.13** (`check`: `1.63 -> 0.00`) | 36.88 -> **33.52** |
| `buster_self` | `mt` | 23.21 -> 25.33 | 1.39 -> 1.41 | 8.11 -> 11.38 (`check`: `0.41 -> 0.00`) | 13.56 -> **12.43** |
| `synthcpp_o` | `1t` | 32.61 -> **28.23** | 20.59 -> **16.92** | 7.65 -> **7.16** | 4.33 -> **4.11** |
| `synthcpp_o` | `mt` | 10.08 -> **8.88** | 5.60 -> **5.02** | 2.62 -> **2.26** | 1.67 -> **1.41** |
| `synthcpp_g` | `1t` | 179.47 -> **168.21** | 32.28 -> **30.60** | 68.54 -> **63.90** (`debug`: `60.69 -> 56.55`) | 78.60 -> **73.67** |
| `synthcpp_g` | `mt` | 60.55 -> **50.52** | 5.04 -> 5.22 | 27.01 -> **19.47** (`debug`: `24.09 -> 16.98`) | 28.39 -> **25.72** |

`perf stat` batch totals (`results/wave7b_perf/*.stat`, `results/wave4_perf/run_loop.py` over `N` links):

| Profile (`N` links) | Wall (s) | Task-clock (ms) | CPUs | Cycles | Instructions | IPC | Branch miss% | L1d misses | dTLB misses | Page faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `synth_o 1t` (`15`) | 0.765 | 740.1 | 0.97 | 4.02G | 6.99G | 1.74 | 1.24% (11.42M) | 223.1M | 1.33M | 54.0k |
| `synth_o mt` (`30`) | 0.522 | 3672.1 | 7.03 | 17.17G | 16.88G | 0.98 | 1.19% (28.14M) | 452.1M | 8.64M | 856.1k |
| `buster_self 1t` (`15`) | 1.002 | 939.3 | 0.94 | 5.15G | 6.92G | 1.34 | 1.10% (10.44M) | 272.6M | 2.21M | 102.7k |
| `buster_self mt` (`30`) | 0.763 | 5593.4 | 7.33 | 24.93G | 16.87G | 0.68 | 1.28% (33.79M) | 451.2M | 10.54M | 713.0k |
| `synthcpp_o 1t` (`25`) | 0.829 | 793.2 | 0.96 | 4.22G | 8.22G | 1.95 | 1.43% (17.50M) | 163.8M | 3.07M | 75.7k |
| `synthcpp_o mt` (`50`) | 0.543 | 3791.0 | 6.98 | 16.33G | 17.84G | 1.09 | 1.42% (42.05M) | 320.9M | 11.77M | 775.3k |
| `synthcpp_g 1t` (`8`) | 1.729 | 1598.4 | 0.92 | 8.81G | 14.95G | 1.70 | 1.28% (26.35M) | 444.6M | 5.16M | 179.7k |
| `synthcpp_g mt` (`15`) | 0.910 | 7014.8 | 7.71 | 35.44G | 30.92G | 0.87 | 1.29% (57.06M) | 649.4M | 22.43M | 890.6k |

---

## 6. Correctness & Verification Receipts (Post-Merge `a4261022c`)

- **40/40 byte-for-byte SHA-256 identity (`results/final_peers/verify40_postmerge.txt`):** `IDENTITY_PASS (40/40)` across `{compiler, buster-ld} x {1t, mt} x {10 workloads}` plus `FALLBACK_PASS 81eb12a323cbd454c01d60b4bd085a7863b7ff9489b41ac742c2e4bfcebd9476`.
- **`-Wall -Werror` self syntax check:** `./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c` -> exit 0.
- **Call-graph & split-variable audit:** `./build.sh check-call-graph --config Release` -> `49 translation units, 59484 functions, 393136 calls between them, 0 cycles, 9 allowed, 0 split variables`; `./build/compiler test-call-graph` -> `38 cases, 0 failed`.
- **Linker & object suites (`0` failed/failures across every check):**
  - `test-link`: `round trips: 14407`, `hashes: 2762`, `kinds: 1534`, `programs: 81`
  - `test-import`: `objects changed at random: 40003`, `archives: 41378`, `shared libraries: 20055`, `page edges: 68935`, `runtime: 361`, `static runtime: 2658`, `static PIE runtime: 2659`, `shared runtime: 323`
  - `test-executable`: `chunk hash: 46117`, `programs: 396`, `unwind scanner: 18736`, `unwind sort: 3100`, `patch kernel: 3205`, `regular symbol output: 2441`
  - `test-foreign`: `programs: 12983`, `foreign gc marking: 36567`, `string merging: 30378`, `foreign command driver: 10523`, `foreign DWARF: 6577` (all suites 0 failures)
  - `test-foreign-corpus`: `364 checks, 0 failures`
- **Daemon incremental client (`buster-ldc`):** `buster-ldc` binary hash (`f5d35dac4ccaf7148a729a0da920140a4ffc74ad8f972f39de4ab99b3ae661fc`) is unchanged vs `#4610`/`31cba9650`, `FALLBACK_PASS` verified above, and full daemon incremental benchmarks live in `docs/measurements/link-foreign-4610-2026-12-10/`.

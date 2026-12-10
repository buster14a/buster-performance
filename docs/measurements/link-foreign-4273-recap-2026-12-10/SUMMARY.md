# `#4273` Post-Merge Consolidated Measurement Recap (`#4608` + `#4609` + `#4610`)

- **Date:** 2026-12-10
- **Tracking Issue:** [`buster14a/buster#4273`](https://github.com/buster14a/buster/issues/4273)
- **Merged PRs:** [`#4608`](https://github.com/buster14a/buster/issues/4608) (8-lane cold scaling & THP/kernel contention), [`#4609`](https://github.com/buster14a/buster/issues/4609) (direct materialization, string dedup & pass fusion), [`#4610`](https://github.com/buster14a/buster/issues/4610) / PR `#4821` (`buster-ld` daemon incremental patching)
- **Measured `main` revision:** `b2913887e8b44554db09c997cad3c0a27caf1c95` (zero linker source changes after PR `#4821` merge `f24a58f38`)
- **Host:** Ryzen 7 9700X (`benchpress`, 8 cores / 15 online CPUs, 64 GiB RAM), Linux `6.18.50-2-lts` x86-64, transparent huge pages `[always]` (`defrag = [madvise]`), built with CI-pinned Clang `23.1.4`; all benchmarks gated per individual hold via `~/buster-fast-bench/exclusive.sh` with `sleep 1` between holds.

## Peer Tool Versions & Binary SHA-256 Receipts

```text
MAIN_SHA=b2913887e8b44554db09c997cad3c0a27caf1c95
clang version 23.1.1
Wild 0.10.0 non-git-build (compatible with GNU linkers)
mold 3.0.0 (8de38c35a2df16a25f7ff87ac3ad07156a925beb; compatible with GNU ld)
LLD 23.1.1 (compatible with GNU linkers)
bald LLD 23.1.1 compatible (bald-1.0.1) (compatible with GNU linkers)

805ac97f9415dead745447fb882784737b110836a4af9a7207e5b81fb4c620d4  bin/buster-ld
f5d35dac4ccaf7148a729a0da920140a4ffc74ad8f972f39de4ab99b3ae661fc  bin/buster-ldc
f239ae0e95a366a77f21ae44dab6cefc11a17d577965a93d5a75c033d255cdbf  /home/david/buster-fast-bench/linkers-claude/bin/bald
8446253a800c27c5312e85fc95288ddc1b965a7f2f6b5805255eb8323daf9c51  /usr/bin/wild
7b513f326f7b34cb9cb0e2b5e10d31a1fc99a47fff94e1f0e3ec3bc7db97f777  /usr/bin/mold
57b6c64db534793f05918a6e935c900e9938bd64d0ac95933285930b568387ea  /usr/bin/ld.lld
```

## 1. Warm-Output Peer Matrix (`linkbench`, median ms) & Progress vs `#4273` Opening (`fe606dc70`)

### One lane, CPU 2 (`1t`)

| Input | `#4273` open (`fe606dc70`) | `bald` | `wild` | `mold` | `lld` | **`buster` (`b2913887e`)** | vs open (`x`) | Fastest peer | vs peer (`x`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| hello, PIE | 0.680 | 2.195 | 1.664 | 2.665 | 6.296 | **0.557** | 1.22x | `wild` 1.664 | **2.99x** |
| hello, static | 1.790 | 4.860 | 4.420 | 6.386 | 9.936 | **1.542** | 1.16x | `wild` 4.420 | **2.87x** |
| SQLite `-O2` | 1.320 | 3.669 | 3.453 | 4.487 | 9.212 | **1.207** | 1.09x | `wild` 3.453 | **2.86x** |
| SQLite `-O2 -g` | 2.180 | 5.448 | 5.833 | 6.437 | 12.03 | **1.901** | 1.15x | `bald` 5.448 | **2.87x** |
| RAD Debugger unit, `-O0 -g` | 3.130 | 8.053 | 9.540 | 9.790 | 16.67 | **2.666** | 1.17x | `bald` 8.053 | **3.02x** |
| 512 C objects `-O2` | 58.00 | 86.81 | 134.0 | 95.27 | 102.0 | **48.64** | 1.19x | `bald` 86.81 | **1.78x** |
| 512 C objects `-O2 -g` | 90.50 | 122.8 | 233.3 | 143.2 | 162.7 | **73.14** | 1.24x | `bald` 122.8 | **1.68x** |
| buster's 45 objects, static `-g` | 61.50 | 100.3 | 181.0 | 137.7 | 182.0 | **52.05** | 1.18x | `bald` 100.3 | **1.93x** |
| 128 C++ objects `-O2` | 57.90 | 41.96 | 65.99 | 46.61 | 56.90 | **32.47** | 1.78x | `bald` 41.96 | **1.29x** |
| 128 C++ objects `-O2 -g` | 379.0 | 243.9 | 413.2 | 273.2 | 417.8 | **152.9** | 2.48x | `bald` 243.9 | **1.60x** |
| **Geomean (all 10)** | | | | | | | **1.32x** | | **2.19x** |

### Default lanes (`mt`)

| Input | `#4273` open (`fe606dc70`) | `bald` | `wild` | `mold` | `lld` | **`buster` (`b2913887e`)** | vs open (`x`) | `1t -> mt` scale | Fastest peer | vs peer (`x`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| hello, PIE | 1.170 | 3.153 | 2.701 | 5.204 | 7.928 | **0.951** | 1.23x | 0.59x | `wild` 2.701 | **2.84x** |
| hello, static | 2.370 | 4.893 | 3.932 | 8.528 | 10.29 | **1.715** | 1.38x | 0.90x | `wild` 3.932 | **2.29x** |
| SQLite `-O2` | 2.130 | 4.114 | 3.664 | 7.386 | 9.218 | **1.748** | 1.22x | 0.69x | `wild` 3.664 | **2.10x** |
| SQLite `-O2 -g` | 2.880 | 4.645 | 4.600 | 8.372 | 9.716 | **1.979** | 1.46x | 0.96x | `wild` 4.600 | **2.32x** |
| RAD Debugger unit, `-O0 -g` | 3.840 | 7.278 | 6.719 | 10.78 | 12.49 | **2.479** | 1.55x | 1.08x | `wild` 6.719 | **2.71x** |
| 512 C objects `-O2` | 30.20 | 27.75 | 25.60 | 37.78 | 59.07 | **16.05** | 1.88x | 3.03x | `wild` 25.60 | **1.60x** |
| 512 C objects `-O2 -g` | 56.30 | 39.45 | 42.99 | 50.30 | 76.18 | **26.09** | 2.16x | 2.80x | `bald` 39.45 | **1.51x** |
| buster's 45 objects, static `-g` | 49.30 | 48.65 | 55.22 | 76.77 | 85.63 | **23.23** | 2.12x | 2.24x | `bald` 48.65 | **2.09x** |
| 128 C++ objects `-O2` | 33.90 | 13.80 | 14.30 | 23.01 | 38.23 | **10.45** | 3.25x | 3.11x | `bald` 13.80 | **1.32x** |
| 128 C++ objects `-O2 -g` | 215.0 | 102.3 | 82.47 | 91.48 | 158.0 | **54.34** | 3.96x | 2.81x | `wild` 82.47 | **1.52x** |
| **Geomean (all 10)** | | | | | | | **1.87x** | | | **1.97x** |

## 2. Fresh Output (`mt-fresh`, delete output every round) & Output ELF Sizes

| Input | `bald` | `wild` | `mold` | `lld` | **`buster` `mt-fresh` (ms)** | Fastest peer | vs peer (`x`) |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| 512 C objects `-O2` | 26.96 | 25.90 | 38.00 | 59.64 | **15.36** | `wild` 25.90 | **1.69x** |
| 512 C objects `-O2 -g` | 40.52 | 45.53 | 50.39 | 76.22 | **27.47** | `bald` 40.52 | **1.47x** |
| buster's 45 objects, static `-g` | 51.85 | 57.17 | 76.40 | 90.52 | **26.23** | `bald` 51.85 | **1.98x** |
| 128 C++ objects `-O2` | 13.73 | 14.68 | 22.75 | 38.24 | **10.25** | `bald` 13.73 | **1.34x** |
| 128 C++ objects `-O2 -g` | 98.12 | 86.16 | 92.25 | 156.3 | **63.52** | `wild` 86.16 | **1.36x** |
| **Geomean (5 large)** | | | | | | | **1.55x** |

### Output ELF Sizes (`bytes`, `results/sizes.tsv`)

| Input | `buster` | `lld` | `bald` | `wild` | `mold` | `buster` vs `lld` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| hello, PIE | 17,576 | 5,992 | 19,888 | 6,447 | 8,104 | +193.324% |
| hello, static | 826,232 | 860,280 | 855,264 | 814,972 | 857,864 | -3.958% |
| SQLite `-O2` | 1,572,024 | 1,558,208 | 1,570,952 | 1,557,255 | 1,564,512 | +0.887% |
| SQLite `-O2 -g` | 5,107,208 | 5,093,392 | 5,106,136 | 5,092,439 | 5,099,920 | +0.271% |
| RAD Debugger unit, `-O0 -g` | 8,175,080 | 8,163,528 | 8,170,384 | 8,157,809 | 8,175,120 | +0.142% |
| 512 C objects `-O2` | 42,271,472 | 42,251,688 | 42,260,992 | 42,264,402 | 42,531,560 | +0.047% |
| 512 C objects `-O2 -g` | 120,673,072 | 120,653,288 | 120,662,584 | 120,665,994 | 120,933,376 | +0.016% |
| buster's 45 objects, static `-g` | 201,040,816 | 199,965,896 | 199,906,136 | 199,628,538 | 199,523,696 | +0.538% |
| 128 C++ objects `-O2` | 16,011,352 | 15,951,448 | 15,957,640 | 15,958,638 | 15,955,344 | +0.376% |
| 128 C++ objects `-O2 -g` | 461,456,512 | 461,396,608 | 461,402,800 | 461,403,798 | 461,400,720 | +0.013% |

## 3. Incremental Daemon (`buster-ldc`) vs Pre-`#4610` `main` & `bald --incremental`

Note: `hello_*`, `sqlite_*`, `raddbg`, `synth_o`, `synth_g`, and `synthcpp_{o,g}` `bald_inc` were captured freshly at `b2913887e` (`results/daemon/`). Because background `systemd-coredump`/`kcryptd` contention disturbed the initial batch on `buster_self`, `synthcpp_o`, and `synthcpp_g`, their `buster-ldc` metrics come from the clean uncontended re-run at `b2913887e` (`results/daemon-clean-tail/`, `loadavg 1.46`), while `buster_self` `bald-1.0.1` pairs with the clean uncontended baseline from `link-foreign-wave6-4273-2026-12-08/results/wave6-daemon`.

### Default lanes (`mt`)

| Input | `warm0` | `touch1` | `exact` | `grow` | vs pre-`#4610` (`t1` / `ex` / `gr`) | `bald` exact | `bald` grow | vs `bald` (`ex` / `gr`) |
| --- | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.049 | 0.050 | 0.056 | 0.055 | 0.98x / 1.03x / 1.61x | 3.347 | 2.065 | **60.2x / 37.4x** |
| hello, static | 0.050 | 0.052 | 0.064 | 0.067 | 0.86x / 1.01x / 1.10x | 3.611 | 2.163 | **56.4x / 32.5x** |
| SQLite `-O2` | 0.051 | 0.058 | 0.089 | 0.090 | 1.23x / 1.73x / 1.70x | 3.800 | 3.997 | **42.6x / 44.3x** |
| SQLite `-O2 -g` | 0.050 | 0.059 | 0.091 | 0.125 | 1.60x / 2.40x / 2.14x | 3.798 | 28.77 | **41.9x / 230.6x** |
| RAD Debugger unit, `-O0 -g` | 0.052 | 0.112 | 0.589 | 0.652 | 4.77x / 3.75x / 2.89x | 6.238 | 35.32 | **10.6x / 54.2x** |
| 512 C objects `-O2` | 0.156 | 0.164 | 0.189 | 0.188 | 1.10x / 2.56x / 2.63x | 3.335 | 13.43 | **17.7x / 71.5x** |
| 512 C objects `-O2 -g` | 0.161 | 0.157 | 0.184 | 0.192 | 1.14x / 3.25x / 2.95x | 3.244 | 13.94 | **17.6x / 72.7x** |
| buster's 45 objects, static `-g` | 0.072 | 0.154 | 0.550 | 0.685 | 7.87x / 5.20x / 4.03x | 8.822 | 85.02 | **16.0x / 124.1x** |
| 128 C++ objects `-O2` | 0.080 | 0.093 | 0.136 | 0.165 | 1.25x / 1.87x / 1.60x | 6.102 | 14.39 | **44.8x / 87.3x** |
| 128 C++ objects `-O2 -g` | 0.086 | 0.125 | 0.228 | 0.402 | 3.06x / 4.20x / 2.79x | 7.225 | 17.54 | **31.6x / 43.7x** |
| **Geomean vs `bald --incremental`** | | | | | | | | **29.2x / 66.4x** |

### One lane, CPU 2 (`1t`)

| Input | `warm0` | `touch1` | `exact` | `grow` | vs pre-`#4610` (`t1` / `ex` / `gr`) | `bald` exact | `bald` grow | vs `bald` (`ex` / `gr`) |
| --- | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.067 | 0.069 | 0.081 | 0.081 | 1.00x / 1.25x / 1.03x | 1.181 | 1.719 | **14.6x / 21.3x** |
| hello, static | 0.063 | 0.064 | 0.085 | 0.097 | 0.98x / 1.03x / 1.01x | 1.071 | 1.953 | **12.6x / 20.2x** |
| SQLite `-O2` | 0.069 | 0.094 | 0.124 | 0.126 | 0.98x / 1.43x / 1.36x | 1.255 | 3.653 | **10.1x / 29.0x** |
| SQLite `-O2 -g` | 0.079 | 0.103 | 0.143 | 0.154 | 1.12x / 1.47x / 1.45x | 1.368 | 6.280 | **9.6x / 40.7x** |
| RAD Debugger unit, `-O0 -g` | 0.079 | 0.357 | 1.242 | 1.218 | 1.49x / 1.77x / 1.61x | 3.502 | 11.40 | **2.8x / 9.4x** |
| 512 C objects `-O2` | 0.301 | 0.316 | 0.341 | 0.352 | 1.05x / 1.81x / 1.73x | 3.462 | 38.80 | **10.2x / 110.2x** |
| 512 C objects `-O2 -g` | 0.302 | 0.320 | 0.365 | 0.356 | 1.06x / 1.93x / 1.98x | 1.925 | 41.44 | **5.3x / 116.3x** |
| buster's 45 objects, static `-g` | 0.107 | 0.554 | 1.281 | 1.336 | 1.97x / 2.28x / 2.06x | 7.414 | 157.5 | **5.8x / 117.9x** |
| 128 C++ objects `-O2` | 0.130 | 0.170 | 0.219 | 0.242 | 1.00x / 1.43x / 1.37x | 1.603 | 10.46 | **7.3x / 43.3x** |
| 128 C++ objects `-O2 -g` | 0.126 | 0.328 | 0.846 | 0.915 | 1.18x / 1.44x / 1.31x | 4.146 | 15.52 | **4.9x / 17.0x** |
| **Geomean vs `bald --incremental`** | | | | | | | | **7.5x / 37.3x** |

## 4. Machine-Ceiling Analysis & Remaining `#4273` Gaps

# `#4273` Machine-Ceiling Profile on Ryzen 7 9700X

## Hardware Utilization, Throughput & Counters (`buster-ld` warm output)

| Workload | Mode | Input objs (MB) | Input+libs (MB) | Output (MB) | Warm wall (ms) | Effective I/O (GB/s) | CPUs utilized | Scaling vs 1t | IPC | Kernel sys% | RSS (MB) | Page faults | Branch miss% |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `synth_o` | `1t` | 86.7 | 90.0 | 42.3 | 50.56 | 2.55 | 0.98 | 1.00x | 1.65 | 19.8% | 211.1 | 3083 | 1.22% |
| `synth_o` | `mt` | 86.7 | 90.0 | 42.3 | 17.42 | 7.40 | 7.25 | 2.90x | 1.02 | 24.2% | 219.8 | 26187 | 1.10% |
| `synth_g` | `1t` | 201.1 | 204.4 | 120.7 | 78.69 | 4.09 | 0.97 | 1.00x | 1.60 | 25.0% | 332.6 | 5091 | 1.34% |
| `synth_g` | `mt` | 201.1 | 204.4 | 120.7 | 26.53 | 12.13 | 7.48 | 2.97x | 0.91 | 23.5% | 421.4 | 32608 | 1.31% |
| `buster_self` | `1t` | 272.3 | 275.7 | 201.0 | 62.26 | 7.60 | 0.95 | 1.00x | 1.36 | 44.4% | 327.8 | 5946 | 1.51% |
| `buster_self` | `mt` | 272.3 | 275.7 | 201.0 | 24.84 | 19.05 | 7.58 | 2.51x | 0.76 | 28.6% | 518.9 | 19994 | 1.32% |
| `synthcpp_o` | `1t` | 128.5 | 134.7 | 16.0 | 34.35 | 4.21 | 0.97 | 1.00x | 1.65 | 19.9% | 168.8 | 2743 | 1.00% |
| `synthcpp_o` | `mt` | 128.5 | 134.7 | 16.0 | 10.54 | 13.72 | 7.09 | 3.26x | 1.03 | 20.8% | 167.0 | 15033 | 1.10% |
| `synthcpp_g` | `1t` | 1040.0 | 1046.2 | 461.5 | 186.53 | 8.05 | 0.93 | 1.00x | 1.56 | 35.3% | 1101.0 | 17808 | 1.57% |
| `synthcpp_g` | `mt` | 1040.0 | 1046.2 | 461.5 | 60.55 | 24.80 | 7.61 | 3.08x | 0.88 | 25.5% | 1528.4 | 46135 | 1.48% |

## Stage Breakdown (`buster-ld --time`, median of 5 warm runs, ms)

| Workload | Mode | total | resolve (hdrs / syms) | convert (relocs / debug) | write (chunks) |
| --- | --- | ---: | --- | --- | --- |
| `synth_o` | `1t` | 48.39 | 25.68 (0.67 / 5.61) | 11.06 (7.38 / 0.07) | 11.51 (6.10) |
| `synth_o` | `mt` | 15.70 | 7.33 (0.14 / 1.48) | 3.60 (1.79 / 0.01) | 4.26 (2.78) |
| `synth_g` | `1t` | 76.21 | 27.86 (0.95 / 6.58) | 22.93 (8.77 / 10.35) | 25.61 (20.41) |
| `synth_g` | `mt` | 26.56 | 7.79 (0.16 / 1.51) | 8.44 (1.93 / 4.63) | 9.91 (8.05) |
| `buster_self` | `1t` | 59.61 | 2.37 (0.96 / 0.39) | 19.85 (5.66 / 7.52) | 36.12 (32.36) |
| `buster_self` | `mt` | 23.29 | 1.21 (0.21 / 0.25) | 8.11 (1.73 / 2.97) | 13.16 (11.80) |
| `synthcpp_o` | `1t` | 32.06 | 20.28 (4.51 / 7.21) | 7.44 (2.39 / 0.00) | 4.31 (2.17) |
| `synthcpp_o` | `mt` | 9.72 | 5.48 (1.22 / 1.96) | 2.44 (0.52 / 0.01) | 1.54 (0.98) |
| `synthcpp_g` | `1t` | 183.67 | 34.16 (7.87 / 14.02) | 72.26 (2.65 / 64.22) | 77.28 (75.18) |
| `synthcpp_g` | `mt` | 57.24 | 5.64 (1.26 / 1.94) | 22.84 (0.55 / 20.37) | 28.30 (27.67) |

## Top CPU Hotspots (`perf record -F 20000`, default lanes `mt`)

- **`synth_o`:** `foreign_lane_main (17.05%)`, `foreign_link_relocations_range_checked (9.69%)`, `foreign_parse (6.49%)`, `__memmove_avx512_unaligned_erms (5.78%)`, `executable_patch_range (5.71%)`, `[k] clear_page_erms (5.46%)`
- **`synth_g`:** `__memmove_avx512_unaligned_erms (11.58%)`, `foreign_lane_main (9.68%)`, `foreign_link_relocations_range_checked (5.67%)`, `executable_chunks (5.45%)`, `executable_debug_apply_cursor (4.47%)`, `foreign_debug_relocation_section (4.20%)`
- **`buster_self`:** `__memmove_avx512_unaligned_erms (14.81%)`, `executable_chunks (14.20%)`, `executable_patch_range (5.35%)`, `executable_debug_apply_cursor (5.21%)`, `foreign_debug_strings_lanes (4.08%)`, `foreign_link_relocations_range_checked (3.41%)`
- **`synthcpp_o`:** `foreign_parse (20.93%)`, `foreign_lane_main (14.52%)`, `foreign_unwind_prune_mode (5.33%)`, `[k] clear_page_erms (4.95%)`, `__memmove_avx512_unaligned_erms (3.89%)`, `foreign_link_relocations_range_checked (3.39%)`
- **`synthcpp_g`:** `__memmove_avx512_unaligned_erms (18.15%)`, `foreign_debug_strings_lanes (16.19%)`, `executable_chunks (10.64%)`, `executable_debug_apply_cursor (6.38%)`, `[k] __css_rstat_updated (5.96%)`, `foreign_debug_relocation_section (4.49%)`

### Diagnosis vs `#4273` Targets

1. **Where `#4273` targets are met or exceeded:**
   - **Peer lead:** `buster` now leads every peer (`bald`, `wild`, `mold`, `lld`) on **10/10** workloads in `1t` (`1.29x–3.02x`, geomean `2.19x`) and **10/10** in `mt` (`1.32x–2.84x`, geomean `1.97x`), plus **5/5** large `mt-fresh` (`1.34x–1.98x`, geomean `1.55x`).
   - **Output ELF size parity:** Within `+0.013%` of `lld` on `synthcpp_g` (`461,456,512 B` vs `461,396,608 B`) and `<= +0.54%` across all large inputs.
   - **Incremental (`#4273` item 6):** `warm0` `0.049–0.161 ms` (target `< 1.0 ms`), `edit1-exact` `0.056–0.589 ms`, `edit1-grow` `0.055–0.685 ms` (**16.0x–44.8x** faster on `edit1-exact` and **43.7x–124.1x** on `edit1-grow` across the 5 large builds; all-10 `mt` geomean **29.2x / 66.4x** vs `bald --incremental`).
2. **Remaining measurable gaps vs `#4273` targets:**
   - **`>= 2x` peer lead & `>= 5x` 8-lane scaling on large inputs:** Core utilization reaches `7.09–7.61` of 8 cores (`89–95%`) and `24.80 GB/s` effective I/O (`synthcpp_g mt`), yet `1t -> mt` wall scaling sits at `2.51x–3.26x`, leaving `synthcpp_o` (`1.32x`), `synth_g` (`1.51x`), `synthcpp_g` (`1.52x`), and `synth_o` (`1.60x`) below `2.0x`. Two hardware limits govern this ceiling: (a) `1t -> mt` IPC halves (`1.36–1.65` -> `0.76–1.03`) under 8-core DRAM/L3 bandwidth saturation in `__memmove_avx512_unaligned_erms`, `executable_chunks`, and `foreign_debug_strings_lanes`; (b) `PR_SET_THP_DISABLE` avoids direct compaction stalls on `benchpress` at the cost of `2.6–8.5x` more 4 KB minor faults (`15k–46k` vs `2.7k–17.8k` on `1t`), keeping kernel `sys%` at `21–29%` (`[k] clear_page_erms`, `[k] __css_rstat_updated`). On `synth_o` / `synthcpp_o`, `resolve` (`foreign_parse` + `foreign_lane_main`) still takes `47–56%` of `mt` wall time (`#4273` item 3 instruction reduction).
   - **Small-link `mt` lane gating (`#4273` item 7):** Default `mt` still spawns 8 lanes on tiny/single-object links where `1t` is faster (`hello_pie` `0.951` vs `0.557 ms`, `hello_static` `1.715` vs `1.542 ms`, `sqlite_o` `1.748` vs `1.207 ms`).
   - **Drop-in driver options (`#4273` item 8):** `--wrap`, `-T`, `--version-script`, LTO bitcode, and distribution `LDFLAGS` remain outside this wave.

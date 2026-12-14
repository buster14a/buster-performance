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

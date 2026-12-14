# `link-foreign` Wave 3 Summary (#4273)

**Target:** Ryzen 7 9700X (`benchpress`, `16` logical CPUs across 8 Zen 5 cores, 62 GiB RAM, Arch Linux `6.18.50-2-lts`).
**Binaries:**
- `base` (`8731bf63`): SHA-256 `51d062d91ee1e48f732f2fd7b82678f4a8509dd31be5c85ff2a7ec3f3deb8ee3`
- `wave1` (`0a9b522b`): SHA-256 `5d8fd38c2ac1a55d18ac7e79ad7078c40f9e14b39bd422fa1e5559c56faa73b4`
- `wave2` (`af0b0faf`): SHA-256 `1937d192494dd5b1454f56f027954268bdb34f4cd56f503a8c059d87eb9689f9`
- `wave3` (`antigravity/linker-redesign-wave3`): SHA-256 `bd08882d3b266a6c8e8e0051bc87cd38d5228afa6f27fe5cc285bdca2bfc08ae`

## 1. End-to-End Link Times (`results/wave3-own/summary-all.txt`)

Median wall-clock latency (ms, lower is better). All benchmarks ran per hold under `exclusive.sh`.

### One lane, pinned to CPU 2 (`1t`)

| Input | bald | wild | mold | lld | base | wave1 | wave2 | wave3 | wave3 / base | wave3 / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 2.195 | 1.660 | 2.683 | 6.228 | 0.618 | 0.552 | 0.522 | 0.508 | -17.8% | -76.9% | wild 1.660 |
| hello, static | 5.165 | 4.617 | 6.519 | 10.41 | 1.716 | 1.473 | 1.427 | 1.407 | -18.0% | -72.7% | wild 4.617 |
| SQLite `-O2` | 3.749 | 3.635 | 4.392 | 9.664 | 1.336 | 1.262 | 1.139 | 1.183 | -11.5% | -68.5% | wild 3.635 |
| SQLite `-O2 -g` | 5.345 | 5.976 | 6.422 | 12.34 | 2.331 | 2.146 | 1.980 | 1.939 | -16.8% | -63.7% | bald 5.345 |
| RAD Debugger unit, `-O0 -g` | 7.829 | 9.649 | 9.848 | 17.06 | 3.112 | 2.783 | 2.650 | 2.640 | -15.2% | -66.3% | bald 7.829 |
| 512 C objects `-O2` | 86.66 | 133.3 | 95.82 | 103.6 | 59.05 | 54.84 | 53.75 | 52.58 | -11.0% | -39.3% | bald 86.66 |
| 512 C objects `-O2 -g` | 125.3 | 234.5 | 146.6 | 165.4 | 95.43 | 90.86 | 89.97 | 88.72 | -7.0% | -29.2% | bald 125.3 |
| buster's 45 objects, static `-g` | 105.6 | 186.6 | 146.6 | 195.9 | 69.82 | 69.54 | 68.77 | 68.60 | -1.7% | -35.0% | bald 105.6 |
| 128 C++ objects `-O2` | 41.90 | 66.38 | 46.61 | 57.61 | 49.37 | 44.21 | 42.54 | 39.75 | -19.5% | -5.1% | bald 41.90 |
| 128 C++ objects `-O2 -g` | 271.8 | 436.4 | 286.6 | 454.9 | 239.4 | 233.4 | 232.6 | 232.0 | -3.1% | -14.6% | bald 271.8 |

- Wave 3 `1t` beats `base` and `bald`/`wild`/`mold`/`ld.lld` on **all 10/10 workloads** (`synthcpp_o.1t`: `39.75 ms` vs `bald 41.90 ms`).
- Note on `SQLite -O2` (`1t`): in `results/wave3-own/sqlite_o.1t.tsv` (`n=31`), `wave3_1t` had `min=0.900 p25=1.034 med=1.183 p75=1.233 max=1.296 stdev=0.125` vs `wave2_1t` `min=0.931 p25=1.056 med=1.139 p75=1.198 max=1.264 stdev=0.105` (with `wave2_1t` having measured `1.196` in `wave2-own`). Internal `--time` median was `0.642 ms` (`wave3_1t`) vs `0.644 ms` (`wave2_1t`), confirming `+0.044 ms` external difference is process-launch jitter.

### Default lanes (`mt`)

| Input | bald | wild | mold | lld | base | wave1 | wave2 | wave3 | wave3 / base | wave3 / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 3.447 | 2.864 | 5.415 | 7.801 | 1.169 | 1.031 | 0.994 | 0.875 | -25.1% | -74.6% | wild 2.864 |
| hello, static | 5.099 | 4.059 | 8.683 | 10.27 | 2.095 | 2.041 | 1.976 | 1.951 | -6.9% | -61.7% | wild 4.059 |
| SQLite `-O2` | 4.056 | 3.602 | 7.455 | 9.401 | 1.704 | 1.710 | 1.663 | 1.714 | +0.6% | -57.7% | wild 3.602 |
| SQLite `-O2 -g` | 4.783 | 4.913 | 8.258 | 10.00 | 2.504 | 2.424 | 2.418 | 2.352 | -6.0% | -50.8% | bald 4.783 |
| RAD Debugger unit, `-O0 -g` | 7.332 | 6.681 | 10.84 | 12.25 | 3.146 | 3.119 | 2.904 | 2.864 | -9.0% | -60.9% | wild 6.681 |
| 512 C objects `-O2` | 28.05 | 26.35 | 38.20 | 59.91 | 27.16 | 24.99 | 23.96 | 23.02 | -15.2% | -17.9% | wild 26.35 |
| 512 C objects `-O2 -g` | 42.53 | 44.39 | 50.68 | 77.79 | 41.54 | 41.05 | 37.83 | 35.08 | -15.6% | -17.5% | bald 42.53 |
| buster's 45 objects, static `-g` | 48.89 | 56.79 | 79.89 | 95.18 | 39.92 | 39.61 | 35.22 | 31.57 | -20.9% | -35.4% | bald 48.89 |
| 128 C++ objects `-O2` | 13.99 | 14.73 | 22.83 | 38.89 | 21.51 | 19.31 | 17.32 | 15.82 | -26.5% | +13.1% | bald 13.99 |
| 128 C++ objects `-O2 -g` | 92.62 | 88.45 | 98.49 | 170.3 | 83.41 | 97.69 | 80.85 | 73.98 | -11.3% | -20.1% | wild 88.45 |

- Note on `SQLite -O2` (`mt`): `< 3 MiB` input stays single-lane (`open_first` zero-thread mode); `n=31` `wave3` `stdev=0.224 ms` vs `wave2` `stdev=0.250 ms`.
- Every multi-lane `mt` workload beats `wave2`, led by `buster_self.mt` (`35.22 -> 31.57 ms`, `-10.4%`), `synthcpp_o.mt` (`17.32 -> 15.82 ms`, `-8.7%`), `synthcpp_g.mt` (`80.85 -> 73.98 ms`, `-8.5%`), and `synth_g.mt` (`37.83 -> 35.08 ms`, `-7.3%`).

## 2. Uncached Fresh-File Benchmarks (`results/wave3-fresh/`)

`n=15` interleaved rounds deleting the output file between runs:

- `synth_g.mt`: `base 45.438 ms` -> `wave1 44.873 ms` -> `wave2 42.595 ms` -> `wave3 36.132 ms` (**-15.2% vs Wave 2**, **-20.5% vs `base`**)
- `synthcpp_g.mt`: `base 122.663 ms` -> `wave1 126.116 ms` -> `wave2 117.024 ms` -> `wave3 76.049 ms` (**-35.0% vs Wave 2**, **-38.0% vs `base`**)

## 3. `--time` Phase Medians (`results/wave3-phases/`, 5 runs each)

| Workload | Version | Total | open | resolve | convert | c.sections | c.names | c.unwind | c.relocations | c.check | c.debug | write | w.chunks |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `hello_pie.1t` | `base` | 0.203 | 0.003 | 0.140 | 0.021 | 0.006 | 0.003 | 0.000 | 0.001 | 0.001 | 0.001 | 0.019 | 0.005 |
| `hello_pie.1t` | `wave2` | 0.184 | 0.003 | 0.135 | 0.019 | 0.005 | 0.001 | 0.000 | 0.001 | 0.000 | 0.002 | 0.017 | 0.005 |
| `hello_pie.1t` | `wave3` | 0.187 | 0.003 | 0.136 | 0.021 | 0.005 | 0.001 | 0.000 | 0.001 | 0.001 | 0.002 | 0.017 | 0.005 |
| `hello_pie.mt` | `base` | 0.417 | 0.044 | 0.271 | 0.036 | 0.008 | 0.004 | 0.000 | 0.001 | 0.001 | 0.002 | 0.028 | 0.007 |
| `hello_pie.mt` | `wave2` | 0.324 | 0.034 | 0.190 | 0.032 | 0.008 | 0.001 | 0.000 | 0.001 | 0.001 | 0.002 | 0.027 | 0.007 |
| `hello_pie.mt` | `wave3` | 0.309 | 0.033 | 0.219 | 0.031 | 0.007 | 0.001 | 0.000 | 0.001 | 0.001 | 0.002 | 0.023 | 0.006 |
| `sqlite_o.1t` | `base` | 0.652 | 0.003 | 0.196 | 0.194 | 0.060 | 0.011 | 0.000 | 0.027 | 0.026 | 0.002 | 0.245 | 0.125 |
| `sqlite_o.1t` | `wave2` | 0.644 | 0.003 | 0.203 | 0.186 | 0.056 | 0.006 | 0.000 | 0.027 | 0.026 | 0.002 | 0.242 | 0.119 |
| `sqlite_o.1t` | `wave3` | 0.642 | 0.002 | 0.200 | 0.191 | 0.058 | 0.006 | 0.000 | 0.027 | 0.026 | 0.002 | 0.236 | 0.117 |
| `sqlite_o.mt` | `base` | 0.997 | 0.052 | 0.351 | 0.273 | 0.127 | 0.012 | 0.000 | 0.027 | 0.027 | 0.003 | 0.274 | 0.134 |
| `sqlite_o.mt` | `wave2` | 0.778 | 0.044 | 0.215 | 0.256 | 0.116 | 0.007 | 0.000 | 0.027 | 0.028 | 0.003 | 0.274 | 0.137 |
| `sqlite_o.mt` | `wave3` | 0.846 | 0.047 | 0.235 | 0.261 | 0.121 | 0.006 | 0.000 | 0.028 | 0.028 | 0.003 | 0.279 | 0.133 |
| `synth_o.1t` | `base` | 58.620 | 0.010 | 24.351 | 24.232 | 2.508 | 12.841 | 0.000 | 5.580 | 1.634 | 0.199 | 10.032 | 6.117 |
| `synth_o.1t` | `wave2` | 54.673 | 0.009 | 28.099 | 15.053 | 1.998 | 3.867 | 0.000 | 5.856 | 1.657 | 0.215 | 11.408 | 6.426 |
| `synth_o.1t` | `wave3` | 53.015 | 0.009 | 26.987 | 14.827 | 1.976 | 3.616 | 0.000 | 5.888 | 1.637 | 0.214 | 11.178 | 6.181 |
| `synth_o.mt` | `base` | 22.531 | 0.614 | 10.309 | 9.081 | 0.972 | 2.067 | 0.000 | 2.426 | 0.429 | 0.188 | 4.814 | 3.884 |
| `synth_o.mt` | `wave2` | 22.199 | 0.548 | 9.719 | 5.639 | 0.849 | 0.905 | 0.000 | 2.214 | 0.434 | 0.189 | 5.062 | 3.976 |
| `synth_o.mt` | `wave3` | 23.480 | 0.528 | 11.190 | 7.823 | 1.237 | 1.339 | 0.000 | 2.539 | 0.621 | 0.195 | 4.350 | 2.894 |
| `synth_g.1t` | `base` | 98.092 | 0.010 | 26.977 | 41.419 | 2.892 | 12.917 | 0.000 | 7.217 | 1.610 | 15.322 | 29.688 | 25.597 |
| `synth_g.1t` | `wave2` | 93.327 | 0.009 | 30.463 | 32.210 | 2.287 | 4.010 | 0.000 | 7.308 | 1.599 | 15.462 | 30.529 | 25.165 |
| `synth_g.1t` | `wave3` | 90.962 | 0.009 | 29.265 | 31.654 | 2.211 | 3.726 | 0.000 | 7.390 | 1.589 | 15.241 | 29.807 | 24.346 |
| `synth_g.mt` | `base` | 39.467 | 0.271 | 10.890 | 15.753 | 2.149 | 3.239 | 0.000 | 2.642 | 0.601 | 6.385 | 13.118 | 11.581 |
| `synth_g.mt` | `wave2` | 37.810 | 0.300 | 11.308 | 12.857 | 1.466 | 1.306 | 0.000 | 2.940 | 0.586 | 5.394 | 12.912 | 11.242 |
| `synth_g.mt` | `wave3` | 36.932 | 0.270 | 13.580 | 12.104 | 1.436 | 1.075 | 0.000 | 2.815 | 0.578 | 5.253 | 11.243 | 9.474 |
| `buster_self.1t` | `base` | 73.758 | 0.005 | 2.360 | 28.472 | 6.415 | 0.230 | 1.107 | 5.922 | 1.453 | 13.467 | 42.437 | 38.436 |
| `buster_self.1t` | `wave2` | 70.339 | 0.003 | 2.238 | 27.329 | 5.422 | 0.084 | 1.075 | 5.515 | 1.396 | 13.770 | 40.257 | 36.254 |
| `buster_self.1t` | `wave3` | 68.901 | 0.004 | 2.267 | 26.338 | 4.500 | 0.077 | 1.065 | 5.534 | 1.400 | 13.695 | 40.239 | 36.257 |
| `buster_self.mt` | `base` | 39.313 | 0.057 | 2.151 | 16.766 | 3.338 | 0.040 | 0.993 | 5.870 | 1.170 | 5.260 | 20.136 | 18.331 |
| `buster_self.mt` | `wave2` | 34.334 | 0.050 | 2.017 | 12.609 | 2.748 | 0.017 | 1.044 | 2.926 | 0.869 | 4.800 | 19.655 | 18.027 |
| `buster_self.mt` | `wave3` | 30.727 | 0.049 | 1.800 | 12.714 | 2.477 | 0.017 | 1.047 | 2.921 | 0.863 | 4.725 | 16.089 | 14.142 |
| `synthcpp_o.1t` | `base` | 48.501 | 0.006 | 28.397 | 16.045 | 10.420 | 0.822 | 0.144 | 3.255 | 0.358 | 0.562 | 4.053 | 2.043 |
| `synthcpp_o.1t` | `wave2` | 42.322 | 0.004 | 24.468 | 13.656 | 8.782 | 0.255 | 0.173 | 2.971 | 0.370 | 0.531 | 4.237 | 2.024 |
| `synthcpp_o.1t` | `wave3` | 39.446 | 0.004 | 24.993 | 10.192 | 5.505 | 0.237 | 0.138 | 2.892 | 0.368 | 0.517 | 4.277 | 2.104 |
| `synthcpp_o.mt` | `base` | 18.549 | 0.123 | 9.061 | 8.042 | 4.763 | 0.368 | 0.152 | 1.515 | 0.252 | 0.547 | 1.988 | 1.382 |
| `synthcpp_o.mt` | `wave2` | 16.726 | 0.158 | 8.014 | 6.338 | 3.496 | 0.063 | 0.172 | 1.207 | 0.250 | 0.553 | 1.991 | 1.365 |
| `synthcpp_o.mt` | `wave3` | 15.665 | 0.126 | 8.431 | 5.374 | 2.729 | 0.054 | 0.143 | 1.197 | 0.258 | 0.573 | 1.625 | 0.989 |
| `synthcpp_g.1t` | `base` | 256.719 | 0.007 | 43.507 | 109.370 | 11.103 | 0.817 | 0.143 | 3.494 | 0.359 | 93.042 | 102.706 | 100.820 |
| `synthcpp_g.1t` | `wave2` | 247.803 | 0.005 | 39.488 | 108.536 | 9.285 | 0.248 | 0.174 | 3.206 | 0.363 | 94.768 | 99.988 | 97.847 |
| `synthcpp_g.1t` | `wave3` | 245.370 | 0.005 | 40.711 | 106.214 | 5.855 | 0.235 | 0.133 | 3.287 | 0.368 | 95.736 | 98.627 | 96.490 |
| `synthcpp_g.mt` | `base` | 85.751 | 0.040 | 9.744 | 32.724 | 3.474 | 0.245 | 0.155 | 1.195 | 0.274 | 26.743 | 44.222 | 43.634 |
| `synthcpp_g.mt` | `wave2` | 81.887 | 0.041 | 7.943 | 31.446 | 3.576 | 0.070 | 0.180 | 1.209 | 0.262 | 25.591 | 42.856 | 41.653 |
| `synthcpp_g.mt` | `wave3` | 81.607 | 0.046 | 6.975 | 36.557 | 3.609 | 0.080 | 0.199 | 1.740 | 0.271 | 27.521 | 35.080 | 33.937 |

## 4. Top Remaining `perf` Hotspots (`results/wave3-perf/`)

- `osq_lock` and `rwsem_spin_on_owner` disappeared from top hotspots on `buster_self.mt` (`34.81% + 8.90%` -> absent), `synthcpp_g.mt` (`25.58% + 6.23%` -> absent), and `synth_g.mt` (`19.70% + 4.66%` -> absent).
- `import_vector_sections` (`import.c:1760`) vanished from top hotspots on `synthcpp_o.1t` (`9.51%` -> absent) and `synthcpp_o.mt` (`8.67%` -> absent).
- Remaining top symbols (`results/wave3-perf/*.symbols.txt`):
  - `synthcpp_o.1t`: `foreign_parse` (27.12%), `foreign_lane_main` (14.28%), `foreign_unwind_prune` (6.45%), `link_hash_batch_rows` (6.09%), `[k] clear_page_erms` (5.59%), `foreign_link_relocations_range` (4.90%), `__memchr_evex512` (4.06%), `[k] __css_rstat_updated` (3.10%).
  - `synthcpp_o.mt`: `foreign_parse` (18.71%), `[k] clear_page_erms` (15.08%), `foreign_lane_main` (11.42%), `foreign_link_relocations_range` (5.20%), `foreign_unwind_prune` (4.68%), `foreign_link_lane` (4.49%), `link_hash_batch_rows` (4.00%), `__memchr_evex512` (3.70%), `__memmove_avx512_unaligned_erms` (3.21%), `[k] native_queued_spin_lock_slowpath` (2.79%).
  - `synth_g.1t`: `foreign_lane_main` (12.90%), `executable_debug_chunk` (10.12%), `__memmove_avx512_unaligned_erms` (5.51%), `foreign_link_relocations_range` (5.49%), `foreign_debug_check_vector` (5.20%), `foreign_parse` (4.15%), `[k] clear_page_erms` (3.97%), `foreign_debug_strings_merge` (3.58%).
  - `synth_g.mt`: `foreign_lane_main` (12.70%), `[k] clear_page_erms` (12.61%), `__memmove_avx512_unaligned_erms` (10.75%), `executable_debug_chunk` (7.81%), `[k] native_queued_spin_lock_slowpath` (5.14%), `foreign_link_relocations_range` (4.47%), `foreign_debug_check_vector` (4.35%), `foreign_link_lane` (4.15%), `foreign_parse` (3.86%), `executable_patch_range` (3.38%).
  - `buster_self.mt`: `__memmove_avx512_unaligned_erms` (21.79%), `executable_debug_chunk` (16.66%), `[k] clear_page_erms` (8.20%), `foreign_link_lane` (4.91%), `foreign_debug_check_vector` (4.87%), `executable_patch_range` (4.62%), `foreign_link_relocations_range` (3.49%), `[k] set_pte_range` (3.10%), `[k] mod_memcg_lruvec_state` (3.08%), `foreign_debug_strings_merge` (2.56%).
  - `synthcpp_g.mt`: `__memmove_avx512_unaligned_erms` (23.40%), `executable_debug_chunk` (17.69%), `foreign_debug_strings_merge` (11.34%), `foreign_debug_check_vector` (7.46%), `[k] clear_page_erms` (5.64%), `[k] __css_rstat_updated` (3.70%), `foreign_parse` (3.36%), `[k] mod_memcg_lruvec_state` (2.97%), `[k] set_pte_range` (2.80%).

## 5. Verification

- **Byte-for-bit identity vs `base` (`results/wave3-identity.log`, 20/20 `MATCH`, `ALL_IDENTICAL`):**
  - `hello_pie.{1t,mt}`: `81eb12a323cbd454c01d60b4bd085a7863b7ff9489b41ac742c2e4bfcebd9476`
  - `hello_static.{1t,mt}`: `bfa1fff89c427bd2efb4aee8cbfa636ef82da69664240c05fcaa2c023f3a9fe4`
  - `sqlite_o.{1t,mt}`: `ea5e15764c5b67401c975955788ad5a6040cc0b734ece248d1f918d60739f300`
  - `sqlite_g.{1t,mt}`: `b9b5a9b2697711a4b313a38144deb0f0c242668a251fba3733c1b6994d142b93`
  - `raddbg.{1t,mt}`: `107e286c1a398764504a41c9ce29a145c4394c7a4c08472392b42884cc2b2166`
  - `synth_o.{1t,mt}`: `602fb727fc740bab424a818c536091ea12233e3b760d8eb5df4b6af09faa7ab6`
  - `synth_g.{1t,mt}`: `226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`
  - `buster_self.{1t,mt}`: `0a8d9ba90d5a5b36fc80df9dd818e82098c99e4de6a39478fff4552bad2e540c`
  - `synthcpp_o.{1t,mt}`: `30009a54494bcd9d85727ee78b05f25657d52d4bb71362eb346f0d98cc4b8ac1`
  - `synthcpp_g.{1t,mt}`: `56c75d4844098202d1728b73e91ed7ea4b0810e5f7e81fb8d437c16abd0d649c`
- **Release static & compiler checks:**
  - `./build.sh check-call-graph --config Release`: passed (`47 translation units, 53187 functions, 347911 calls between them, 0 cycles, 7 allowed, 0 split variables`).
  - `-fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c`: passed (`0` diagnostics).
- **Release test suites (`results/wave3-tests.log`, 9/9 `EXIT=0`):**
  - `test-link` (`EXIT=0`), `test-import --cross-check` (`EXIT=0`), `test-lanes` (`EXIT=0`), `test-object-writer --cross-check` (`EXIT=0`), `test-executable` (`EXIT=0`), `test-dynamic --cross-check` (`EXIT=0`), `test-static --cross-check` (`EXIT=0`), `test-foreign --cross-check` (`EXIT=0`), `test-foreign-corpus` (`364 checks, 0 failures`, `EXIT=0`).
- **Sanitizers (`results/wave3-sanitize/`, zero ASan/UBSan/TSan diagnostics):**
  - `address` build (`build exit 0`), `test-link` (`81` program checks, `0` failed, `test exit 0`), `test-executable` (`2` ramp checks, `0` failed, `test exit 0`), `test-foreign --cross-check` (`6928` DWARF checks, `0` failures, `test exit 0`).
  - `thread` build (`build exit 0`), `test-link` (`81` program checks, `0` failed, `test exit 0`), `test-executable` (`2` ramp checks, `0` failed, `test exit 0`), `test-foreign --cross-check` (`6928` DWARF checks, `0` failures, `test exit 0`), plus `synth_g.mt` (`>= 4 MiB` multi-lane `MAP_SHARED` + `MADV_POPULATE_WRITE` + `MADV_DONTNEED`, `test exit 0`, SHA-256 `226610e1268c6d2352058ac4b2787388f48f7e2ffff4d276b5d0ae46dfa140e4`).

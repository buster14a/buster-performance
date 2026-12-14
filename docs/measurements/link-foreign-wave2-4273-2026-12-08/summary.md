# `link-foreign` Wave 2 Summary (#4273)

**Target:** Ryzen 7 9700X (`benchpress`, `16` logical CPUs across 8 Zen 5 cores, 62 GiB RAM, Arch Linux `6.18.50-2-lts`).
**Binaries:**
- `base` (`8731bf63`): SHA-256 `51d062d91ee1e48f732f2fd7b82678f4a8509dd31be5c85ff2a7ec3f3deb8ee3`
- `wave1` (`0a9b522b`): SHA-256 `5d8fd38c2ac1a55d18ac7e79ad7078c40f9e14b39bd422fa1e5559c56faa73b4`
- `wave2` (`antigravity/linker-redesign-wave2`): SHA-256 `1937d192494dd5b1454f56f027954268bdb34f4cd56f503a8c059d87eb9689f9`

## 1. End-to-End Link Times (`results/wave2-own/summary-all.txt`)

Median wall-clock latency (ms, lower is better). All benchmarks ran per hold under `exclusive.sh`.

### One lane, pinned to CPU 2 (`1t`)

| Input | bald | wild | mold | lld | base | wave1 | wave2 | wave2 / base | wave2 / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 2.241 | 1.733 | 2.695 | 6.447 | 0.621 | 0.559 | 0.526 | -15.2% | -76.5% | wild 1.733 |
| hello, static | 5.085 | 4.637 | 6.451 | 10.38 | 1.650 | 1.474 | 1.433 | -13.1% | -71.8% | wild 4.637 |
| SQLite `-O2` | 3.701 | 3.513 | 4.488 | 9.493 | 1.349 | 1.261 | 1.196 | -11.3% | -67.7% | wild 3.513 |
| SQLite `-O2 -g` | 5.361 | 6.049 | 6.501 | 12.33 | 2.314 | 2.164 | 1.989 | -14.0% | -62.9% | bald 5.361 |
| RAD Debugger unit, `-O0 -g` | 7.901 | 9.629 | 9.927 | 17.22 | 3.084 | 2.833 | 2.692 | -12.7% | -65.9% | bald 7.901 |
| 512 C objects `-O2` | 87.61 | 133.0 | 96.17 | 104.0 | 58.80 | 54.51 | 53.19 | -9.5% | -39.3% | bald 87.61 |
| 512 C objects `-O2 -g` | 124.9 | 233.2 | 146.6 | 165.3 | 95.55 | 90.77 | 89.86 | -5.9% | -28.0% | bald 124.9 |
| buster's 45 objects, static `-g` | 105.4 | 186.6 | 146.6 | 193.2 | 69.37 | 69.29 | 68.25 | -1.6% | -35.2% | bald 105.4 |
| 128 C++ objects `-O2` | 42.61 | 66.44 | 46.61 | 57.53 | 49.41 | 44.26 | 42.54 | -13.9% | -0.2% | bald 42.61 |
| 128 C++ objects `-O2 -g` | 262.9 | 435.7 | 283.3 | 455.0 | 237.3 | 233.6 | 233.3 | -1.7% | -11.3% | bald 262.9 |

Wave 2 `1t` beats both `base` and `wave1` on all 10 workloads and is faster than `bald`, `wild`, `mold`, and `ld.lld` on 10/10 workloads.

### Default lanes (`mt`)

| Input | bald | wild | mold | lld | base | wave1 | wave2 | wave2 / base | wave2 / bald | fastest other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| hello, PIE | 3.316 | 2.822 | 5.238 | 7.968 | 1.122 | 1.006 | 0.966 | -13.9% | -70.9% | wild 2.822 |
| hello, static | 5.127 | 3.977 | 8.714 | 10.38 | 2.115 | 1.998 | 1.916 | -9.4% | -62.6% | wild 3.977 |
| SQLite `-O2` | 4.097 | 3.682 | 7.381 | 9.298 | 1.769 | 1.549 | 1.659 | -6.2% | -59.5% | wild 3.682 |
| SQLite `-O2 -g` | 4.704 | 4.874 | 8.218 | 9.899 | 2.493 | 2.447 | 2.265 | -9.2% | -51.9% | bald 4.704 |
| RAD Debugger unit, `-O0 -g` | 7.371 | 6.703 | 10.71 | 12.61 | 3.145 | 3.033 | 2.849 | -9.4% | -61.4% | wild 6.703 |
| 512 C objects `-O2` | 28.13 | 25.66 | 38.13 | 60.82 | 27.21 | 26.17 | 24.02 | -11.7% | -14.6% | wild 25.66 |
| 512 C objects `-O2 -g` | 42.41 | 43.93 | 50.25 | 78.42 | 42.47 | 41.35 | 38.38 | -9.6% | -9.5% | bald 42.41 |
| buster's 45 objects, static `-g` | 49.28 | 57.08 | 78.64 | 93.83 | 39.79 | 39.28 | 35.10 | -11.8% | -28.8% | bald 49.28 |
| 128 C++ objects `-O2` | 14.07 | 14.52 | 22.72 | 38.74 | 21.06 | 19.06 | 15.94 | -24.3% | +13.3% | bald 14.07 |
| 128 C++ objects `-O2 -g` | 92.56 | 85.80 | 99.13 | 170.6 | 90.20 | 81.10 | 79.39 | -12.0% | -14.2% | wild 85.80 |

- Note on `SQLite -O2` (`mt`): `sqlite_o` is `< 3 MB` so both `1t` and `mt` run single-threaded (`open_first` zero-thread mode); `minflt` improved (`base 334 -> wave1 292 -> wave2 286`). The unpinned `mt` median (`wave1 1.549` vs `wave2 1.659 ms`, stdev `210–237 us` across `n=31`) reflects unpinned scheduling/frequency ramp variance in `resolve.indices` (`0.10–0.27 ms`); pinned `SQLite -O2` (`1t`) improved monotonically (`1.349 -> 1.261 -> 1.196 ms`).
- Wave 2 `mt` beats all peer linkers on 9/10 workloads and improves every workload over `base` (`-6.2%` to `-24.3%`).

## 2. Uncached Fresh-File Benchmarks (`results/wave2-fresh/`)

`n=15` interleaved rounds deleting the output file between runs:

- `synth_g.mt`: `base 44.359 ms` -> `wave1 44.066 ms` -> `wave2 41.959 ms` (`-5.4%` vs `base`, `-4.8%` vs `wave1`)
- `synthcpp_g.mt`: `base 126.769 ms` -> `wave1 124.264 ms` -> `wave2 122.569 ms` (`-3.3%` vs `base`, `-1.4%` vs `wave1`)

## 3. `--time` Phase Medians (`results/wave2-phases/`, 5 runs each)

| Workload | Version | Total | open | resolve | convert | c.sections | c.names | c.unwind | c.relocations | c.check | c.debug | write | w.chunks |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `hello_pie.1t` | `base` | 0.310 | 0.003 | 0.224 | 0.035 | 0.010 | 0.003 | 0.000 | 0.001 | 0.001 | 0.003 | 0.031 | 0.007 |
| `hello_pie.1t` | `wave1` | 0.222 | 0.003 | 0.149 | 0.033 | 0.008 | 0.001 | 0.000 | 0.001 | 0.001 | 0.002 | 0.026 | 0.006 |
| `hello_pie.1t` | `wave2` | 0.212 | 0.003 | 0.142 | 0.031 | 0.007 | 0.001 | 0.000 | 0.001 | 0.001 | 0.003 | 0.026 | 0.006 |
| `sqlite_o.1t` | `base` | 0.639 | 0.003 | 0.200 | 0.190 | 0.058 | 0.012 | 0.000 | 0.027 | 0.026 | 0.002 | 0.236 | 0.115 |
| `sqlite_o.1t` | `wave1` | 0.642 | 0.002 | 0.202 | 0.193 | 0.057 | 0.006 | 0.000 | 0.027 | 0.026 | 0.002 | 0.235 | 0.116 |
| `sqlite_o.1t` | `wave2` | 0.632 | 0.003 | 0.201 | 0.185 | 0.056 | 0.006 | 0.000 | 0.026 | 0.026 | 0.002 | 0.232 | 0.113 |
| `sqlite_o.mt` | `base` | 0.979 | 0.049 | 0.338 | 0.277 | 0.128 | 0.012 | 0.000 | 0.028 | 0.029 | 0.003 | 0.284 | 0.136 |
| `sqlite_o.mt` | `wave1` | 0.860 | 0.077 | 0.287 | 0.264 | 0.120 | 0.006 | 0.000 | 0.027 | 0.028 | 0.003 | 0.272 | 0.132 |
| `sqlite_o.mt` | `wave2` | 1.005 | 0.080 | 0.390 | 0.272 | 0.128 | 0.006 | 0.000 | 0.028 | 0.029 | 0.003 | 0.269 | 0.131 |
| `synth_o.mt` | `base` | 26.318 | 0.529 | 10.373 | 8.472 | 1.959 | 2.477 | 0.000 | 2.346 | 0.433 | 0.184 | 5.211 | 3.864 |
| `synth_o.mt` | `wave1` | 25.834 | 0.638 | 11.928 | 7.433 | 1.922 | 1.126 | 0.000 | 2.545 | 0.559 | 0.178 | 5.250 | 4.067 |
| `synth_o.mt` | `wave2` | 25.261 | 0.594 | 10.703 | 6.856 | 1.330 | 1.096 | 0.000 | 2.752 | 0.389 | 0.185 | 7.226 | 3.938 |
| `synth_g.mt` | `base` | 41.529 | 0.330 | 11.121 | 16.355 | 2.090 | 3.351 | 0.000 | 2.776 | 0.580 | 6.302 | 13.702 | 12.207 |
| `synth_g.mt` | `wave1` | 39.805 | 0.355 | 11.984 | 14.428 | 2.155 | 1.355 | 0.000 | 2.716 | 0.596 | 6.651 | 13.005 | 11.305 |
| `synth_g.mt` | `wave2` | 36.310 | 0.267 | 10.893 | 12.598 | 1.458 | 1.153 | 0.000 | 3.030 | 0.561 | 5.417 | 12.978 | 11.262 |
| `buster_self.1t` | `base` | 72.172 | 0.004 | 2.259 | 28.090 | 5.725 | 0.225 | 1.098 | 5.835 | 1.422 | 13.341 | 41.739 | 37.783 |
| `buster_self.1t` | `wave1` | 71.890 | 0.004 | 2.235 | 27.738 | 5.896 | 0.099 | 1.088 | 5.815 | 1.430 | 13.315 | 41.811 | 37.786 |
| `buster_self.1t` | `wave2` | 68.924 | 0.003 | 2.214 | 25.973 | 4.063 | 0.085 | 1.080 | 5.531 | 1.404 | 13.775 | 40.166 | 36.183 |
| `buster_self.mt` | `base` | 41.915 | 0.064 | 2.190 | 17.758 | 3.496 | 0.048 | 0.974 | 5.994 | 1.405 | 5.416 | 21.569 | 19.573 |
| `buster_self.mt` | `wave1` | 41.256 | 0.067 | 2.076 | 18.313 | 3.823 | 0.022 | 1.010 | 6.196 | 1.229 | 5.381 | 21.129 | 19.274 |
| `buster_self.mt` | `wave2` | 37.443 | 0.065 | 2.000 | 12.897 | 2.994 | 0.020 | 1.028 | 3.002 | 0.864 | 4.831 | 19.699 | 17.887 |
| `synthcpp_o.1t` | `base` | 48.568 | 0.007 | 28.258 | 16.054 | 10.411 | 0.827 | 0.145 | 3.270 | 0.366 | 0.557 | 4.174 | 2.143 |
| `synthcpp_o.1t` | `wave1` | 44.142 | 0.005 | 24.402 | 15.315 | 10.324 | 0.239 | 0.175 | 3.181 | 0.361 | 0.505 | 4.382 | 2.197 |
| `synthcpp_o.1t` | `wave2` | 42.863 | 0.004 | 24.950 | 13.460 | 8.763 | 0.252 | 0.175 | 2.868 | 0.370 | 0.515 | 4.386 | 2.214 |
| `synthcpp_o.mt` | `base` | 19.265 | 0.119 | 8.466 | 7.877 | 4.873 | 0.293 | 0.155 | 1.215 | 0.305 | 0.529 | 2.310 | 1.522 |
| `synthcpp_o.mt` | `wave1` | 21.351 | 0.129 | 8.454 | 9.297 | 5.833 | 0.074 | 0.182 | 1.692 | 0.315 | 0.589 | 2.703 | 1.916 |
| `synthcpp_o.mt` | `wave2` | 16.803 | 0.118 | 7.813 | 6.009 | 3.360 | 0.055 | 0.175 | 1.129 | 0.248 | 0.544 | 1.875 | 1.323 |
| `synthcpp_g.mt` | `base` | 88.384 | 0.036 | 9.811 | 33.454 | 3.973 | 0.210 | 0.152 | 1.122 | 0.255 | 27.165 | 44.349 | 43.851 |
| `synthcpp_g.mt` | `wave1` | 82.604 | 0.057 | 8.211 | 32.317 | 5.501 | 0.066 | 0.182 | 1.280 | 0.318 | 27.018 | 42.496 | 41.840 |
| `synthcpp_g.mt` | `wave2` | 81.462 | 0.057 | 7.981 | 31.070 | 3.481 | 0.065 | 0.174 | 1.286 | 0.254 | 25.330 | 42.411 | 41.307 |

## 4. Top Remaining `perf` Hotspots (`results/wave2-perf/`)

- `synthcpp_o.1t`: `foreign_parse` (22.50%), `foreign_lane_main` (12.12%), `import_vector_sections` (9.51% — `import.c:1760`), `foreign_unwind_prune` (5.48%), `link_hash_batch_rows` (5.19%), `foreign_link_relocations_range` (4.33%), `[k] clear_page_erms` (4.10%), `[k] __css_rstat_updated` (3.53%), `__memchr_evex512` (3.47%).
- `synthcpp_o.mt`: `foreign_parse` (16.66%), `[k] clear_page_erms` (13.40%), `foreign_lane_main` (9.63%), `import_vector_sections` (8.67% — `import.c:1760`), `[k] osq_lock` (8.55%), `foreign_link_relocations_range` (5.00%), `foreign_link_lane` (3.88%), `foreign_unwind_prune` (3.76%).
- `synth_g.mt`: `[k] osq_lock` (19.70%), `[k] clear_page_erms` (14.32%), `foreign_lane_main` (11.14%), `executable_chunks` (6.27%), `[k] rwsem_spin_on_owner` (4.66%), `foreign_link_relocations_range` (4.41%), `foreign_debug_check_vector` (3.92%), `foreign_link_lane` (3.71%).
- `buster_self.mt`: `[k] osq_lock` (34.81%), `executable_chunks` (9.01%), `[k] rwsem_spin_on_owner` (8.90%), `[k] clear_page_erms` (6.05%), `__memmove_avx512_unaligned_erms` (5.31%), `foreign_debug_check_vector` (3.94%), `foreign_link_lane` (3.92%), `[k] copy_folio_from_iter_atomic` (3.65%), `[k] shmem_write_begin` (3.28%).
- `synthcpp_g.mt`: `[k] osq_lock` (25.58%), `executable_chunks` (12.97%), `foreign_debug_strings_merge` (12.79%), `[k] rwsem_spin_on_owner` (6.23%), `foreign_debug_check_vector` (6.16%), `[k] clear_page_erms` (4.95%), `__memmove_avx512_unaligned_erms` (4.90%).

## 5. Verification

- **Byte-for-bit identity vs `base` (`verify-identity-wave2.sh`, 20/20 `MATCH`, `ALL_IDENTICAL`):**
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
- **Release static & compiler checks (`results/wave2-tests.log`):**
  - `./build.sh check-call-graph --config Release`: passed (`47 translation units, 53184 functions, 347672 calls, 0 cycles, 7 allowed, 0 split variables`).
  - `-fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c`: passed (`0` diagnostics).
- **Release test suites (`results/wave2-tests.log`, 9/9 `EXIT=0`):**
  - `test-link`, `test-import --cross-check`, `test-lanes`, `test-object-writer --cross-check`, `test-executable`, `test-dynamic --cross-check`, `test-static --cross-check`, `test-foreign --cross-check`, `test-foreign-corpus` (`364 checks, 0 failures`).
- **Sanitizers (`results/wave2-sanitize/`, ASan+UBSan and TSan):**
  - `address` build (`build exit 0`), `test-link` (`81` program checks, `0` failed, exit `0`), `test-executable` (`3201` patch kernel + `2441` regular symbol + `2` ramp checks, exit `0`), `test-foreign --cross-check` (`6928` DWARF checks, `0` failures, exit `0`).
  - `thread` build (`build exit 0`), `test-link` (exit `0`), `test-executable` (exit `0`), `test-foreign --cross-check` (exit `0`).

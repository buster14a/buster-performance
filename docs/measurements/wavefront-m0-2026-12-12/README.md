# Wavefront v3 Milestone M0 Baseline (`4c2484d6b`, 2026-12-12)

Baseline measurements, non-multiplexed per-stage hardware counters, 3-placement cold/warm timings, and 5-corpus M0 censuses for [buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961) on branch `wavefront-engine`.

- **Tested commit:** `4c2484d6bb7a24ee1e9e16ca03ea2165a35e7893` (M0) vs pre-M0 `5adbe647bc857d8b060f25493d810aa84b636a04` (`R0 + R2-intern + trimmed R3 + sc_meta[32]`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X (Zen 5), Linux, `taskset -c 2` (single thread), THP `[always]`, pinned under `exclusive.sh` per run
- **Toolchain:** Clang 23.1.4, `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`
  - Production `-c` driver: `tools/wavefront/wf_cc.c` (`-static`, zero `-lm`, `BUSTER_WF_ENABLE_TRACE=0`)
  - Instrumentation/gate driver: `tools/wavefront/wf_driver.c` (`BUSTER_WF_ENABLE_TRACE=1`)
  - Three code placements: `p0` (`+0 B`), `p1` (`+1,024 B`), `p2` (`+2,048 B`) leading `.text` padding
- **Output:** cold `-c` to `/dev/shm` is the headline; warm `--bench-warm` / `--bench-batch` reported separately. `--hdr-cache` is OFF (default).

## 1. M0 Correctness Gates (`wf_gates`)

Single-command C gate runner (`tools/wavefront/wf_gates.c`) — **9/9 PASS in 34.07 s**:

| Gate | Time | Result |
| --- | ---: | --- |
| `build` | 19.71 s | Release `buster-wf`, static `buster-wf-cc`, ASan+UBSan `buster-wf-san` (`-Wall -Wextra -Werror`) |
| `self` | 0.21 s | C17 differential oracle `== clang -O2`; `>32,768` FP-literal explicit fail (`"floating-point literal pool exhausted"`); tile-straddling `__LINE__` `4,096 == 24,576 == 49,152 == clang -O2` |
| `tile` | 0.26 s | Bit-identical `.o` across `base_target` `4,096 / 24,576 / 49,152` on `sqlite3.c`, Lua 33u, and RAD `raddbg_main.c`; `buster-wf == buster-wf-cc` on `sqlite3.c` |
| `ctest` | 2.86 s | 220/220 PASS (`single == batch`, link + run `== .expected`) |
| `sqlite` | 1.34 s | sys0 (`bench.sql`) + cli14 (FTS5/RTree/math/JSON) byte-equal to `clang -O0` |
| `lua` | 1.94 s | 33/33 units (`batch == single`) x 3 link orders x 5 scripts byte-equal to `clang -O0` |
| `musl` | 0.21 s | 1,336/1,336 compiled (`batch == single` on 67 sampled + run set `crypt_sha256`/`strverscmp`/`bsearch` byte-equal) |
| `rad` | 6.90 s | 5/5 unity builds + `raddbg-assets.c` + 8/8 official RAD tests byte-equal to `clang -O0` |
| `san` | 0.64 s | ASan+UBSan clean across `--test`, SQLite14, Lua 33u, RAD `raddbg_main`, musl 1,336u, c-testsuite 220u |

## 2. M0 vs Pre-M0 Parity (`sqlite3.c` cold `-c` static, 3 code placements)

Raw receipts: [`sqlite3_cold_3placements.json`](sqlite3_cold_3placements.json), [`prem0_vs_m0.json`](prem0_vs_m0.json).

| Variant | Wall med (ms) | Throughput | User cycles | Kernel cycles | Insns | IPC | BMiss | Page faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `prem0` (`5adbe647b`) | 12.018 | 0.791 GB/s | 55.980 M | 7.076 M | 112.469 M | 2.009 | 869.66 K | 918 |
| `m0_p0` (`+0 B`) | 12.059 | 0.788 GB/s | 56.009 M | 7.137 M | 113.410 M | 2.025 | 872.21 K | 917 |
| `m0_p1` (`+1,024 B`) | 12.085 | 0.787 GB/s | 55.878 M | 7.054 M | 113.410 M | 2.030 | 870.73 K | 918 |
| `m0_p2` (`+2,048 B`) | 11.982 | 0.793 GB/s | 55.798 M | 7.116 M | 113.410 M | 2.033 | 869.51 K | 917 |
| **M0 3p median vs pre-M0** | **12.059 (+0.34%)** | **0.788 GB/s** | **55.878 M (-0.18%)** | **7.116 M** | **113.410 M** | **2.030** | **870.73 K** | **917** |

Note: the instrumented dev driver (`buster-wf`, `BUSTER_WF_ENABLE_TRACE=1`) measured `112.929 -> 114.343 ms` (`+1.25%`) on `--bench-warm 10` (10+1 iters) in `prem0_vs_m0.json`, whereas the production `-c` driver (`buster-wf-cc`, `BUSTER_WF_ENABLE_TRACE=0`) is `+0.34%` wall / `-0.18%` user cycles across 3 code placements.

## 3. New M0 "Today" Cold 3-Placement Baseline (`buster-wf-cc`, static `-c` to `/dev/shm`)

Raw receipts: [`m0_cold_single_3p.txt`](m0_cold_single_3p.txt), [`m0_cold_single_3p.json`](m0_cold_single_3p.json), [`m0_cold_multitu_3p.txt`](m0_cold_multitu_3p.txt), [`m0_cold_multitu_3p.json`](m0_cold_multitu_3p.json).

### Single Units (medians across `p0 / p1 / p2`)

| Benchmark | p0 (ms) | p1 (ms) | p2 (ms) | Median (ms) | GB/s | User cyc | Kernel cyc | Insns | IPC | BMiss | Faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3_sys_default` | 12.144 | 12.150 | 12.075 | **12.144** | 0.78 | 56.17 M | 7.36 M | 113.41 M | 2.02 | 873.6 K | 917 |
| `sqlite3_ci4_frozen` | 12.021 | 12.088 | 12.043 | **12.043** | 0.79 | 56.85 M | 7.02 M | 114.63 M | 2.02 | 885.7 K | 907 |
| `sqlite3_sh14_flags` | 15.032 | 14.975 | 14.920 | **14.975** | 0.64 | 71.73 M | 7.90 M | 146.78 M | 2.05 | 1120.9 K | 1031 |
| `sqlite3_shell_c` | 4.702 | 4.682 | 4.679 | **4.682** | 0.25 | 19.80 M | 4.30 M | 43.99 M | 2.22 | 285.7 K | 587 |
| `rad_metagen_main` | 8.908 | 8.952 | 8.900 | **8.908** | 0.94 | 37.54 M | 9.64 M | 107.76 M | 2.87 | 394.8 K | 1140 |
| `rad_raddbg_server_main` | 9.809 | 9.804 | 9.815 | **9.809** | 0.91 | 42.80 M | 9.82 M | 121.45 M | 2.84 | 457.8 K | 1279 |
| `rad_radbin_main` | 15.838 | 15.931 | 15.878 | **15.878** | 0.65 | 70.94 M | 14.13 M | 218.18 M | 3.08 | 709.0 K | 1630 |
| `rad_lnk` | 18.646 | 18.620 | 18.576 | **18.620** | 0.60 | 85.56 M | 15.11 M | 241.61 M | 2.82 | 970.5 K | 1761 |
| `rad_raddbg_main` | 49.819 | 49.972 | 49.591 | **49.819** | 0.71 | 224.84 M | 44.32 M | 779.09 M | 3.46 | 1850.3 K | 3804 |
| `rad_assets` | 1.969 | 1.979 | 1.970 | **1.970** | 3.21 | 8.17 M | 1.92 M | 39.08 M | 4.78 | 3.1 K | 504 |
| `syn_macros_heavy` | 55.720 | 55.614 | 55.879 | **55.720** | 0.05 | 297.49 M | 9.08 M | 1664.92 M | 5.60 | 221.5 K | 1879 |

### Multi-TU Suites (per-process and single-process batch, medians across `p0 / p1 / p2`)

| Benchmark | p0 (ms) | p1 (ms) | p2 (ms) | Median (ms) | User cyc | Kernel cyc | Insns | IPC | BMiss | Faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `syn_empty_500_perproc` | 77.975 | 77.917 | 77.966 | **77.966** | 65.28 M | 304.21 M | 105.70 M | 1.62 | 166.6 K | 63922 |
| `syn_empty_500_batch` | 1.794 | 1.855 | 1.850 | **1.850** | 3.52 M | 5.17 M | 6.92 M | 1.97 | 8.9 K | 164 |
| `syn_headers_200_batch` | 17.757 | 17.743 | 17.743 | **17.743** | 86.60 M | 9.11 M | 512.66 M | 5.92 | 55.6 K | 348 |
| `ctest_220_perproc` | 56.389 | 57.006 | 56.956 | **56.956** | 96.25 M | 188.78 M | 191.94 M | 1.99 | 865.9 K | 35159 |
| `ctest_220_batch` | 5.409 | 5.369 | 5.361 | **5.369** | 16.55 M | 10.43 M | 48.61 M | 2.94 | 159.0 K | 486 |
| `lua_33_perproc` | 35.505 | 35.582 | 35.705 | **35.582** | 124.51 M | 64.48 M | 252.90 M | 2.03 | 1786.3 K | 9829 |
| `lua_33_batch` | 13.961 | 13.890 | 14.019 | **13.961** | 63.54 M | 10.98 M | 150.37 M | 2.37 | 917.8 K | 671 |
| `musl_1336_perproc` | 539.659 | 542.072 | 542.009 | **542.009** | 975.73 M | 1792.56 M | 2385.37 M | 2.44 | 7746.5 K | 305418 |
| `musl_1336_batch` | 67.574 | 67.406 | 67.952 | **67.574** | 325.34 M | 42.66 M | 1159.08 M | 3.56 | 2503.4 K | 1018 |

## 4. Warm Stage Breakdowns (`buster-wf`, `p0`)

Raw receipt: [`m0_warm_breakdowns.txt`](m0_warm_breakdowns.txt).

| Corpus | Warm total (ms) | read | lex | intern | pp | struct | lower+enc | elf+write |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 10.386 | 0.187 | 2.059 | 0.906 | 1.313 | 0.052 | 5.685 | 0.138 |
| `raddbg_main.c` | 41.701 | 0.008 | 6.594 | 4.670 | 9.058 | 0.544 | 19.413 | 1.163 |
| `raddbg-assets.c` | 1.606 | 0.115 | 0.392 | 0.734 | 0.016 | 0.189 | 0.069 | 0.063 |
| `syn_macros_heavy.c` | 54.103 | 0.090 | 0.571 | 0.934 | 41.432 | 0.413 | 9.919 | 0.600 |
| `lua_33` (batch) | 10.734 | 0.094 | 2.240 | 0.508 | 4.121 | 0.040 | 3.083 | 0.034 |
| `syn_headers_200` (batch) | 15.667 | 0.266 | 0.320 | 0.112 | 3.102 | 0.279 | 10.731 | 0.021 |
| `musl_1336` (batch) | 60.324 | 2.111 | 18.511 | 3.317 | 12.824 | 0.390 | 16.407 | 0.252 |

## 5. Non-Multiplexed Per-Stage Hardware Counters (`--perf-stages`)

Three separate Linux `perf_event_open` passes (`<= 4` hardware events/pass; `min_running = 100.00%` on every stage and every pass), plus an uninstrumented reference pass. Raw receipts:
- [`perf_stages_sqlite3.txt`](perf_stages_sqlite3.txt)
- [`perf_stages_raddbg_main.txt`](perf_stages_raddbg_main.txt)
- [`perf_stages_raddbg_assets.txt`](perf_stages_raddbg_assets.txt)
- [`perf_stages_syn_macros_heavy.txt`](perf_stages_syn_macros_heavy.txt)

### `sqlite3.c` (uninstrumented ref: 55.384 M cyc, 113.615 M insns, IPC 2.05, 858.0 K BMiss; stage sum `+1.78%`)

| Stage | Cycles (M) | Insns (M) | IPC | BMiss (K) | L1D miss (K) | L1I miss (K) | OC miss (M) | FE noop (M) | BE stall (M) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `LEX` | 11.189 | 20.307 | 1.81 | 168.79 | 135.48 | 63.07 | 1.241 | 37.999 | 13.229 |
| `INTERN` | 5.050 | 15.846 | 3.14 | 47.39 | 279.29 | 21.62 | 0.481 | 11.911 | 8.500 |
| `PP` | 7.274 | 16.707 | 2.30 | 103.31 | 275.90 | 41.69 | 0.892 | 24.864 | 8.401 |
| `STRUCT` | 0.287 | 1.085 | 3.79 | 0.12 | 47.15 | 0.22 | 0.004 | 0.088 | 1.078 |
| `FILE_SCOPE` | 3.497 | 9.866 | 2.82 | 44.77 | 45.72 | 45.81 | 0.680 | 14.215 | 1.988 |
| `FUNC_BODY` | **27.062** | 44.775 | 1.65 | **477.37** | 171.59 | **908.40** | **7.399** | **152.460** | 4.161 |
| `ENCODE` | 1.783 | 5.355 | 3.00 | 22.67 | 92.98 | 3.41 | 0.064 | 3.245 | 1.570 |
| `ELF_WRITE` | 0.222 | 0.598 | 2.69 | 2.74 | 18.88 | 0.07 | 0.004 | 0.480 | 0.326 |

`FUNC_BODY` alone accounts for `27.062 M / 549,647` = **49.2 cycles/body-token**, `0.87` branch mispredicts/body-token, and `13.5` op-cache misses/body-token.

### `raddbg_main.c` (uninstrumented ref: 219.846 M cyc, 776.364 M insns, IPC 3.53, 1799.5 K BMiss; stage sum `+0.36%`)

| Stage | Cycles (M) | Insns (M) | IPC | BMiss (K) | L1D miss (K) | L1I miss (K) | OC miss (M) | FE noop (M) | BE stall (M) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `LEX` | 31.048 | 86.072 | 2.77 | 258.47 | 1392.33 | 137.36 | 2.938 | 70.993 | 68.948 |
| `INTERN` | 25.770 | 102.022 | 3.96 | 141.11 | 2049.91 | 68.47 | 1.762 | 37.976 | 52.268 |
| `PP` | 50.038 | 202.795 | 4.05 | 381.75 | 1782.79 | 171.70 | 4.132 | 102.624 | 90.224 |
| `STRUCT` | 3.021 | 11.556 | 3.82 | 0.80 | 479.25 | 1.99 | 0.023 | 0.623 | 11.529 |
| `FILE_SCOPE` | 25.489 | 143.940 | 5.65 | 123.09 | 551.62 | 73.96 | 2.318 | 43.908 | 24.946 |
| `FUNC_BODY` | **77.307** | 206.503 | 2.67 | **868.31** | 725.33 | **1950.58** | **18.538** | **350.116** | 42.646 |
| `ENCODE` | 6.776 | 23.497 | 3.47 | 58.55 | 307.22 | 19.67 | 0.409 | 12.088 | 7.886 |
| `ELF_WRITE` | 1.185 | 2.115 | 1.79 | 7.69 | 129.83 | 0.23 | 0.016 | 1.188 | 5.160 |

## 6. M0 Census & Recorded `WFR1` Trace Provenance

Raw census receipts: `census_{sqlite3,raddbg_main,rad5,lua33,musl1336}.{txt,json}`.

| Corpus | Units | Funcs | Body toks | `<=64`-tok slices | Events | Cold records | Macro stops | Directives |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 1 | 2,602 | 549,647 | **98.2%** | 61,719 | 913 (**1.48%**) | 27,209 | 13,898 |
| `raddbg_main.c` | 1 | 3,477 | 1,669,559 | **73.0%** | 177,296 | 14,057 (**7.93%**) | 299,094 | 39,216 |
| `rad5` (5 unity) | 5 | 9,760 | 3,409,059 | **75.9%** | 367,380 | 26,927 (**7.33%**) | 337,382 | 52,510 |
| `lua33` | 33 | 1,088 | 195,393 | **78.5%** | 22,145 | 507 (**2.29%**) | 12,010 | 18,141 |
| `musl1336` | 1,336 | 2,924 | 296,282 | **93.8%** | 37,520 | 8,391 (**22.36%**) | 42,149 | 240,541 |

Binary `WFR1` recordings are kept out of `buster-performance` per size limits; SHA-256 hashes (reproducible via `./buster-wf --census --record <out.wfr> --no-write ...` at commit `4c2484d6b`):

- `sqlite3.wfr` (6.8 MB): `ff4ff7a8b9da18dd1d7dd95bd55b62b0a063f5bcb65ebf4090859a972c1c8cb9`
- `raddbg_main.wfr` (19 MB): `4d07658186d4c60a2db30aec9e50007836adfe394f51e6e6b997979da78e990d`
- `rad5.wfr` (40 MB): `6a18bc848c062c89f16d80c1abadb03ebffeebef35bede5a6e1f3f96fa46d41b`
- `lua33.wfr` (3.4 MB): `3bc7fdf548867001abdc8331a54bec77927dc6657cc0668083b3ed2562eff886`
- `musl1336.wfr` (16 MB): `3ae80142c64f9a90dc18e7db4810c893e7e5f7bae27f506af40017a0d3f51c5c`

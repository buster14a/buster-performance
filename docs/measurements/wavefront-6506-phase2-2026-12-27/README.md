# Wavefront `#6506` Phase 2 — 9700X Qualification Record (2026-12-27)

Measurement record for **buster14a/buster#6506** Phase 2: zero-copy single-tile lazy storage (`BUSTER_WF_INL_IN_TILE` / `BUSTER_WF_LAZY_IN_TILE_BIT`), `O(live)` deferred-inline emission backed by a compact `uint16_t` hash table in dead pre-populated `tile->buf1_data`, 64-entry CRC32 inline-streak table with `qfn_count` flush guard, 2x CRC32 `wf_fs_tail_effect` hash, branchless unmasked ZMM tail in `wf_inl_store_body_packed_cold`, and 64-wide AVX-512 `wf_pragma_in_braces_cold`.

- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, pinned core 2, under `exclusive.sh`)
- **Toolchain:** staged CI Clang `23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `BUSTER_HOST_ARCH=znver5`
- **Base commit:** `afae25a2cfdcaa8aee6354ef988c7c01085ee021` (tree `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`)
- **Head commit:** `8d8f423dd0e92c02635dc1860999a27b465b412f` (tree `ad929a6338dda2636bdf9610fac0f1253d6ba88c`)
- **Correctness & Object Parity:** `wf_gates` passed across `build,self,tile,ctest,sqlite,lua,musl,rad,skip,opt,cxx,calls,san,v3` and `objcheck --parent-cc ... --parent-opt ...` (**1,837 / 1,837 objects byte-for-byte identical at `-O0` and `-O2`** vs `afae25a2c`).

## 1. Official 8x8 `buster-cc` (`-O0`) Sweep (`956821c763bd90e3`)

Raw samples, manifest, run log, and table: [`cc/`](cc/).

`buster-cc`, head `8d8f423dd` over its base `afae25a2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `956821c763bd90e3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 (15 rounds) | 1.0011 (15 rounds) | 1.0007 (15 rounds) | 0.9863 (17 rounds) | 0.9987 (15 rounds) | 1.0000 (15 rounds) | 1.0016 (15 rounds) | 0.9981 (15 rounds) | **0.9986** | 1.0023 | 1.0026 | 5.72% |
| shell | 0.9993 (15 rounds) | 1.0041 (17 rounds) | 0.9991 (17 rounds) | 1.0028 (17 rounds) | 1.0020 (17 rounds) | 1.0048 (17 rounds) | 0.9981 (17 rounds) | 1.0034 (17 rounds) | **1.0017** | 1.0048 | 1.0031 | 0.73% |
| lua33 | 0.9945 (15 rounds) | 0.9923 (17 rounds) | 0.9975 (15 rounds) | 1.0002 (15 rounds) | 0.9927 (15 rounds) | 1.0003 (15 rounds) | 1.0014 (15 rounds) | 0.9962 (17 rounds) | **0.9969** | 1.0014 | 1.0002 | 0.66% |
| musl1336 | 0.9989 (15 rounds) | 0.9980 (15 rounds) | 1.0045 (15 rounds) | 0.9997 (17 rounds) | 0.9969 (15 rounds) | 0.9969 (15 rounds) | 0.9963 (15 rounds) | 1.0004 (15 rounds) | **0.9990** | 1.0045 | 1.0013 | 0.91% |
| ctest220 | 1.0022 (23 rounds) | 0.9916 (21 rounds) | 1.0040 (17 rounds) | 1.0012 (17 rounds) | 0.9895 | 1.0024 (21 rounds) | 1.0007 (17 rounds) | 0.9923 (21 rounds) | **0.9980** | 1.0040 | 0.9985 | 1.69% |
| raddbg | 0.9973 (15 rounds) | 0.9971 (15 rounds) | 0.9964 (15 rounds) | 0.9970 (15 rounds) | 0.9982 (15 rounds) | 0.9945 (15 rounds) | 0.9936 (15 rounds) | 0.9972 (15 rounds) | **0.9964** | 0.9982 | 1.0007 | 1.03% |
| radbin | 0.9981 (21 rounds) | 0.9939 (21 rounds) | 0.9958 (21 rounds) | 0.9938 (21 rounds) | 0.9948 (23 rounds) | 0.9960 (21 rounds) | 0.9981 (23 rounds) | 0.9970 (21 rounds) | **0.9959** | 0.9981 | 0.9993 | 0.80% |
| lnk | 1.0039 (21 rounds) | 0.9978 (21 rounds) | 0.9988 (21 rounds) | 1.0015 (19 rounds) | 1.0045 (21 rounds) | 1.0014 (19 rounds) | 0.9996 (21 rounds) | 1.0018 (19 rounds) | **1.0012** | 1.0045 | 0.9986 | 0.92% |

Within the 1% gate: the slowest placement reads `1.0048` (64/64 cells passed).

## 2. Official 8x8 `buster-opt -O2` Sweep (`49de802e9c4b0725`)

Raw samples, manifest, run log, and table: [`opt/`](opt/).

`buster-opt -O2`, head `8d8f423dd` over its base `afae25a2c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `49de802e9c4b0725`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (15 rounds) | 1.0022 (15 rounds) | 1.0024 (15 rounds) | 1.0004 (13 rounds) | 1.0013 (15 rounds) | 0.9987 (15 rounds) | 1.0093 | 1.0011 (15 rounds) | **1.0019** | 1.0093 | 1.0009 | 0.93% |
| shell | 1.0001 (15 rounds) | 1.0027 (15 rounds) | 1.0018 (17 rounds) | 0.9990 (15 rounds) | 0.9991 (17 rounds) | 0.9949 (15 rounds) | 1.0074 | 1.0006 (17 rounds) | **1.0007** | 1.0074 | 1.0000 | 0.50% |
| lua33 | 0.9967 (15 rounds) | 1.0021 (15 rounds) | 1.0035 (15 rounds) | 0.9987 (15 rounds) | 0.9985 (13 rounds) | 1.0041 (15 rounds) | 0.9964 (15 rounds) | 0.9979 (15 rounds) | **0.9997** | 1.0041 | 1.0002 | 1.37% |
| musl1336 | 1.0006 (17 rounds) | 1.0075 | 0.9875 (17 rounds) | 0.9839 (15 rounds) | 0.9952 (15 rounds) | 0.9993 (17 rounds) | 0.9942 (17 rounds) | 0.9954 (17 rounds) | **0.9954** | 1.0075 | 0.9980 | 7.44% |
| ctest220 | 0.9979 (19 rounds) | 1.0007 (19 rounds) | 1.0004 (19 rounds) | 0.9928 (19 rounds) | 0.9928 (19 rounds) | 0.9956 (17 rounds) | 1.0044 (21 rounds) | 1.0018 (19 rounds) | **0.9983** | 1.0044 | 1.0019 | 1.14% |
| raddbg | 0.9968 (15 rounds) | 0.9975 (15 rounds) | 1.0002 (13 rounds) | 0.9964 (15 rounds) | 0.9996 (15 rounds) | 1.0007 (15 rounds) | 0.9982 (17 rounds) | 0.9981 (15 rounds) | **0.9984** | 1.0007 | 0.9997 | 0.70% |
| radbin | 0.9940 (15 rounds) | 1.0020 (15 rounds) | 1.0008 (15 rounds) | 0.9937 (17 rounds) | 0.9949 (15 rounds) | 0.9987 (15 rounds) | 0.9969 (17 rounds) | 1.0015 (17 rounds) | **0.9978** | 1.0020 | 0.9999 | 0.70% |
| lnk | 0.9967 (15 rounds) | 1.0033 (17 rounds) | 1.0011 (15 rounds) | 0.9969 (15 rounds) | 0.9975 (19 rounds) | 1.0005 (13 rounds) | 0.9970 (19 rounds) | 0.9996 (19 rounds) | **0.9991** | 1.0033 | 0.9997 | 0.58% |

Within the 1% gate: the slowest placement reads `1.0093` (64/64 cells passed).

## 3. Hardware Counters: `--perf-stages 5` and 5x Cold `perf stat` + `ru_maxrss`

Raw outputs: [`perf_stages/perf_stages_5x.txt`](perf_stages/perf_stages_5x.txt) and [`perf_stages/cold_perf_stat_5x_rss.txt`](perf_stages/cold_perf_stat_5x_rss.txt).

### `--perf-stages 5` (`buster-wf` trace build, `afae25a2c` -> `8d8f423dd`)

| Corpus | `FILE_SCOPE` cycles (M) | `FILE_SCOPE` insns (M) | `FILE_SCOPE` branches (M) | `FILE_SCOPE` L1I misses (K) | `FUNC_BODY` insns (M) | `SUM_STAGES` cycles (M) |
| --- | --- | --- | --- | --- | --- | --- |
| `raddbg` | `17.723 -> 17.125` (`-3.37%`) | `76.089 -> 72.292` (`-4.99%`) | `13.292 -> 11.841` (`-10.92%`) | `71.64 -> 65.31` (`-8.8%`) | `176.515 -> 176.543` | `159.130 -> 157.149` (`-1.24%`) |
| `radbin` | `4.107 -> 3.893` (`-5.21%`) | `14.517 -> 13.140` (`-9.49%`) | `2.586 -> 2.043` (`-21.00%`) | `25.43 -> 22.01` (`-13.4%`) | `40.511 -> 40.523` | `46.740 -> 46.259` (`-1.03%`) |
| `lnk` | `4.385 -> 4.233` (`-3.47%`) | `14.498 -> 13.429` (`-7.37%`) | `2.491 -> 2.070` (`-16.90%`) | `31.25 -> 25.90` (`-17.1%`) | `62.513 -> 62.531` | `59.725 -> 59.201` (`-0.88%`) |
| `sqlite3` | `2.186 -> 2.197` (`+0.50%`) | `6.083 -> 6.144` (`+1.00%`) | `0.928 -> 0.938` | `19.86 -> 15.25` (`-23.2%`) | `49.543 -> 49.545` | `46.140 -> 45.702` (`-0.95%`) |
| `shell` | `0.848 -> 0.853` (`+0.59%`) | `2.238 -> 2.263` (`+1.12%`) | `0.355 -> 0.359` | `9.84 -> 7.51` (`-23.7%`) | `15.693 -> 15.694` | `15.890 -> 15.760` (`-0.82%`) |

### 5x Cold `perf stat` + Exact `ru_maxrss` (`buster-cc+0`: `5530158caae6a694` -> `ef39d53281037f9d`)

| Corpus | Total cycles (M) | User insns | Minor faults | Max RSS (MiB) |
| --- | --- | --- | --- | --- |
| `raddbg` | `189.30 -> 189.21` (`-0.04%`) | `-0.94%` | `1175 -> 1176` | `70.9 -> 70.9` (`+0.1`) |
| `radbin` | `54.83 -> 55.25` (`+0.76%`, p0 only) | `-1.62%` | `350 -> 352` | `25.4 -> 27.3` (`+1.9`, THP boundary) |
| `lnk` | `71.00 -> 71.20` (`+0.28%`, p0 only) | `-0.92%` | `359 -> 361` | `28.8 -> 28.8` (`0.0`) |
| `musl1336` | `141.50 -> 141.35` (`-0.11%`) | `-0.38%` | `686 -> 688` | `31.9 -> 31.9` (`0.0`) |
| `musl1336_nc` | `224.28 -> 221.24` (`-1.35%`) | `-0.67%` | `2849 -> 2850` | `24.1 -> 24.1` (`0.0`) |
| `lua33` | `43.50 -> 43.15` (`-0.82%`) | `-0.06%` | `513 -> 515` | `16.3 -> 16.3` (`0.0`) |
| `ctest220` | `14.85 -> 15.00` (`+0.97%`, p0 only) | `+0.10%` | `346 -> 348` | `16.3 -> 16.3` (`0.0`) |
| `sqlite3` | `50.72 -> 50.96` (`+0.47%`, p0 only) | `+0.08%` | `311 -> 314` | `22.7 -> 22.3` (`-0.4`) |
| `shell` | `19.02 -> 19.12` (`+0.50%`, p0 only) | `+0.08%` | `181 -> 183` | `16.3 -> 16.3` (`0.0`) |

(Single-placement `p0` cycle deltas reflect code-alignment variation; see Sections 1 and 2 for the 8-placement sweep means.)

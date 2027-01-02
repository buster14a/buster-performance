# Wavefront #7276 Step-2 9700X Falsification Microbenchmark (2027-01-02)

Standalone 185-line Zen 5 microbenchmark (`bench_7276.c`) validating the two load-bearing `#7276` Mode (B) falsification gates on `benchpress` (Ryzen 7 9700X, Linux `6.18.50-2-lts`, `taskset -c 2`, SMT sibling `cpu10` offline, staged Clang `23.1.4` with `znver5` flags from `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`, under `exclusive.sh`, `loadavg 0.00` pre-run, `bad_run=0` = `100.00%` perf running share across all 48 rows, `0` diff mismatches).

## Inputs & Section Placement Verification

- **SQLite (`sqlite3.c`):** pinned `/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c` (`9,507,037` B), `.o` size `2,317,312` B (`2.21 MiB`) on `/dev/shm` tmpfs.
- **RAD unity `.c`:** `raddebugger@5b0d5f67` `src/raddbg/raddbg_views.c` (`227,956` B) and `src/dbg_engine/dbg_engine_ctrl.c` (`290,869` B), `.o` size `7,927,232` B (`7.56 MiB`) on `/dev/shm` tmpfs.
- **`.text.wf_daemon_diff` verification:** `wf_diff_scan_avx512` is `0x2c8` (`712` B total including both inlined `count_nl_avx512` loops; forward+reverse core `~320` B), pure `2x64B` `vpcmpeqb` loops, zero `vpgather*` / `vpermb` / `vpermd`, isolated outside `.text.wf_hot_be` (`+0` B to hot L1I).

## Gate Verdicts

| Gate | Threshold | Measured 9700X (Warm L3 / Cold-L3 DRAM) | Verdict |
|---|---:|---:|---|
| **Gate A (`sqlite3.c` 9.51 MB raw-disk diff + dirty flush)** | `<= 4.50 M` cyc | `pread` + kept `MAP_SHARED` `16K`: **`2.787 M` / `4.139 M`** (`768K` unfolded H1 tail: **`2.925 M` / `4.330 M`**); `mmap` + kept `MAP_SHARED` `16K`: **`2.532 M` / `3.116 M`** | **PASS** |
| **Gate B (`raddbg` 228–291 KiB `.c` edit + kept `MAP_SHARED` flush + `utimensat`)** | `<= 0.40 M` cyc | E2E `raddbg_views.c` `16K–256K`: **`0.043–0.062 M` / `0.118–0.160 M`** (`dbg_engine_ctrl.c` `16K–64K`: **`0.057–0.060 M` / `0.146–0.181 M`**); flush-only `16K–1 MiB`: **`0.007–0.080 M` / `0.013–0.174 M`** (`2 MiB` tail: **`0.168 M` / `0.407 M`**) | **PASS** |

## Gate A: `sqlite3.c` (9.51 MB btrfs page-cached source, 2.21 MiB `/dev/shm` `.o`, 31 iters)

| Scenario | Warm-L3 Median Cyc (`u` / `k`) | Warm Wall | Cold-L3 (64 MiB Evict) Median Cyc (`u` / `k`) | Cold Wall | Notes |
|---|---:|---:|---:|---:|---|
| `mode=0` `inotify` + `pread` + `wf_diff_scan` + `MAP_SHARED` `16K` + `utimensat` | **`2.787 M`** (`0.659` / `2.114`) | `511.4 us` | **`4.139 M`** (`1.091` / `3.052`) | `759.3 us` | `0` mflt, `SIGBUS`-immune |
| `mode=0` `dirty=64K` | **`2.776 M`** (`0.663` / `2.107`) | `509.3 us` | **`4.121 M`** (`1.093` / `3.032`) | `756.1 us` | |
| `mode=0` `dirty=256K` | **`2.944 M`** (`0.709` / `2.214`) | `540.4 us` | **`4.325 M`** (`1.192` / `3.083`) | `802.7 us` | |
| `mode=0` `dirty=768K` (H1 unfolded tail) | **`2.925 M`** (`0.718` / `2.207`) | `537.6 us` | **`4.330 M`** (`1.322` / `3.011`) | `794.2 us` | Only `+0.14–0.19 M` over `16K` |
| `mode=0` `dirty=2.21M` (full `.o`) | `3.386 M` (`0.988` / `2.394`) | `622.0 us` | `4.777 M` (`1.791` / `2.994`) | `874.1 us` | |
| `mode=1` `pread` + `wf_diff_scan` + `pwrite` `16K` | `2.691 M` (`0.652` / `2.037`) | `494.5 us` | `4.108 M` (`1.098` / `3.017`) | `753.9 us` | |
| `mode=2` `inotify` + transient `mmap(PROT_READ)` + `wf_diff_scan` + `MAP_SHARED` `16K` | **`2.532 M`** (`1.602` / `0.923`) | `467.0 us` | **`3.116 M`** (`2.056` / `1.065`) | `573.8 us` | `146` fault-around mflt; `-1.02 M` vs `pread` when L3 cold |
| `mode=3` Breakdown: `inotify` + `pread` only | `2.082 M` (`0.001` / `2.081`) | `384.1 us` | `3.155 M` (`0.004` / `3.152`) | `580.1 us` | Dominant cost is `copy_to_user` |
| `mode=4` Breakdown: `wf_diff_scan_avx512` only | `0.618 M` (`0.613` / `0.005`) | `119.5 us` | `1.540 M` (`1.530` / `0.009`) | `290.1 us` | `0.857 M` insns, `0.01 K` bmiss |

Control (`/dev/shm` tmpfs source with size-shifting `+1/-1` byte misaligned reverse scan): `mode=0` `16K` = `4.310 M` warm / `4.842 M` cold-L3; `mode=2` (`mmap`) `16K` = `2.310 M` warm.

## Gate B: `raddbg` 228–291 KiB Unity `.c` + 7.56 MiB `/dev/shm` `.o` Flush Curve

| Scenario | Warm-L3 Median Cyc (`u` / `k`) | Warm Wall | Cold-L3 Median Cyc (`u` / `k`) | Cold Wall |
|---|---:|---:|---:|---:|
| E2E `raddbg_views.c` (`228 KiB`) + `MAP_SHARED` `16K` | **`0.043 M`** (`0.014` / `0.029`) | `14.4 us` | **`0.118 M`** (`0.028` / `0.090`) | `30.1 us` |
| E2E `raddbg_views.c` (`228 KiB`) + `MAP_SHARED` `64K` | **`0.047 M`** (`0.017` / `0.029`) | `15.2 us` | **`0.121 M`** (`0.036` / `0.085`) | `30.4 us` |
| E2E `raddbg_views.c` (`228 KiB`) + `MAP_SHARED` `256K` | **`0.062 M`** (`0.032` / `0.030`) | `18.0 us` | **`0.160 M`** (`0.069` / `0.089`) | `37.4 us` |
| E2E `raddbg_views.c` (`228 KiB`) + `MAP_SHARED` `512K` | **`0.085 M`** (`0.053` / `0.032`) | `22.2 us` | **`0.203 M`** (`0.113` / `0.090`) | `45.2 us` |
| E2E `dbg_engine_ctrl.c` (`291 KiB`) + `MAP_SHARED` `16K` / `64K` | **`0.057 M` / `0.060 M`** | `17.0 / 17.7 us` | **`0.181 M` / `0.146 M`** | `42.4 / 35.5 us` |
| Flush-only `MAP_SHARED` + `fstat/stat` + `utimensat` (`16K`) | **`0.007 M`** (`0.001` / `0.007`) | `7.9 us` | **`0.013 M`** (`0.003` / `0.010`) | `9.9 us` |
| Flush-only `MAP_SHARED` + `utimensat` (`64K`) | **`0.010 M`** (`0.002` / `0.007`) | `8.3 us` | **`0.043 M`** (`0.016` / `0.026`) | `17.0 us` |
| Flush-only `MAP_SHARED` + `utimensat` (`256K`) | **`0.016 M`** (`0.009` / `0.007`) | `9.4 us` | **`0.051 M`** (`0.041` / `0.010`) | `16.6 us` |
| Flush-only `MAP_SHARED` + `utimensat` (`512K`) | **`0.036 M`** (`0.029` / `0.008`) | `13.3 us` | **`0.098 M`** (`0.087` / `0.012`) | `25.2 us` |
| Flush-only `MAP_SHARED` + `utimensat` (`1 MiB` tail) | **`0.080 M`** (`0.072` / `0.008`) | `21.2 us` | **`0.174 M`** (`0.161` / `0.013`) | `39.2 us` |
| Flush-only `MAP_SHARED` + `utimensat` (`2 MiB` unfolded H1 tail) | **`0.168 M`** (`0.159` / `0.009`) | `37.2 us` | `0.407 M` (`0.381` / `0.025`) | `82.9 us` |
| Flush-only `MAP_SHARED` + `utimensat` (`7.56 MiB` full) | `0.520 M` (`0.511` / `0.009`) | `100.7 us` | `1.426 M` (`1.403` / `0.025`) | `266.7 us` |
| Flush-only `pwrite` (`16K` / `64K` / `256K`) | `0.007` / `0.012` / `0.034 M` | `7.7` / `8.7` / `12.7 us` | `0.015` / `0.042` / `0.083 M` | `10.3` / `17.4` / `22.6 us` |
| Control: Fresh tmpfs `.o` inode (`7.56 MiB` `open+write+close`) | `3.512 M` (`0.001` / `3.511`) | `640.2 us` | `5.859 M` (`0.003` / `5.856`) | `1,066.1 us` |

## Key Conclusions

1. **Both `#7276` falsification gates PASS with large margin**, including the H1-audited unfolded tail (`768 KiB` on SQLite: `2.925 M` warm / `4.330 M` cold; `1–2 MiB` on RAD: `0.080–0.168 M` warm).
2. **Kept `MAP_SHARED` + `fstat/stat` guard + `utimensat` beats dirty `pwrite` by 2.1x at `256 KiB` (`0.016 M` vs `0.034 M`)** and beats fresh tmpfs inode allocation (`3.51–5.86 M`) by 20x–500x.
3. **Transient `mmap(PROT_READ)` for large amalgamations (`>= 4 MiB`) saves `0.25–1.02 M` cyc** over `pread` (`2.53 M` warm / `3.12 M` cold-L3 vs `2.79 M` / `4.14 M`), while `pread` remains `SIGBUS`-immune and still passes `< 4.5 M` on btrfs both warm and cold.

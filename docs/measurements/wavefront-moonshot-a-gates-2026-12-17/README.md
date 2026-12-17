# Moonshot A (Sub-10 ms Full musl Zero-Disk Pipeline) Hardware Gate & Build-Graph Replay Campaign

- **Compiler revision:** `buster14a/buster` stock `main` at [`bbaa943b`](https://github.com/buster14a/buster/tree/bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d) (**zero** production code changes)
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, CI Clang `23.1.4`, `llvm-ar 23.1.1`, GNU `ar 2.47`, GNU Make `4.4.1`, `perf 7.2.9-1`), every measurement under `/var/lib/buster-9700x/lock` via `exclusive.sh`
- **Issues covered:** [`#5228`](https://github.com/buster14a/buster/issues/5228) (cross-linked [`#5268`](https://github.com/buster14a/buster/issues/5268)), [`#5259`](https://github.com/buster14a/buster/issues/5259), [`#5307`](https://github.com/buster14a/buster/issues/5307) (parent [`#4961`](https://github.com/buster14a/buster/issues/4961), roadmap [`#5219`](https://github.com/buster14a/buster/issues/5219))
- **Prior baselines replicated:** [`wavefront-5299-review-2026-12-17`](../wavefront-5299-review-2026-12-17/README.md) (GPT-6), [`wavefront-4961-ceiling-review-2026-12-17`](../wavefront-4961-ceiling-review-2026-12-17/README.md) (Fable), [`wavefront-4961-claude-review-2026-12-17`](../wavefront-4961-claude-review-2026-12-17/README.md) (Claude)

---

## Executive Verdicts

| Sub-Gate | Issue | Question Tested | Headline 9700X Measurement | Verdict |
|---|---|---|---|---|
| **2A** | `#5228` (+ `#5268`) | Third arm (`buster-wf --no-write`) writer budget against locked `llvm-ar` 20% gate (`<= 29.806 ms` musl, `<= 11.180 ms` Lua) | `musl 1,336`: `wf_new 28.774 -> wf_over 26.914 -> wf_nowrite 25.049 ms` (`-3.653 ms`, `-16.50 M` kCyc, `-5,344` syscalls); writer budget **`+4.757 ms`** direct / **`+5.102 ms`** calibrated `wf-cc` vs **`0.225 ms`** single-file `3.64 MB` tmpfs write floor (**`22.7×`** I/O headroom). `Lua 33`: **`+1.695 to +2.093 ms`** budget vs **`0.043 ms`** floor (**`48.7×`** I/O headroom). | **GO** |
| **2B** | `#5259` | Zero-code SMT-2 hardware gate (`par/parrun.c` + `parrun_list.c`, read-only host config `online=0-9,11-15`, `offline=10`, `smt/active=1`) | **Split regime:** (1) Unshared whole-engine batch splits (`#5268`): **NO-GO** even with `THP=off` (`musl`: `7T 8.023 -> 14T 8.965 ms` `-10.5%`, `8T 8.205 -> 15T 12.410 ms` `-33.9%`; `Lua`: `7T 4.351 -> 14T 5.927 ms` `-26.6%`). (2) FE-bound `FUNC_BODY` (`#5226`+`#5259`): **VALIDATED GO** on `sqlite3.c` (**`+36.4%`** 1-core `{0,8}`, **`+26.0%`** 7-core `THP=off`) and `raddbg_main.c` (**`+26.5%`** 1-core, **`+19.3%`** 7-core `THP=off`). | **SPLIT: NO-GO for `#5268` unshared engines / GO for `#5226`+`#5259` shared-memory `FUNC_BODY`** |
| **2C** | `#5307` | Real GNU Make clean & incremental build-graph replay + 9700X window sweep (`W in {1, 4, 16, 64, all}`) | Measured 9700X clean `musl 1,336`: `W=1 307.2 ms -> W=16 77.8 ms (3.95×) -> W=64 42.2 ms (7.28×) -> W=all 25.5 ms (12.03×)` bare, **`28.4 ms (11.19×)`** with manifest+`#5301` depfiles; upstream 5-cohort `W=all` **`30.2 ms (10.55×)`**. Real GNU Make 4.4.1 `$?` stamp: **`8.15×`** musl (`405.5 -> 49.8 ms`), **`3.00×`** Lua (`28.3 -> 9.44 ms`), **`0` artificial delay** on 1-file edits (`+3 µs` musl, `+10 µs` Lua). Beats `#5249` warm server by **`~2×`** on clean/header-edit musl (`30.2 ms` vs `~59.8 ms` optimistic). | **GO** (requires `#5301` depfiles + GNU Make `$(file >>manifest)` for `.h` edits & 43 subdirs) |

---

## Sub-Gate 2A — `#5228` Third Arm (`buster-wf --no-write`) on `musl 1,336` and `Lua 33`

### Protocol & Parity
- Replicates GPT-6's [`wall.sh`](../wavefront-5299-review-2026-12-17/wall.sh) / [`extra.sh`](../wavefront-5299-review-2026-12-17/extra.sh) fixture on `benchpress` CPU 2 (`sibling10_online=0`, tmpfs `/dev/shm`, `LC_ALL=C` sorted inputs, 7 timed rounds after round-0 warm-up, alternating arm and archiver order).
- Because stock `buster-wf-cc` (`wf_cc.c`, static, `BUSTER_WF_INIT_BATCH`, `wf_cc_start`) has no `--no-write` flag while stock `buster-wf` (`wf_driver.c`, dynamic, `-lm`) supports `--no-write`, we timed **both** drivers adjacently:
  1. `buster-wf`: `wf_new` (fresh empty tmpfs dir) + `llvm-ar rcsD` + GNU `ar rcsD`, `wf_over` (overwrite existing `.o` in place), and `wf_nowrite` (`--no-write`, verified 0 files written).
  2. `buster-wf-cc`: `cc_new` + `llvm-ar rcsD` + GNU `ar rcsD`, and `cc_over` (replicating GPT-6's exact production baseline at `bbaa943b`).
- Separate `perf stat -x, -e cycles:u,cycles:k,minor-faults` pass across all arms (`336/336` event rows at `100.00%` running share; `0` multiplexing warnings), plus `strace -f -c` on `musl 1,336` and a 21-rep single-file tmpfs write-floor microbenchmark (`686,132 B` and `3,638,584 B`).
- **Byte-for-byte parity:** `buster-wf` and `buster-wf-cc` emit identical `.o` files (`Lua 33`: `677,912 B`, `a1637594d5d2b46c...`; `musl 1,336`: `3,524,496 B`, `325beb39709a6eda...`), and `llvm-ar rcsD` == GNU `ar rcsD` (`Lua`: `686,132 B`, `ca8091065c22c00a...`; `musl`: `3,638,584 B`, `ad038d600a26c7bf...` — identical to GPT-6's record).

### Measured 9700X Results (`rounds 1..7`, `n=7` medians & quartiles)

#### `musl 1,336` (3,524,496 B objects -> 3,638,584 B `.a`)

| Arm | Median Wall (ms) | Q1..Q3 (ms) | User Cyc (M) | Kernel Cyc (M) | Total Cyc (M) | Minor Flt (perf / rusage) | Peak RSS (KiB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `wf_new` (`buster-wf`, fresh tmpfs) | **28.774** | 28.621 .. 28.800 | 116.707 | **37.162** | 153.982 | 696 / 748 | 36,324 |
| `wf_over` (`buster-wf`, overwrite) | **26.914** | 26.860 .. 27.109 | 114.646 | **30.234** | 144.290 | 696 / 748 | 36,268 |
| **`wf_nowrite` (`buster-wf --no-write`)** | **25.049** | 24.965 .. 25.128 | 113.200 | **20.662** | 133.862 | 694 / 746 | 36,136 |
| `llvm-ar rcsD` (after `wf_new` / `cc_new`) | **9.103 / 9.183** | 9.031 .. 9.200 | 26.105 | 17.813 | 43.739 | 2,263 / 2,289 | 38,352 |
| GNU `ar rcsD` (after `wf_new` / `cc_new`) | **84.514 / 84.639** | 81.891 .. 87.233 | 263.631 | 189.247 | 452.878 | 21,236 / 21,262 | 63,088 |
| `cc_new` (`buster-wf-cc`, fresh tmpfs) | **28.356** | 28.293 .. 28.510 | 116.887 | **36.012** | 152.659 | 651 / 703 | 32,636 |
| `cc_over` (`buster-wf-cc`, overwrite) | **26.595** | 26.524 .. 26.691 | 113.875 | **29.032** | 142.781 | 653 / 702 | 32,636 |

- **Per-round sums (`musl 1,336`):**
  - `wf_new + llvm-ar`: **`37.750 ms`** (`Q1..Q3: 37.724..38.170 ms`) → adjacent 20% gate `<= 30.200 ms`
  - `cc_new + llvm-ar`: **`37.518 ms`** (`Q1..Q3: 37.380..37.692 ms`; GPT-6 ref `37.258 ms`) → adjacent 20% gate `<= 30.015 ms` (GPT-6 locked gate `<= 29.806 ms`)
  - `cc_new + GNU ar`: **`113.258 ms`** (GPT-6 ref `112.043 ms`)
- **Measured loose-`.o` I/O cost (`musl 1,336`, median of per-round diffs):**
  - Creating 1,336 new `.o` files (`wf_new - wf_nowrite`): **`+3.653 ms`** (`+16.500 M` kernel cycles = **44.4% of batch kernel time**, `+20.120 M` total cycles, **`+5,344` syscalls** = `1,336 × (openat + fstat + write + close)`).
  - Overwriting 1,336 existing `.o` files (`wf_over - wf_nowrite`): **`+1.907 ms`** (`+9.571 M` kernel cycles = **31.7% of batch kernel time**, `+10.428 M` total cycles) — `2×` larger than Claude's earlier `~0.9 ms / 5 M` cycle estimate!
  - `new - overwrite` agrees tightly across both drivers (`wf`: `+1.859 ms`, `cc`: `+1.761 ms`).
- **Exact in-memory archive writer budget (`musl 1,336`):**
  - Direct `buster-wf` vs GPT-6 gate (`29.806 ms`): `29.806 - 25.049` = **`+4.757 ms`** (vs adjacent `wf` gate `30.200 ms`: **`+5.151 ms`**).
  - Calibrated production `buster-wf-cc` (`cc_nowrite_est = 28.356 - 3.653 = 24.704 ms`) vs GPT-6 gate (`29.806 ms`): **`+5.102 ms`** (vs adjacent `cc` gate `30.015 ms`: **`+5.311 ms`**).
  - **Measured 9700X single-file tmpfs write floor (`3,638,584 B`):** **`0.225 ms`** new (`Q1..Q3: 0.224..0.225 ms`), **`0.094 ms`** overwrite!
  - **Headroom:** **`22.7×`** I/O headroom (`+5.102 ms` budget vs `0.225 ms` write floor), leaving **`+4.88 ms`** purely for in-memory member spooling and `/` index construction (projected total `--archive-out`: `~25.2 ms`, **`-32.8%`** vs `cc + llvm-ar`, **`4.49×`** vs `cc + GNU ar`, and **`-14,386` syscalls** = `-67.0%` source-to-`libc.a`).

#### `Lua 33` (677,912 B objects -> 686,132 B `.a`)

| Arm | Median Wall (ms) | Q1..Q3 (ms) | User Cyc (M) | Kernel Cyc (M) | Total Cyc (M) | Minor Flt (perf / rusage) | Peak RSS (KiB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `wf_new` (`buster-wf`, fresh tmpfs) | **9.393** | 9.359 .. 9.686 | 41.794 | 7.084 | 48.993 | 489 / 510 | 22,912 |
| `wf_over` (`buster-wf`, overwrite) | **9.451** | 9.300 .. 9.619 | 42.049 | 7.563 | 49.612 | 488 / 511 | 22,928 |
| **`wf_nowrite` (`buster-wf --no-write`)** | **9.485** | 9.205 .. 9.572 | 41.731 | 6.757 | 48.518 | 488 / 510 | 22,852 |
| `llvm-ar rcsD` (after `wf_new` / `cc_new`) | **5.242 / 4.759** | 4.591 .. 5.391 | 13.349 | 5.550 | 18.899 | 1,284 / 1,308 | 34,776 |
| GNU `ar rcsD` (after `wf_new` / `cc_new`) | **7.763 / 7.212** | 7.074 .. 8.058 | 25.247 | 14.266 | 39.513 | 2,155 / 2,178 | 49,204 |
| `cc_new` (`buster-wf-cc`, fresh tmpfs) | **9.200** | 8.959 .. 9.275 | 41.400 | 6.827 | 48.289 | 427 / 450 | 19,292 |
| `cc_over` (`buster-wf-cc`, overwrite) | **8.942** | 8.821 .. 8.959 | 41.555 | 6.717 | 48.535 | 427 / 450 | 19,292 |

- **Per-round sums (`Lua 33`):** `wf_new + llvm-ar = 14.568 ms` (`<= 11.654 ms` adj gate), `cc_new + llvm-ar = 13.778 ms` (`<= 11.022 ms` adj gate; GPT-6 ref `13.975 ms`, gate `<= 11.180 ms`), `cc_new + GNU ar = 16.521 ms`.
- **Exact writer budget (`Lua 33`):** **`+1.695 ms`** direct `buster-wf` / **`+2.093 ms`** calibrated `buster-wf-cc` (`cc_nowrite_est = 9.087 ms`) vs GPT-6's `11.180 ms` gate (`+1.935 ms` vs adjacent `cc` gate).
- **Measured 9700X single-file tmpfs write floor (`686,132 B`):** **`0.043 ms`** new, **`0.018 ms`** overwrite → **`48.7×`** I/O headroom!

- **Cross-link to `#5268` (Moonshot A):** On 8 physical cores (`THP=off`, Sub-Gate 2B below), `musl 1,336` compiles in **`8.11 ms`**, whereas serial `llvm-ar` alone costs **`9.18 ms`** (exceeding the entire 8-core compile!). Eliminating loose `.o`s + `llvm-ar` via `#5228` turns `8.11 + 9.18 = 17.29 ms` into **`~7.0–8.2 ms`**, making `#5228` mandatory for sub-10 ms full `musl` source-to-`libc.a`.

---

## Sub-Gate 2B — `#5259` SMT-2 Hardware Gate (`par/parrun.c` + `parrun_list.c`, Zero Code)

### Read-Only Host Observation (Zero Sysfs Modifications)
- `/sys/devices/system/cpu/online`: **`0-9,11-15`** (`15` online logical CPUs)
- `/sys/devices/system/cpu/offline`: **`10`** (the SMT sibling of benchmark `cpu2`)
- `/sys/devices/system/cpu/smt/active`: **`1`** (`smt/control = on`)
- Governors: `cpu2 = performance`; all 14 logical CPUs on the 7 SMT-active cores (`{0,8}, {1,9}, {3,11}, {4,12}, {5,13}, {6,14}, {7,15}`) share the identical `powersave` governor (`balance_performance`).
- Because `cpu10` is offline, literal 16-share across `0-15` is unavailable without altering sysfs (strictly left untouched). Instead, we measured three unconfounded SMT-2 comparisons on the 15 online logical CPUs:
  1. **Single physical core (`1T cpu0` vs `2T-SMT cpu0,8`, plus 2-physical-core control `cpu0,1`)** — isolates pure Zen 5 SMT-2 microarchitecture without multi-core DRAM bandwidth contention.
  2. **Identical 7 physical cores (`7T: 0,1,3-7` vs `14T-SMT: 0,1,3-7,8,9,11-15`)** — exact `2×` thread doubling on the exact same 7 physical cores, identical `powersave` governor, parent + `perf` pinned to disjoint `cpu2`.
  3. **Full online host (`8T: 0-7` via stock `par/parrun.c` verbatim vs `15T-SMT: 0-9,11-15`)**.
- All split object digests across `1T, 7T, 14T-SMT, 8T, 15T-SMT` matched byte-for-byte (`musl`: `325beb39709a6eda`, `Lua`: `a1637594d5d2b46c`).

### Regime 1: Whole-Engine Unshared Batch Splits (`musl 1,336` & `Lua 33`) — **NO-GO for SMT**

| Workload | THP | Config | Wall Median (ms) | Wall-Only Ctrl (ms) | SMT vs Phys Speedup | User + Kernel Cyc (M) | Minor Flt / rep | THP Flt / rep | Sim. RSS / PSS / PrivDirty (MB) |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|
| `musl 1,336` | on | 1T (`cpu0`) | 25.814 | — | — | 114.2 + 29.0 = 143.1 | 688 | 14.0 | 31.8 / 31.8 / 30.5 |
| `musl 1,336` | on | 2T-SMT (`0,8`) | 23.932 | — | `1.079×` (`+7.9%`) | 200.7 + 53.4 = 254.1 | 1,048 | 22.2 | — |
| `musl 1,336` | on | 7T (`0,1,3-7`) | 10.619 | — | — | 175.4 + 167.5 = 342.9 | 2,415 | 59.0 | 133.7 / 127.3 / 125.9 |
| `musl 1,336` | on | 14T-SMT (7 cores) | **15.158** | — | **`0.701×` (-29.9%)** | 371.9 + 632.3 = 1,004.2 | 4,078 | 112.0 | 251.4 / 238.4 / 237.0 |
| `musl 1,336` | on | 8T (`0-7` stock `parrun`) | 11.330 | — | — | 183.2 + 218.8 = 401.9 | 2,609 | 69.0 | 155.6 / 147.8 / 146.5 |
| `musl 1,336` | on | 15T-SMT (`0-9,11-15`) | **16.598** | — | **`0.683×` (-31.7%)** | 399.3 + 560.6 = 959.9 | 4,254 | 120.0 | 269.3 / 254.9 / 253.6 |
| `musl 1,336` | **off** | 1T (`cpu0`) | 27.578 | — | — | 117.5 + 33.7 = 151.2 | 6,498 | 0.0 | 23.8 / 23.8 / 22.4 |
| `musl 1,336` | **off** | 2T-SMT (`0,8`) | 25.240 | — | `1.093×` (`+9.3%`) | 203.5 + 62.6 = 266.1 | 8,920 | 0.0 | — |
| `musl 1,336` | **off** | **7T (`0,1,3-7`)** | **8.023** | **7.949** | — | 162.5 + 74.6 = 237.1 | 19,046 | 0.0 | 62.7 / 56.3 / 54.9 |
| `musl 1,336` | **off** | **14T-SMT (7 cores)** | **8.965** | **9.038** | **`0.895×` (-10.5%)** | 313.6 + 184.8 = 498.4 | 32,231 | 0.0 | 102.9 / **89.9** / 88.5 |
| `musl 1,336` | **off** | **8T (`0-7` stock `parrun`)** | **8.205** | **8.111** | — | 168.9 + 81.6 = 250.5 | 20,654 | 0.0 | 68.2 / 60.4 / 59.0 |
| `musl 1,336` | **off** | **15T-SMT (`0-9,11-15`)** | **12.410** | **12.382** | **`0.661×` (-33.9%)** | 280.8 + 170.5 = 451.2 | 33,489 | 0.0 | 107.2 / **92.9** / 91.5 |
| `Lua 33` | on | 7T -> 14T-SMT | 6.897 -> **11.843** | — | **`0.582×` (-41.8%)** | 225.0 -> 760.4 | 2,216 -> 3,785 | 50 -> 99 | PSS 108.5 -> 211.3 |
| `Lua 33` | **off** | 7T -> 14T-SMT | **4.351 -> 5.927** | 4.228 -> 5.963 | **`0.734×` (-26.6%)** | 122.8 -> 308.6 | 15,103 -> 27,901 | 0 -> 0 | PSS 41.7 -> 74.2 |
| `Lua 33` | **off** | 8T -> 15T-SMT | **4.619 -> 7.440** | — | **`0.621×` (-37.9%)** | 139.3 -> 302.0 | 17,060 -> 29,470 | 0 -> 0 | PSS 46.7 -> 78.3 |

**Why unshared whole-engine splits regress under SMT:** Even with `PARRUN_THP=off`, doubling 7→14 unshared engines pushes simultaneous `Private_Dirty` from `54.9 -> 88.5 MB` (musl) and `40.4 -> 72.9 MB` (Lua), multiplies kernel cycles by **`2.48×`** (`74.6 -> 184.8 M`) and minor faults by **`1.69×`** (`19.0K -> 32.2K`), and nearly doubles user cycles (`162.5 -> 313.6 M`) from `14×` redundant preamble/header builds + 32 MiB L3 thrashing. **Action for `#5268`:** cap unshared batch workers at physical core count (`<= 8`).

### Regime 2: Pure Frontend-Bound `FUNC_BODY` Throughput (`sqlite3.c` & `raddbg_main.c`) — **VALIDATED GO for `#5226`+`#5259`**

| Workload | THP | Comparison | Wall (ms) | Throughput (copies/s) | SMT-2 Throughput Gain | Cyc / Copy (M) | Sim. PSS (MB) |
|---|---|---|---:|---:|---:|---:|---:|
| **`sqlite3.c`** | **off** | `1c (cpu0)` → **`2c-SMT (0,8)`** | 9.250 → 13.560 | 108.1 → **147.5** | **`1.364×` (+36.4%)** | 50.1 → 72.8 | — |
| `sqlite3.c` | off | `1c (cpu0)` → `2c-2phys (0,1)` [ctrl] | 9.250 → 9.591 | 108.1 → 208.5 | `1.929×` (+92.9%) | 50.1 → 51.1 | — |
| **`sqlite3.c`** | **off** | **`7c (7 phys)` → `14c-SMT (7 cores)`** | 12.028 → 19.090 | 582.0 → **733.4** | **`1.260×` (+26.0%)** | 56.8 → 85.7 | 69.0 → 127.6 |
| `sqlite3.c` | off | `8c (0-7)` → `15c-SMT (online)` | 12.570 → 20.204 | 636.4 → 742.4 | `1.167×` (+16.7%) | 56.9 → 80.1 | — |
| `sqlite3.c` | on | `1c (cpu0)` → `2c-SMT (0,8)` | 8.516 → 12.748 | 117.4 → 156.9 | **`1.336×` (+33.6%)** | 46.7 → 69.3 | — |
| `sqlite3.c` | on | `7c (7 phys)` → `14c-SMT (7 cores)` | 13.448 → 21.883 | 520.5 → 639.8 | **`1.229×` (+22.9%)** | 67.2 → 105.9 | 98.0 → 185.5 |
| **`raddbg_main.c`** | **off** | `1c (cpu0)` → **`2c-SMT (0,8)`** | 38.121 → 60.256 | 26.2 → **33.2** | **`1.265×` (+26.5%)** | 201.0 → 317.9 | — |
| **`raddbg_main.c`** | **off** | **`7c (7 phys)` → `14c-SMT (7 cores)`** | 52.664 → 88.290 | 132.9 → **158.6** | **`1.193×` (+19.3%)** | 253.3 → 411.3 | — |
| `raddbg_main.c` | on | `1c (cpu0)` → `2c-SMT (0,8)` | 34.579 → 55.900 | 28.9 → 35.8 | `1.237×` (+23.7%) | 186.8 → 302.7 | — |
| `raddbg_main.c` | on | `7c (7 phys)` → `14c-SMT (7 cores)` | 58.306 → 103.246 | 120.1 → 135.6 | `1.129×` (+12.9%) | 299.4 → 510.3 | — |

**Conclusion for `#5259`:** `#5259`'s `+25–35%` Zen 5 SMT-2 thesis on FE/bmiss-bound `FUNC_BODY` is **directly validated on 9700X silicon** (`+36.4%` 1-core / `+26.0%` 7-core on `sqlite3.c`, `+26.5%` 1-core / `+19.3%` 7-core on `raddbg_main.c` even with independent process memory!). Inside `#5226`'s shared-memory worker pool (read-only shared `binds[]`/`structs[]`/`members[]`/`tokens[]`, zero per-worker zeroing, `<= 20 KB` private scratch/sibling), `#5259` should be adopted as a logical-CPU worker-count sizing rule (`sched_getaffinity`) rather than a separate scheduler.

---

## Sub-Gate 2C — `#5307` GNU Make Build-Graph Batch-Size Replay (`musl` and `Lua`)

### Real Build-Graph Structure Verified from Upstream Makefiles
1. **`musl 1.2.5` (`provenance/musl-1.2.5-Makefile`, 1,336 C units across 43 output subdirectories `obj/src/<subdir>/`):**
   - **Generated headers:** `obj/include/bits/alltypes.h` + `obj/include/bits/syscall.h` (`GENH`, prerequisite of all 1,336 units) and `obj/src/internal/version.h` (`GENH_INT`, prerequisite of `src/internal/version.c` only). All three are leaf generator steps that finish before compiles begin (`0.000 ms` critical-path wait).
   - **Effective flag cohorts:**
     - Uniform Wavefront static `libc.a` flags: **`1` cohort** (`1,336` units).
     - Exact upstream `config.mak` default (`OPTIMIZE_GLOBS = internal/*.c malloc/*.c string/*.c` `+O3`, `NOSSP`, `MEMOPS`): **`5` cohorts** — `BASE` (`1,241`), `-O3` (`89`), `NOSSP` (`4`: `__init_tls.c`, `__libc_start_main.c`, `__stack_chk_fail.c`, `__set_thread_area.c`), `-O3+MEMOPS` (`1`: `memcmp.c`), `-O3+MEMOPS+NOSSP` (`1`: `memset.c`).
     - Full `make all` (`lib/libc.a` `.o` + `lib/libc.so` `.lo -fPIC`): **`10` cohorts** (`2,672` units).
   - **Real transitive `#include` fanout across all 1,336 units (244 distinct headers):** `include/features.h` (`1,317`), `obj/include/bits/alltypes.h` (`1,295`), `include/errno.h` (`618`), `include/stdint.h` (`572`), `obj/include/bits/syscall.h` (`531`), `include/stdio.h` (`367`), `include/math.h` (`290`), `src/internal/libc.h` (`217`), `src/internal/libm.h` (`209`), `include/string.h` (`207`), `src/internal/pthread_impl.h` (`182`), `include/unistd.h` (`172`), `src/internal/stdio_impl.h` (`100`), `src/internal/locale_impl.h` (`40`).
2. **`Lua 5.4.8` (`lua-5.4.8/src/Makefile`, 33 units excluding `luac.c`):**
   - Default Linux (`CMCFLAGS=`): **`1` cohort** (`33` units), zero generated headers.
   - With `CMCFLAGS=-Os`: **`2` cohorts** (`30` normal + `3` compiler modules: `llex.c`, `lparser.c`, `lcode.c`).
   - Exact `# DO NOT DELETE` header fanout: `ljumptab.h` (`1`), `lcode.h` (`4`), `lualib.h` (`12`), `lauxlib.h` (`13`), `lstring.h` (`14`), `ldebug.h` (`16`), `lobject.h` (`18`), `llimits.h` (`20`), `lua.h` (`33`).

### Measured 9700X Batch-Window Curve (`batch_exec_5307`, `buster-wf-cc`, CPU 2)

| Workload / Mode | Window `W` | Spawns | Spawn Cut | Batch Sizes (`min/med/max`) | Bare Wall (ms) | +Manifest & `#5301` Depfile (ms) | Man / Dep I/O (ms) | Minor Flts | Speedup vs `W=1` |
|---|---|---:|---:|---|---:|---:|---:|---:|---:|
| `musl` uniform | `1` | 1,336 | 0.0% | `1 / 1 / 1` | 307.183 | 318.175 | 3.356 / 5.508 | 245,679 | `1.00×` |
| `musl` uniform | `4` | 334 | 75.0% | `4 / 4 / 4` | 182.822 | 188.181 | 0.969 / 3.932 | 49,276 | `1.68× / 1.69×` |
| `musl` uniform | `16` | 84 | 93.7% | `8 / 16 / 16` | **77.845** | **81.405** | 0.382 / 2.805 | 15,466 | **`3.95× / 3.91×`** |
| `musl` uniform | `64` | 21 | 98.4% | `56 / 64 / 64` | **42.219** | **44.903** | 0.142 / 2.286 | 5,121 | **`7.28× / 7.09×`** |
| `musl` uniform | **`all`** | **1** | **99.9%** | `1336 / 1336 / 1336` | **25.538** | **28.429** | **0.077 / 2.231** | **683** | **`12.03× / 11.19×`** |
| `musl` 5-cohort | `16` | 87 | 93.5% | `1 / 16 / 16` | 78.792 | 82.422 | 0.389 / 2.816 | 15,814 | `3.90× / 3.86×` |
| `musl` 5-cohort | `64` | 25 | 98.1% | `1 / 64 / 64` | 43.609 | 46.462 | 0.155 / 2.337 | 5,662 | `7.04× / 6.85×` |
| `musl` 5-cohort | **`all`** | **5** | **99.6%** | `1 / 4 / 1241` | **27.641** | **30.158** | **0.075 / 2.275** | **1,448** | **`11.11× / 10.55×`** |
| `musl` 1-file (`printf.c`) | `1` / `all` | 1 | — | `1 / 1 / 1` | 0.146 | **0.149** (`+3 µs`) | 0.002 / 0.003 | 154 | **0 ms delay** |
| `Lua 33` uniform | `1` | 33 | 0.0% | `1 / 1 / 1` | 25.237 | 25.595 | 0.107 / 0.195 | 8,049 | `1.00×` |
| `Lua 33` uniform | `4` | 9 | 72.7% | `1 / 4 / 4` | 16.792 | 16.893 | 0.029 / 0.100 | 2,517 | `1.50× / 1.52×` |
| `Lua 33` uniform | `16` | 3 | 90.9% | `1 / 16 / 16` | **9.991** | **10.040** | 0.010 / 0.058 | 992 | **`2.53× / 2.55×`** |
| `Lua 33` uniform | **`all`** | **1** | **97.0%** | `33 / 33 / 33` | **7.840** | **7.890** | **0.006 / 0.048** | **430** | **`3.22× / 3.24×`** |
| `Lua 33` 2-cohort (`-Os`) | **`all`** | **2** | **93.9%** | `3 / 30 / 30` | **9.090** | **9.188** | 0.009 / 0.055 | 694 | **`2.78× / 2.79×`** |
| `Lua 33` 1-file (`lapi.c`) | `1` / `all` | 1 | — | `1 / 1 / 1` | 0.886 | **0.896** (`+10 µs`) | 0.005 / 0.006 | 251 | **0 ms delay** |

*Important calibration insight:* Real 9700X silicon reveals a non-linear preamble-pool amortization knee between `W=4` (`1.68×` musl, `1.50×` Lua — **still below `2×`** because each 4-unit batch re-captures preambles!) and `W=16` (`3.95×` musl, `2.53×` Lua — **clears `>= 2×`**), whereas a purely affine model (`replay_5307`) overpredicts `W=4` (`2.95×` musl) by assuming zero preamble re-capture cost!

### Real GNU Make 4.4.1 `$?` Stamp Rule vs Traditional `%.o: %.c` on 9700X (`make -s all`, tmpfs)

| Build Case | Traditional Per-Object (`make -j1`) | GNU Make `$?` Stamp Rule | Speedup / Delta |
|---|---:|---:|---:|
| **`musl 1,336` clean** | 405.516 ms | **49.780 ms** (`21.9 ms` Make stat + `27.9 ms` batch) | **`8.15×`** (clears `>= 2×` by 4×!) |
| `musl 1,336` 1-file edit (`printf.c`) | 24.047 ms | **22.587 ms** (verified `make -n`: 1 file in `$?`) | **`-1.46 ms` faster, 0 delay** |
| `musl 1,336` no-op | — | 21.915 ms | — |
| **`Lua 33` clean** | 28.273 ms | **9.435 ms** (`0.93 ms` Make stat + `8.5 ms` batch) | **`3.00×`** (clears `>= 2×`!) |
| `Lua 33` 1-file edit (`lapi.c`) | 2.014 ms | **2.073 ms** (verified `make -n`: 1 file in `$?`) | `+0.059 ms` (`touch`), **0 delay** |

### Critical GNU Make Catch (`$(file >>manifest)` for `.h` Edits & 43 Subdirs) + Comparison vs `#5249` & `#5228`
- **Why naive `$?` breaks on `.h` edits:** With `.compile.stamp: $(SRCS)`, touching a `.h` header listed via `-include *.d` puts the `.h` file into `$?` instead of the dependent `.c` files; and today's flat CWD output cannot populate musl's 43 output subdirectories (`obj/src/<subdir>/`).
- **Verified GNU Make 4.0+ solution:** Pattern rules `obj/%.o: src/%.c` emit `$(file >>batch.manifest,$< $@ $@.d)` using Make's built-in file operator (**zero subshell forks!**) and a single downstream rule runs `buster-wf-cc @batch.manifest`. Verified live on GNU Make 4.4.1 (`raw/2c/gnu_make_9700x.txt`): clean Lua writes all 33 units, and touching `lcode.h` writes **only the exact 4 dependent units** (`lcode.c`, `ldebug.c`, `ldo.c`, `lparser.c`)!
- **Explicit architectural comparison (`musl 1,336` clean / header-edit / 1-file edit, single-threaded):**

| Approach | Clean `musl 1,336` (`libc.a` compile + dep) | Clean `musl` + Archive (`libc.a`) | Header Edit (`stdio_impl.h`, 100u) | 1-File `.c` Edit (`printf.c`) | Build Tool Fit |
|---|---:|---:|---:|---:|---|
| Stock per-edge (`W=1`) | 318.2 ms (`274.5 ms` overwrite) | 327.4 ms (`llvm-ar`) / 402.8 ms (GNU `ar`) | 23.16 ms | 0.149 ms | Make / Ninja today |
| **`#5249` warm server** (optimistic `24 µs` no-libc client) | `~59.8 ms` (`~91.8 ms` at `48 µs` `buster-ldc`) | `~69.0 ms` (`llvm-ar`) | 4.46 ms | **`~0.045 ms`** | **Required for Ninja** (1 proc/edge) |
| **`#5307` manifest batch** (`W=all`, 5-cohort) | **`30.16 ms`** (`28.43 ms` uniform) | `39.34 ms` (`llvm-ar`) | **`2.52 ms`** | `0.149 ms` (`0` delay) | **GNU Make (`$(file >>)` / `$?`), MSBuild** |
| **`#5307` + `#5228` `--archive-out`** (1 process) | **`~27.0 ms`** (uniform `~25.2 ms`) | **`~27.5 ms`** (uniform **`~25.2 ms`**) | **`2.52 ms`** | `0.149 ms` (`0` delay) | **GNU Make static libs (zero daemon!)** |
| **Moonshot A (`#5268` 8 phys cores `THP=off` + `#5228` + `#5307`)** | **`~6.5–8.0 ms`** | **`~7.0–8.5 ms` (Sub-10 ms!)** | **`~0.8–1.2 ms`** | `0.149 ms` (`0` delay) | **Full Moonshot A zero-disk pipeline** |

---

## Record Contents & Reproduction

- `provenance.txt`: host, kernel, CPU/SMT/governor/THP state, toolchain/binary SHA-256s, hot symbols, and corpus/object/archive digests.
- `scripts/`: `elapsed.c`, `parrun.c`, `parrun_list.c`, `batch_exec_5307.c`, `replay_5307.c`, `run_2a_archive.sh`, `run_2a_perf_3holds.sh`, `run_2b_smt_5holds.sh`, `run_2c_3holds.sh`, `analyze_2a.py`, `analyze_2b.py`, `analyze_2c.py`, `build_graphs_2c.py`.
- `raw/2a/`, `raw/2b/`, `raw/2c/`: full raw benchpress logs, `perf stat` CSVs, `strace -f -c` output, simultaneous `smaps_rollup` PSS snapshots, GNU Make dry-runs, transitive musl header fanout, and all five `replay_5307` TSVs.
- `SHA256SUMS`: integrity manifest for every file in this record.

To reproduce on `benchpress`:
1. Export `buster` at `bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d` into a private directory under `~/buster-fast-bench/`.
2. Build `./build.sh --config Release`, `buster-wf`, `buster-wf-cc`, `elapsed`, `parrun`, and `parrun_list` using the CI Clang in `provenance.txt` under `exclusive.sh`.
3. Run `scripts/run_2a_archive.sh` (or wall phases + `scripts/run_2a_perf_3holds.sh`), `scripts/run_2b_smt_5holds.sh`, and `scripts/run_2c_3holds.sh`, then run `analyze_2a.py`, `analyze_2b.py`, and `analyze_2c.py`.

---
Agent session: 5e858793-bf96-4719-a9fe-8a4be04c2831 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)

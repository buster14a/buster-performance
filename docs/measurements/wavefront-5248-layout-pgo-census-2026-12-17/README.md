# Wavefront Pre-Build Census for `#5248` (Unified THP Slab, COW-Baked Predefs / `-4.86 KiB` `.rodata`, and IRPGO + BB-Splitting + 2 MiB `.text`)

- **Date (UTC):** 2026-12-17
- **Host:** `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling `cpu10` offline, governor `performance`, Linux `6.18.50-2-lts`, THP `[always]`, defrag `[madvise]`, `shmem_enabled [never]`, `vm.nr_hugepages = 0`, `CONFIG_READ_ONLY_THP_FOR_FS=y`, `nmi_watchdog = 1`, `perf_event_max_sample_rate = 63,300 Hz`, zero sysfs changes)
- **Compiler baseline (`buster14a/buster`):** `547ac4f1c980d85c93cf27862fe006afe4f23403` (zero production edits; clean `git archive` exported to `~/buster-fast-bench/census-5248-layout-pgo/`, all disposable builds and runs executed under per-command `~/buster-fast-bench/exclusive.sh` holds with before/after `/proc/loadavg` and `ps` logged in `raw/locks/`)
- **Toolchain:** Staged Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`), GNU `ld 2.47`, `/usr/bin/llvm-profdata 23.1.1` (`llvm-bolt` is **not installed** on `benchpress`; LLVM's native `-fsplit-machine-functions` was evaluated alongside IRPGO)
- **Correctness & measurement integrity:**
  - **100% SHA-256 `.o` byte-identity (`1,374/1,374` units across all 7 corpora + `stdio_med` = `1,375/1,375` total)** verified across `stock` (`p0`/`p1040`/`p2096`), `initprobe`, `pgo` (`p0`/`p1040`/`p2096`), `pgosplit` (`p0`/`p1040`/`p2096`), and `pgo-huge-2m` (`parity_sha256.tsv`, `raw/part_a/parity_initprobe.tsv`).
  - **100.00% `perf stat` running share (zero multiplexing)** asserted across every single counter in Parts A, B, and C (`<= 4` hardware PMCs per pass; verified by `scripts/generate_summaries.py`).
  - **Zero PMU throttling (`PERF_RECORD_THROTTLE == 0`)** verified on all 17 `perf record` captures (`-c 100003` kernel CPU-wide `-C 2`, `-c 200003` user; `raw/part_a/*.throttle`).
  - **Paired after-itself protocol (`#5266`) & 3-placement control (`#5237`):** All Part C timing comparisons use `wf_bench --pair --repeat 2` (round 0 warmup, after-itself medians/ratios) across `WF_PAD_BYTES={0, 1040, 2096}` (`nm` placements logged in `provenance.txt`), plus a zero-layout-confound same-binary 4 KiB vs 2 MiB `FilePmdMapped` `.text` control.

---

## Executive Verdicts (Decision Gates for `#5248`)

| Part of `#5248` | Decision Gate | Measured Result on 9700X (`547ac4f1`) | Verdict |
|---|---|---|---|
| **Part 1:** Unified THP slab for `WfEngine` (`17 -> 2` VMAs) | **GO** iff `mmap`/`munmap` VMA overhead `>= 0.15 M` cyc on `stdio_med` or `>= 1.0 M` cyc on `raddbg`/`musl` without worsening `dTLB`/THP zeroing (cross-checked against `#5267` `2196c48d`) | **`stdio_med`** already uses only **2** anon `mmap` calls (`4.8 K` cyc `mmap` + `12.8 K` `madvise`; `20.4 K` kernel VMA tree; `23.3 K` `unmap_page_range` which scales with pages, not VMA count); `WfEngine` (`238.75 KiB`, `17` touched `.bss` 4K pages ≈ `0.035 M` cyc) exceeds `vfs_slab`'s `227.35 KiB` idle tail (`#5267` `2196c48d`) → total ceiling **`<= 0.05 M` cyc** (`3×` below `0.15 M`). **`musl` / `raddbg`**: init `mmap`s = `0.015 M`, init `madvise`s = `0.037 M`, total kernel VMA tree = `0.140 M` (`musl`) / `0.473 M` (`raddbg`, dominated by `48` `MAP_FIXED` file `mmap`s untouched by Part 1); adding `WfEngine` `.bss` (`0.08–0.10 M`) gives ceiling **`<= 0.15 M` cyc** (`7×` below `1.0 M`). Combining `hot_slab + work_slab + dense_slab` reclaims **0 THPs** on every corpus (`#5267` `2196c48d`) and spills into an **extra 2 MiB THP** (`+0.11–0.24 M` regression) on `lua`/`musl` where total THP slack is `158.1 KiB < 238.8 KiB` `sizeof(WfEngine)`. | **NO-GO** |
| **Part 2:** COW-baked predefs / `T1S` templates + `-4.86 KiB` `.rodata` compaction | **GO** iff init copy/faults `>= 0.05 M` cyc on `stdio_med` (or clean zero-risk `.rodata` shrink) | Compiled `wf_baked_*` `.rodata` is **`27,792 B` (`27.14 KiB`, 7 4K pages)** — not `151 KiB` (`151,458 B` is the ASCII `.h` source file). On **`stdio_med`**: `wf_populate_t1_l2_from_pool_cold` = **`0.0 K`** (lazy mode skips it); `wf_materialize_baked_pp_cold` = **`7.1 K`** total (`wf_pp_sync_mac_fast` 215-iter loop = **`1.7 K`**); `wf_restore_baked_small_cold` reads `89.0 K` only because `&eng->arr_info[1]` triggers `vfs_slab`'s unavoidable first-write 2 MiB THP zero-fault (`~82 K`; the same copies take **`7.3 K`** on `sqlite` once faulted). True removable copy/sync work on `stdio_med` is **`~0.014 M` cyc** (`3.5×` below `0.05 M`). **COW `T1S`/`T1M` refuted:** exact exit scans show **`100.0%` of `T1S` and `T1M` 4K pages are dirty on all 8 corpora** (`32/32` + `32/32` on `stdio_med`; `128/128` + `1024/1024` on `raddbg`) → COW causes a `100%` `do_wp_page` copy storm (`~3×` slower than THP zeroing per `#5267`). The **`-4,860 B` (`-4.75 KiB` / `-4.86 KB`)** `.rodata` compaction audit is verified exact (`27,792 -> 22,932 B`), saving ~1.2 4K pages (`~0.002 M` cyc). | **NO-GO** (COW/copy infra); optional micro-cleanup only for `-4,860 B` `.rodata` |
| **Part 3:** Clang IRPGO + BOLT / `-fsplit-machine-functions` + 2 MiB `.text` | **GO** iff held-out corpora (`raddbg`, `lnk`, `musl`, `shell`) achieve **`>= 5%` median cold speedup** (across 3 placements / after-itself) with genuine `iTLB`/`icache`/frontend-stall reductions | **Clang IRPGO** (trained on `sqlite3` + `Lua 33` + `radbin`; 551 static functions 100% matched) achieves only **`-0.62%` held-out 4-corpus median** across 3 placements (`raddbg -0.47%`, `lnk -0.77%`, `musl -1.79%`, `shell +0.26%`; `stdio_med +0.50%`), and **regresses in-distribution `sqlite3` by `+0.62%`** (`+0.64%` total cycles back-to-back). **IRPGO + `-fsplit-machine-functions`** (284 functions split, cold stubs placed ~194 KiB away) gives **`-0.61%` held-out median** (`sqlite3 +1.13%`). **2 MiB file-backed `.text` (`FilePmdMapped: 2048 kB`, verified `99.97%` 2M iTLB fetch hits, `100.00%` L1->L2 iTLB misses eliminated, zero startup overhead)** adds only `-0.12%` (`raddbg`), `-0.42%` (`lnk`), `-0.86%` (`musl`), `-1.07%` (`shell`) (`~26–52 µs` fixed fault saving; `-9.63%` = `-26 µs` on `stdio_med`). Even **IRPGO + zero-overhead 2 MiB `.text` combined** reaches only **`-0.71%` held-out median** (`7×` below the `>= 5%` GO gate and below Opus's `~1%` close bar). | **NO-GO** |

---

## Part A: Cold Init, VMA, and Predef Copy Census (Parts 1 & 2)

### A1. Syscalls (`strace`), `/proc/self/maps` VMAs, `rdtscp`-Calibrated Init Phases, and CPU-Wide Kernel VMA Costs

All `initprobe` runs verified `1,375/1,375` `.o` SHA-256 parity vs `stock` (`raw/part_a/parity_initprobe.tsv`). Core cycle calibration multiplies raw `rdtscp` ticks by each run's exact hardware `(cycles:u + cycles:k) / tsc_total` ratio (`1.460–1.475`, matching 5.5 GHz boost / 3.8 GHz TSC). CPU-wide `-C 2` `perf stat` and `perf record -e cycles:k -c 100003` (`PERF_RECORD_THROTTLE == 0`, `100.00%` running share) capture full `exit_mm` / `unmap_page_range` teardown. Full 44-column table: `summary_part_a_init_vma.tsv`.

| Corpus | `anon` / `file` `mmap`s | `vma_tot` (`anon`/`file`) | `eng` 4K (`res`/`nz`) | `T1S` & `T1M` dirty 4K | `init` total (K cyc) | Init `mmap` / `madv` (K) | `pdBase` / `pdMat` (`sync`) / `pdT1L2` (K) | CPU-2 `kprof` VMA/`mmap` (K) | CPU-2 `kprof` `unmap` (K) | CPU-2 `kprof` `clear_page` (K) |
|---|---:|---:|---:|---|---:|---:|---|---:|---:|---:|
| `stdio_med` | `2` / `0` | `14` (`5`/`0`) | `17`/`14` | `32/32` & `32/32` (**100%**) | `267.2` | `4.8` / `12.8` | `89.0`\* / `7.1` (`1.7`) / **`0.0`** | **20.4** | 23.3 | 96.2 |
| `sqlite` | `6` / `1` | `26` (`13`/`2`) | `41`/`38` | `64/64` & `256/256` (**100%**) | `600.9` | `32.3` / `21.4` | `7.3` / `23.5` (`2.9`) / `238.5`\* | **102.5** | 75.0 | 532.5 |
| `shell` | `6` / `2` | `28` (`14`/`3`) | `40`/`34` | `64/64` & `256/256` (**100%**) | `497.0` | `21.3` / `20.3` | `6.4` / `22.9` (`3.0`) / `190.1`\* | **108.8** | 38.8 | 341.3 |
| `lua` (33u) | `9` / `0` | `30` (`19`/`0`) | `40`/`35` | `64/64` & `256/256` (**100%**) | `488.7` | `14.5` / `39.6` | `5.9` / `21.3` (`3.1`) / `196.1`\* | **130.0** | 52.5 | 770.0 |
| `musl` (1,336u) | `10` / `1` | `30` (`19`/`0`) | `39`/`36` | `64/64` & `256/256` (**100%**) | `971.3` | `15.5` / `36.5` | `8.7` / `28.9` (`3.2`) / `479.9`\* | **140.0** | 45.0 | 3,235.1 |
| `radbin` | `7` / `23` | `73` (`39`/`23`) | `44`/`43` | `128/128` & `1024/1024` (**100%**) | `1,142.9` | `15.1` / `36.0` | `163.9`\* / `26.6` (`3.1`) / `418.5`\* | **287.5** | 87.5 | 2,320.1 |
| `lnk` | `7` / `27` | `80` (`42`/`27`) | `46`/`43` | `128/128` & `1024/1024` (**100%**) | `1,151.0` | `15.7` / `36.6` | `165.2`\* / `27.8` (`3.0`) / `415.8`\* | **296.7** | 113.3 | 2,426.7 |
| `raddbg` | `8` / `48` | `125` (`66`/`48`) | `48`/`45` | `128/128` & `1024/1024` (**100%**) | `2,066.8` | `15.1` / `37.0` | `395.5`\* / `32.8` (`3.1`) / `678.2`\* | **473.3** | 1,373.4 | 8,940.3 |

*\*First-write 2 MiB THP zeroing faults occur inside the first function to touch each slab (`&eng->arr_info[1]` in `wf_restore_baked_small_cold` on `stdio_med` = `~82 K` of `89.0 K`; `dense_slab` on `radbin`/`lnk`/`raddbg`; `hot_slab`/`l2_idents` inside `wf_populate_t1_l2_from_pool_cold`). In `uprof` (`-e cycles:u -c 200003`), `wf_materialize_baked_pp_cold`, `wf_populate_t1_l2_from_pool_cold`, and `wf_engine_init_ex` all record `0` user samples (`< 20 K` pure user cycles).*

### A2. Why Part 1 Fails Both Gates and Cross-Check Against `#5267` (`2196c48d`)

1. **VMA counts & actual syscall cost:** `buster-wf-cc` ends in `_exit(0)` (`0` explicit `munmap` syscalls). On `stdio_med`, only `2` anon `mmap`s exist (`src_arena` + `slab`); `madvise` splits create `5` anon VMAs (`20.4 K` kernel VMA cycles total). On `raddbg`, `125` total VMAs (`66` anon + `48` file) arise from `48` `MAP_FIXED` source/header file mappings punching holes in `src_arena` — untouched by unifying `hot_slab`/`work_slab`/`dense_slab`.
2. **Zero THP reclamation & spill risk (`#5267` `2196c48d` `summary_part_a_arenas.tsv`):**
   - `static WfEngine eng` is `244,480 B` (`238.75 KiB`, `60` 4K pages; only `17` touched on `stdio_med`, `39–48` on large corpora).
   - `sqlite`: `hot_slab` (`2,064,388 B`, `32.8 KiB` slack) + `work_slab` (`2,733,056 B`, 1 THP + 4K tail) + `dense_slab` (`3,578,240 B`, `616 KiB` slack) = `7.988 MiB` = **4 THPs** (exact same 4 THPs as today).
   - `raddbg` (`UNITY`): `hot_slab` (`6.259 MB`) + `work_slab` THP (`2.097 MB`) + `dense_slab` (`5.862 MB`) = `14.218 MB` = **7 THPs** (exact same 7 THPs as today).
   - `lua` / `musl` (`BATCH`): combined THP slack across `hot` (`32.8 KiB`) + `work` (`0 KiB`) + `dense` (`125.3 KiB`) is **`158.1 KiB < 238.8 KiB` `sizeof(WfEngine)`** — moving `WfEngine` into the unified THP slab spills into an **extra 2 MiB THP** (`+0.11–0.24 M` cycles regression).
   - `stdio_med` (`MEDIUM_UNIT`): `vfs_slab` free tail after `<stdio.h>` is **`232,811 B` (`227.35 KiB`) < `244,480 B` `sizeof(WfEngine)`**, spilling headers out of the 2 MiB THP.

### A3. Part 2 `.rodata` Compaction Audit (`c_wavefront_predefs_baked.h` on `547ac4f1`)

Verified from `nm -nS` (`raw/elf/stock_p0_nm.txt`) and `summary_part_a_rodata_audit.tsv`:
- Total compiled `wf_baked_*` `.rodata` across all 24 symbols = **`27,792 B` (`27.14 KiB`)** (`151,458 B` is the `.h` source file size, not binary `.rodata`).
- Verified exact `-4,860 B` (`-4.75 KiB` / `-4.86 KB` decimal) compaction targets:
  - `wf_baked_binds[324]` (`2,592 B`): `321/324` entries are `0` (only indices `94, 95, 96` nonzero) → **`-2,592 B`**.
  - `wf_baked_macro_of_ident[324]` (`1,296 B`): indices `105..319` strictly contiguous `1..215` → **`-1,296 B`**.
  - `wf_baked_ident_str_off[324]` (max `4,807`) + `wf_baked_ident_str_len[324]` (max `30`) → `uint16_t` / `uint8_t` → **`-972 B`**.
- Net `.rodata` shrinks `27,792 -> 22,932 B` (~1.2 4 KiB pages, ~`2 K` cycles cold fault saving). Clean binary hygiene, not a measurable compile-time win; COW `T1S` templates are strictly **NO-GO** due to `100.0%` dirty-page rate across all 8 corpora.

---

## Part B: Hardware Frontend / iTLB / BPU Bottleneck Profile on Stock `buster-wf-cc`

### B1. Binary `.text` Layout (`readelf -lW` / `readelf -SW` on `stock_p0`)

- Linked `PT_LOAD 01` (`R E`): `Offset = 0x001000`, `VirtAddr = 0x401000`, `FileSiz = MemSiz = 0x14cdbd` (**`1,363,389 B = 1.300 MiB = 333` 4 KiB pages**, `Align = 0x1000`).
- Wavefront's own object (`wf_cc_stock.o`) contributes only **`651.2 KiB` (`163` 4 KiB pages)** of code (the remaining `~676 KiB` is static `libc.a`, unexecuted when `wf_libc_late == 1`):
  - `.text.wf_hot_be`: `10.0 KiB` (`0x2817`, `aligned(4096)`)
  - `.text.wf_hot_enc`: `3.2 KiB` (`0x0ca2`, `aligned(4096)`)
  - `.text.wf_hot_fe`: `18.3 KiB` (`0x4911`, `aligned(64)`)
  - `.text.wf_warm_be`: `18.2 KiB` (`0x48d4`)
  - `.text.wf_warm_fe`: `215.1 KiB` (`0x35c83`)
  - `.text`: `83.4 KiB` (`0x145db`), `.text.unlikely.`: `290.0 KiB` (`0x48810`), `.text.wf_cold`: `13.0 KiB` (`0x33d0`).
- **Key consequence:** The entire compiler (`163` 4K pages; `333` with libc) is **`6–12×` smaller than Zen 5's 2,048-entry L2 iTLB (`8 MiB`)**, while the hot 95% working set (`89–141` 4K pages = `232–384 KiB` across a `661–1,179 KiB` span) exceeds Zen 5's **32 KiB L1I cache**, **64-entry L1 iTLB (`256 KiB`)**, and **6K-op Op-Cache**.

### B2. Non-Multiplexed Zen 5 PMU Counters (`100.00%` Running Share, 5 Separate Passes)

Full 33-column table: `summary_part_b_stock_pmu.tsv`. Per-stage `buster-wf --perf-stages 5` logs: `raw/part_b/stages_*.txt`.

| Corpus | `cycles:u` (M) | `cycles:k` (M) | `insns:u` (M) | IPC | `brMiss` (K / %) | `iTLB` L2M (`L1M->L2H`) | `dTLBM` | `L1I` miss (K) | `OC` miss (M / %) | `FE%` / `BE%` (`FE/(F+B)`) | Hot 95% (`funcs` / `KB` / `4K pg` / `span KB`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `stdio_med` | 0.60 | 0.66 | 1.57 | 2.65 | 4.0 (1.42%) | **118** (777) | 339 | 8.2 | 0.12 (29.2%) | 46.9 / 14.4 (**76.4%**) | 34 / 73.3 / 35 / 421.8 |
| `sqlite` | 43.50\* | 3.64\* | 97.15 | 2.23 | 634.0 (4.78%) | **231** (17,993) | 5,004 | 261.3 | 5.30 (15.1%) | 44.0 / 11.3 (**79.6%**) | 104 / 231.7 / 89 / 661.4 |
| `shell` | 15.01 | 1.93 | 35.10 | 2.34 | 208.2 (4.00%) | **226** (11,083) | 1,348 | 127.9 | 2.36 (19.3%) | 46.7 / 11.3 (**80.5%**) | 113 / 243.9 / 96 / 660.3 |
| `lua` (33u) | 38.94 | 3.98 | 94.19 | 2.42 | 516.8 (3.28%) | **235** (45,240) | 1,855 | 341.8 | 6.56 (20.5%) | 47.6 / 12.1 (**79.8%**) | 143 / 319.3 / 118 / 661.4 |
| `musl` (1,336u) | 112.55 | 27.05 | 302.72 | 2.69 | 1,027.0 (2.15%) | **238** (382,433) | 3,367 | 1,339.0 | 22.24 (27.3%) | 43.1 / 17.6 (**71.0%**) | 153 / 384.3 / 141 / 1,178.8 |
| `radbin` | 44.02 | 9.35 | 130.08 | 2.96 | 426.6 (2.18%) | **255** (28,545) | 2,741 | 333.2 | 6.23 (18.0%) | 37.6 / 17.6 (**68.1%**) | 143 / 318.3 / 119 / 687.6 |
| `lnk` | 56.80 | 9.82 | 156.52 | 2.76 | 615.0 (2.68%) | **256** (33,870) | 3,084 | 488.7 | 8.70 (19.6%) | 41.3 / 15.2 (**73.1%**) | 141 / 303.2 / 114 / 661.4 |
| `raddbg` | 161.89 | 26.74 | 492.57 | 3.04 | 1,219.6 (1.68%) | **413** (54,324) | 15,310 | 984.6 | 18.40 (15.7%) | 31.1 / 25.5 (**54.9%**) | 122 / 277.6 / 105 / 661.4 |

*\*In back-to-back paired core PMU (`summary_part_c_b2b_pmu.tsv`), stock `sqlite` reads `42.44 M` `cycles:u` + `2.96 M` `cycles:k` (Part B ran during brief THP page-cache contention from another session; all deterministic event counts `insns`/`br`/`brMiss`/`L1I`/`OC`/`iTLB` had `0.00%` variance).*

---

## Part C: Disposable IRPGO + `-fsplit-machine-functions` + 2 MiB `.text` Ceiling Experiment

### C1. Build Setup (Zero Source Edits to `buster14a/buster`)

- **IRPGO Training (`wf_cc_pgo_gen`):** Compiled `$SRC/tools/wavefront/wf_cc.c` directly using a 3-line `-I` `#include_next` shim overriding `_exit(code)` to `exit(code)` (so LLVM's static atexit hook flushes `.profraw` while preserving exact static-function path keys `$SRC/tools/wavefront/wf_cc.c;<fn>`). Trained strictly on **`sqlite3` + `Lua 33` + `radbin`** (`551` functions, `19,894` blocks, `24.71 M` total count).
- **`pgo` (`-fprofile-use`):** Compiled untouched `$SRC/tools/wavefront/wf_cc.c`, linked with exact production flags (`-static -Wl,--wrap=... -Wl,-e,wf_cc_start`) at 3 `WF_PAD_BYTES` placements (`0`, `1040`, `2096`). `.text.hot.` grew to `272.6 KiB`, `.text.unlikely.` shrank `290.0 -> 89.8 KiB`; `.text.wf_hot_be` grew `10.0 -> 11.9 KiB`, `.text.wf_hot_fe` grew `18.3 -> 21.2 KiB`.
- **`pgosplit` (`-fprofile-use -fsplit-machine-functions`):** LLVM's native hot/cold BB splitter split **`284` functions** in default `.text` (GNU `ld` placed `.text.split.*` cold stubs `~194 KiB` away from hot bodies). Functions with explicit `section(".text.wf_*")` attributes are not split by LLVM's pass.
- **`pgo_huge_2m` vs `pgo_huge_4k` (Zero-Overhead 2 MiB `.text` Ceiling):** Identical `wf_cc_pgo.o` linked with `-Wl,-z,max-page-size=0x200000 -Wl,-z,separate-code` and a 1 MiB RX tail pad (`Offset = 0x200000`, `VirtAddr = 0x600000`, `FileSiz = 2.30 MiB`), duplicated onto two distinct inodes: `pgo-huge-4k` (never collapsed, exact same addresses/layout control) and `pgo-huge-2m` (collapsed once into page cache via `MADV_COLLAPSE`, verified `FilePmdMapped: 2048 kB` in `raw/part_c/collapse_verify.txt`).

### C2. Paired After-Itself Wall Time: `stock` vs `pgo` vs `pgosplit` Across 3 Placements (`#5266`, `#5237`)

Full 24-row placement table: `summary_part_c_pair_pgo.tsv`.

| Split | Corpus | `stock` med `p0/p1040/p2096` (ms) | `pgo / stock` `p0` | `pgo / stock` `p1040` | `pgo / stock` `p2096` | **`pgo` 3-pad median** | **`pgosplit` 3-pad median** |
|---|---|---:|---:|---:|---:|---:|---:|
| **HELD-OUT** | `raddbg` | 34.792 / 35.056 / 34.837 | 0.9953 | 0.9880 | 0.9986 | **0.9953 (-0.47%)** | **0.9947 (-0.53%)** |
| **HELD-OUT** | `lnk` | 12.068 / 12.114 / 12.077 | 0.9923 | 0.9904 | 0.9928 | **0.9923 (-0.77%)** | **0.9932 (-0.68%)** |
| **HELD-OUT** | `musl` (1,336u) | 25.257 / 25.299 / 25.305 | 0.9854 | 0.9821 | 0.9809 | **0.9821 (-1.79%)** | **0.9832 (-1.68%)** |
| **HELD-OUT** | `shell` | 3.149 / 3.156 / 3.149 | 0.9998 | 1.0050 | 1.0026 | **1.0026 (+0.26%)** | **1.0048 (+0.48%)** |
| **HELD-OUT** | `stdio_med` | 0.293 / 0.293 / 0.294 | 1.0116 | 0.9967 | 1.0050 | **1.0050 (+0.50%)** | **1.0077 (+0.77%)** |
| *In-dist* | `sqlite` | 8.352 / 8.340 / 8.342 | 1.0040 | 1.0070 | 1.0062 | **1.0062 (+0.62%)** | **1.0113 (+1.13%)** |
| *In-dist* | `lua` (33u) | 7.784 / 7.801 / 7.781 | 0.9985 | 0.9944 | 0.9920 | **0.9944 (-0.56%)** | **0.9929 (-0.71%)** |
| *In-dist* | `radbin` | 9.579 / 9.649 / 9.571 | 0.9871 | 0.9868 | 0.9901 | **0.9871 (-1.29%)** | **0.9889 (-1.11%)** |

- **Held-out 4-corpus (`raddbg`, `lnk`, `musl`, `shell`) median:** **`-0.62%`** (`pgo`) and **`-0.61%`** (`pgosplit`).

### C3. Paired After-Itself Wall Time & Hardware iTLB Proof: 2 MiB `.text` (`pgo_huge_4k` vs `pgo_huge_2m`)

Full tables: `summary_part_c_pair_huge_text.tsv`, `summary_part_c_pmu.tsv`.

| Split | Corpus | `pgo_p0` (ms) | `huge_4k` (ms) | `huge_2m` (ms) | **Pure `2m / 4k` (%)** | **Delta (µs)** | `L1iM->L2H` (`4k -> 2m`) | `L2iM` (`4k -> 2m`) | `2M` fetch hits (`2m`) | `minflt` (`4k -> 2m`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **HELD-OUT** | `raddbg` | 34.717 | 34.729 | 34.688 | **-0.12%** | -41.0 | 54,126 → **0** | 436 → **39** | **112.30 M** (99.97%) | 1,094 → 1,077 |
| **HELD-OUT** | `lnk` | 11.944 | 11.981 | 11.931 | **-0.42%** | -50.0 | 32,703 → **3** | 272 → **31** | **43.78 M** (99.95%) | 303 → 288 |
| **HELD-OUT** | `musl` | 24.907 | 25.027 | 24.811 | **-0.86%** | -216.0 | 397,813 → **0** | 257 → **24** | **81.24 M** (99.98%) | 656 → 641 |
| **HELD-OUT** | `shell` | 3.156 | 3.165 | 3.131 | **-1.07%** | -34.0 | 10,597 → **0** | 241 → **24** | **12.87 M** (99.92%) | 168 → 153 |
| **HELD-OUT** | `stdio_med` | 0.292 | 0.270 | 0.244 | **-9.63%** | -26.0 | 734 → **0** | 119 → **1** | **0.42 M** (99.99%) | 81 → 70 |
| *In-dist* | `sqlite` | 8.380 | 8.412 | 8.360 | **-0.62%** | -52.0 | 17,646 → **0** | 246 → **24** | **37.08 M** (99.97%) | 290 → 273 |
| *In-dist* | `lua` | 7.750 | 7.721 | 7.678 | **-0.56%** | -43.0 | 42,749 → **0** | 250 → **23** | **32.88 M** (99.97%) | 434 → 418 |
| *In-dist* | `radbin` | 9.445 | 9.462 | 9.421 | **-0.43%** | -41.0 | 27,729 → **3** | 270 → **31** | **33.32 M** (99.94%) | 293 → 278 |

### C4. Root Microarchitectural Explanation (PMU Deltas `stock -> pgo_p0 / pgosplit_p0`)

Full PMU comparison: `summary_part_c_pmu.tsv` and back-to-back core check `summary_part_c_b2b_pmu.tsv`.

| Split | Corpus | `insns:u` (`pgo`) | `L1I` misses (`pgo` / `pgosplit`) | `OC` misses (`pgo` / `pgosplit`) | `branch-misses:u` (`pgo` / `pgosplit`) | Back-to-back `cycles:u+k` (`pgo`) |
|---|---|---:|---:|---:|---:|---:|
| **HELD-OUT** | `raddbg` | -0.80% | **-20.53% / -19.33%** | **-9.79% / -10.22%** | **+0.94% / +1.45%** | **-0.38%** (`u -0.19%, k -1.53%`) |
| **HELD-OUT** | `lnk` | -1.68% | **-17.71% / -17.54%** | **-9.11% / -8.00%** | **+1.00% / +1.29%** | — |
| **HELD-OUT** | `musl` | -1.75% | **-5.99% / -17.47%** | **-12.34% / -11.76%** | **+2.35% / +2.84%** | **-1.09%** (`u -0.76%, k -2.48%`) |
| **HELD-OUT** | `shell` | -1.07% | **-12.83% / -13.02%** | **-3.17% / -2.91%** | **+1.03% / +1.95%** | — |
| **HELD-OUT** | `stdio_med` | -3.15% | +2.92% / -12.07% | +1.03% / +0.34% | **+20.73% / +19.02%** | — |
| *In-dist* | `sqlite` | -0.62% | **-15.31% / -14.87%** | -0.10% / -0.63% | **+1.45% / +1.68%** | **+0.64%** (`u +0.74%, k -0.75%`) |
| *In-dist* | `lua` | -3.29% | **-11.72% / -17.97%** | **-10.95% / -11.71%** | **+4.89% / +3.75%** | — |
| *In-dist* | `radbin` | -1.87% | **-15.90% / -16.57%** | **-11.56% / -10.00%** | +0.13% / +0.18% | — |

1. **Why large L1I (`-13%..-21%`) & Op-Cache (`-9%..-12%`) reductions yield only `~0.6%` wall speedup:** On Zen 5, `de_no_dispatch_per_slot.no_ops_from_frontend` includes **branch-misprediction pipeline flush recovery bubbles** (`~130–140` dispatch slots per miss). On `sqlite3`, `634 K` branch misses account for `~89 M` of `159 M` `FE_NOOP` slots (>55%). IRPGO increased `branch-misses:u` on **every single corpus** (`+0.94%` to `+4.89%`, `+20.7%` on `stdio_med`), offsetting most of its L1I/OC fetch savings, while growing `.text.wf_hot_be` (`10.0 -> 11.9 KiB`) and `.text.wf_hot_fe` (`18.3 -> 21.2 KiB`) past hand-tuned `minsize` placement on `sqlite3`.
2. **Why BOLT / 2 MiB `.text` cannot reach `>= 5%`:** Even eliminating **100.00%** of L1->L2 iTLB misses and **91–99%** of L2 iTLB misses at zero startup cost (`pgo_huge_2m`) saves only `0.12–1.07%` on real corpora (and any per-process anonymous remap / `MADV_COLLAPSE` adds compaction/copy overhead). Similarly, cutting `-20.5%` L1I misses and `-10.2%` OC misses on `raddbg` yielded `-0.53%` wall time, bounding any residual BOLT intra-`wf_hot_be` splitting well below `1–2%`.

---

## Inventory

- `provenance.txt`: host hardware, kernel/THP/mTHP/PMU sysfs, toolchain versions, `547ac4f1` baseline, disposable binary SHA-256s, and `nm` hot-symbol addresses across all 3 placements.
- `summary_part_a_{init_vma,rodata_audit}.tsv`: Part A init/VMA/predef/kernel-VMA and `.rodata` audit tables.
- `summary_part_b_stock_pmu.tsv`: Part B non-multiplexed 5-pass Zen 5 PMU counters and hot-function span.
- `summary_part_c_{pair_pgo,pair_huge_text,pmu,b2b_pmu}.tsv`: Part C paired after-itself wall times (3 placements + 2 MiB `.text` control) and non-multiplexed PMU deltas.
- `parity_sha256.tsv`: `1,375/1,375` `.o` SHA-256 parity across all 10 binaries.
- `scripts/`: `env.sh`, `corpora.sh`, `build_stock.sh`, `make_initprobe.py`, `run_n.c`, `noop_exit.c`, `collapse_text.c`, `run_part_a.sh`, `run_part_b.sh`, `build_part_c.sh`, `run_part_c1_pair.sh`, `run_part_c2_pmu.sh`, `generate_summaries.py`.
- `raw/`: unmodified `strace` traces, `initprobe` TSVs, CPU-wide `perf stat`/`perf report` profiles, throttle receipts, `perf stat -j` JSONs, `--perf-stages` outputs, `wf_bench --pair` summaries & `.raw` logs, `collapse_verify.txt`, ELF headers/`nm` dumps, and per-command `exclusive.sh` lock hygiene logs (`raw/locks/`).
- `SHA256SUMS`: SHA-256 digests of every file in this record.

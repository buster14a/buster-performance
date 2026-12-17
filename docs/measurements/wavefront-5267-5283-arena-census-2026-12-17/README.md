# Wavefront Pre-Build Census for `#5267` (Per-Arena Huge-Page Pricing) and `#5283` (`memfd` Scratch Pool Floor)

- **Date (UTC):** 2026-12-17
- **Host:** `benchpress` (AMD Ryzen 7 9700X, 8 physical cores `0–7`, `cpu10` offline, Linux `6.18.50-2-lts`, THP `[always]`, defrag `[madvise]`, `shmem_enabled [never]`, all mTHP `16–1024 KiB [never]`, `vm.nr_hugepages = 0`)
- **Compiler baseline (`buster14a/buster`):** `e994f0063e567c44ce8ab0da8df041ca8ed90134` (zero production changes; all probes and C tools built and executed under `~/buster-fast-bench/census-5267-5283/` under per-command `exclusive.sh` holds)
- **Toolchain:** Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`)
- **Correctness & measurement integrity:**
  - **100% SHA-256 byte-identical `.o` parity** across all 10 census inputs (`sqlite`, `shell`, `raddbg`, `radbin`, `lnk`, `lua` 33u, `musl` 1,336u, `stdio_med`, `lua_1of8`, `musl_1of8`) comparing stock `buster-wf-cc`, instrumented `buster-wf-cc-census` (`THP=on`), and `thpoff buster-wf-cc-census` (`THP=off`), plus 8-core split `musl`/`Lua`/`8x sqlite3` vs 1-process stock (`raw/census/parity_sha256.tsv`, `raw/part_b_real/*.log`).
  - **100.00% `perf stat` running share** verified on every single hardware/software counter (zero multiplexing).
  - **Zero PMU throttling (`PERF_RECORD_THROTTLE == 0`)** verified on every `perf record -e cycles:k` capture (`-c 100003` single-core / `-c 200003` 8-core, safely below host `perf_event_max_sample_rate = 63,300 Hz`; `--percentage relative --comm buster-wf-cc` / `memfd_worker`).
  - **Zero glibc startup interference** in the arena census probe (`wf_libc_late == 1` on `stdio_med`; `/proc/self/smaps` and `SYS_mincore` captured via raw syscalls into 4 KiB stack buffers right before `_exit(0)`).

---

## Executive Verdicts (Decision Gates)

| Issue | Decision Gate | Measured Result | Verdict |
|---|---|---|---|
| **[#5267](https://github.com/buster14a/buster/issues/5267)** Per-arena THP-vs-4K pricing | **GO** iff census identifies arenas below 60/115 touched pages predicting `>= 0.5 M` kernel cycles saved on Lua/musl batches (or `>= 2.0 M` on `raddbg`) | **Single-engine THP→4K repricing saves only:** `lua`: `0.08–0.09 M` cyc (`xm` alone; `0.14–0.16 M` even with oracle `MADV_POPULATE_WRITE` on all 4 flagged THPs); `musl`: `0.10–0.22 M` cyc (`xm` alone; `0.11–0.35 M` with oracle pop on `hdr_pool[1]`); `raddbg`: `0.34–0.51 M` cyc across only 2 tail THPs (`inl_kind` 88/512, `grow_slab` 42/512). All 5 other single-unit corpora have **0** THPs below 60/115. **Actionable 1-line carve-out (keep in `#5279`/`#5268`):** `madvise(xm, BUSTER_WF_MAX_IDENTS*40u, MADV_NOHUGEPAGE)` at `c_wavefront.c:5668` (the **only** unadvised THP-faulting VMA: `8–16/512` pages touched, `97–98%` wasted; saves `~0.1–0.2 M` solo and `~2.2 M/worker` × 8 = `~17.6 M` in `#5268`). | **NO-GO** (general THP repricing); retain 1-line `xm` fix in `#5279`/`#5268` |
| **[#5283](https://github.com/buster14a/buster/issues/5283)** Inherited pre-faulted `memfd` `--scratch-fd` | **GO** iff pre-faulted `memfd` beats `THP=off` on 8-core `musl` (`8.11 ms` baseline; `7.982 ms` measured here) by `>= 10%` (`>= 0.80 ms`) **OR** cuts cold `raddbg` by `>= 2.0 ms` (`>= 5.5%`) net of userspace re-zeroing | **1. 8-core `musl`:** Part A proved **`85.9%`** (`5,608 KiB` / `6,532 KiB`) of each worker's touched RAM is Class 2 zero-dependent (`hot_slab`/`dense_slab`/`pre_pool`/`hdr_pool`/`vfs_slab`), not `~10%`. Re-zeroing `8 × 5.48 MiB = 43.8 MiB` in userspace via AVX-512 `vmovdqa64` overflows the 32 MiB L3 (`+19.1–21.8 M` uCyc), cutting the net OS-floor win vs `anon_thp_off` (`1.994 ms`) to **`-0.481 ms`** (`-6.0%` of `7.982 ms` / `-5.9%` of `8.11 ms`) demand-faulted, and **`-0.656 ms`** (`-8.2%` / `-8.1%`) even with unrealizable oracle-HWM `MAP_POPULATE` — both **strictly `< 10%` (`< 0.80 ms`)**. Real 8-core `THP=off` `clear_page_erms` is only `5.78 M` cyc (`7.29%` of `cycles:k`, `2.35%` of total). **2. Cold 1-core `raddbg` (`34.588 ms`):** Total `clear_page_erms` is only `8.23 M` cyc (`1.50 ms` = `4.4%` < `2.0 ms`). Because `shmem_enabled=[never]` and `nr_hugepages=0`, `memfd` drops to 4 KiB pages: demand `memfd_shared_split` (`3.506 ms`) is **`+1.779 ms` slower** than `anon_thp_on` (`1.727 ms`), and oracle-HWM `memfd_shared_pop_split` (`1.205 ms`, `-0.522 ms` OS floor) incurs real `raddbg`'s `+5.92 M` uCyc (`+1.08 ms`) 4 KiB dTLB penalty → **`+0.56 ms` net regression** (and even ignoring dTLB, `-0.522 ms` is `3.8×` below `2.0 ms`). | **NO-GO** (misses both gates; prefer `#5268` `--jobs` COW & `#5249` persistent server) |
| **[#5349](https://github.com/buster14a/buster/issues/5349)** Cross-link: `MEDIUM_UNIT` `vfs_slab` free tail | Verify exact `vfs_slab` free tail and `eng->slab` 4 KiB page footprint on `<stdio.h>` `MEDIUM_UNIT` | **`vfs_floor = 1,705,024 B` (`1,665.06 KiB`)** across 27 init tables → exact free tail after init = **`392,128 B` (`382.94 KiB`)**. `<stdio.h>` (`29` headers) reads `159,317 B` (`155.58 KiB`) → `vfs_used = 1,864,341 B` (`1,820.65 KiB`), leaving **`232,811 B` (`227.35 KiB`) idle at exit**. Meanwhile `eng->slab` faults **`114` distinct 4 KiB pages (`456 KiB`, `100` non-zero)** (`76` table-pages across `#5349`'s 31 target tables); `stdio_med` takes `80` minor faults, `336` `dTLB-load-misses:u`, `0.647 M` uCyc + `0.666 M` kCyc (`0.268 ms`). | **Verified** (`392,128 B` = `382.94 KiB` exact free tail) |

---

## Part A: `#5267` Per-Arena Touched-vs-Zeroed Census (CPU 2, Stock `e994f006`)

### A1. Single-Core Corpus Overview, `perf stat` (100.00% Running Share), and Unthrottled `clear_page_erms` Attribution

All 8 corpora run on CPU 2 (`performance` governor, SMT sibling `cpu10` offline). `perf stat -r 15` (`-r 50` on `stdio_med`), `perf record -e cycles:k -c 100003` (`PERF_RECORD_THROTTLE == 0` on every run). Full TSV: `summary_part_a_corpora.tsv`.

| Corpus | Init Class | RSS `THP=on` | Anon `THP=on` | `AnonHugePages` (THPs) | Anon `THP=off` | Wall `on` / `off` (ms) | `cycles:u` + `cycles:k` `on` (M) | MinFlt `on` / `off` | `clear_page_erms` `%k` / `M cyc` (`%tot`) | `clear_page_erms` `off` (`%k` / `M cyc`) | `wf_grow_*` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite` | `large4m` | 23.07 MB | 12.48 MB | 12.0 MB (6) | 8.34 MB | 8.384 / 9.076 | 42.63 + 2.95 | 286 / 2,484 | 18.21% / **0.538 M** (1.18%) | 3.42% / 0.190 M | 0 |
| `shell` | `large` | 13.75 MB | 10.45 MB | 10.0 MB (5) | 5.92 MB | 3.163 / 3.715 | 15.03 + 1.95 | 164 / 2,020 | 17.24% / **0.335 M** (1.98%) | — | 0 |
| `raddbg` | `unity` | 87.93 MB | **51.54 MB** | 50.0 MB (25) | 40.86 MB | **34.588 / 38.058** | 161.96 + 24.41 | 1,090 / 12,700 | 33.73% / **8.232 M** (4.42%) | 6.38% / 2.332 M | **10** |
| `radbin` | `unity` | 33.40 MB | 26.90 MB | 26.0 MB (13) | 20.51 MB | 9.779 / 11.912 | 44.06 + 8.69 | 290 / 7,079 | 26.75% / **2.324 M** (4.41%) | — | 0 |
| `lnk` | `unity` | 34.74 MB | 26.88 MB | 26.0 MB (13) | 22.31 MB | 12.285 / 14.544 | 56.70 + 9.30 | 300 / 7,570 | 26.60% / **2.474 M** (3.75%) | — | 0 |
| `lua` (33u) | `batch` | 19.02 MB | 17.50 MB | 16.0 MB (8) | 7.99 MB | 7.931 / 8.610 | 39.36 + 3.91 | 430 / 2,821 | 21.15% / **0.828 M** (1.91%) | 3.51% / 0.232 M | 0 |
| `musl` (1,336u) | `batch` | 31.93 MB | 30.41 MB | 28.0 MB (14) | 22.48 MB | 25.400 / 26.927 | 112.60 + 26.73 | 651 / 6,545 | 12.53% / **3.349 M** (2.40%) | 2.61% / 0.826 M | 0 |
| `stdio_med` | `medium` | 3.40 MB | 2.57 MB | 2.0 MB (1) | 1.29 MB | 0.268 / 0.351 | 0.65 + 0.67 | 80 / 425 | 16.72% / **0.111 M** (8.48%) | 3.31% / 0.043 M | 0 |

Measured `clear_page_erms` rate per THP confirms `#5267`'s price list directly: `0.111 M` cyc/THP on `stdio_med` (1 THP in-L3), `0.090–0.104 M` on `sqlite`/`lua` (6–8 THPs in-L3), `0.24 M` on `musl` (14 THPs at L3 boundary), and `0.33 M` on `raddbg` (25 THPs past the 32 MiB L3).

### A2. Complete Flagged-THP Census (100% of `AnonHugePages` Accounted For Across All 10 Inputs)

Every single 2 MiB THP in `/proc/self/smaps` was matched 1-to-1 against `mincore()` in `THP=off` (`PR_SET_THP_DISABLE`) to count exact touched 4 KiB pages (`0..512`). Full 100-row table: `summary_part_a_thps.tsv`.

- **Zero THPs flagged** on `sqlite` (6/6 `>= 157/512`), `shell` (5/5 `>= 173/512`), `radbin` (13/13 `>= 174/512`), `lnk` (13/13 `>= 198/512`), and `stdio_med` (1/1 = `182/512`).
- **Every flagged THP across all 8 full corpora + 1/8th parallel worker shares:**

| Corpus | Regime (`thr` flt / pop) | Arena (`subregion`) | Slot Offset | `VmFlags` | Touched 4K (`/512`) | Touched KiB (Fill %) | Non-Zero 4K | Flag | Single-Engine Est. Save (`flt` / `pop`) |
|---|---|---|---|---|---:|---:|---:|---|---:|
| `raddbg` | Past-L3 (`<120` / `<230`) | `slab` (`inl_data` +18M = `inl_kind` tail) | +18 MiB | `hg` | **88** | 352 KiB (17.2%) | 88 | `BELOW_120_FLT` | +0.11–0.14 M / +0.18–0.21 M |
| `raddbg` | Past-L3 (`<120` / `<230`) | `grow_slab` (tail of 10 grows) | +10 MiB | `hg` | **42** | 168 KiB (8.2%) | 42 | `BELOW_120_FLT` | +0.23–0.26 M / +0.26–0.29 M |
| `lua` | In-L3 (`<60` / `<115`) | **`xm` (`pre_pool->scratch`)** | +1,196 KiB | **UNADVISED** | **16** | **64 KiB (3.1%)** | 14 | **`BELOW_60_FLT+UNADVISED`** | **+0.08–0.09 M / +0.09–0.10 M** |
| `lua` | In-L3 (`<60` / `<115`) | `pre_pool` (slot 0) | +0 KiB | `hg` | 80 | 320 KiB (15.6%) | 77 | `BELOW_115_POP` | -0.04 M (loss) / +0.03–0.04 M |
| `lua` | In-L3 (`<60` / `<115`) | `hdr_pool` (slot 0) | +0 KiB | `hg` | 109 | 436 KiB (21.3%) | 106 | `BELOW_115_POP` | -0.09 M (loss) / +0.00–0.01 M |
| `lua` | In-L3 (`<60` / `<115`) | `hdr_pool` (slot 1) | +2 MiB | `hg` | 112 | 448 KiB (21.9%) | 81 | `BELOW_115_POP` | -0.09 M (loss) / +0.00–0.01 M |
| `musl` | In-L3 (`<60` / `<115`) | **`xm` (`pre_pool->scratch`)** | +1,196 KiB | **UNADVISED** | **8** | **32 KiB (1.6%)** | 3 | **`BELOW_60_FLT+UNADVISED`** | **+0.10–0.22 M / +0.11–0.23 M** |
| `musl` | In-L3 (`<60` / `<115`) | `hdr_pool` (slot 1) | +2 MiB | `hg` | 107 | 428 KiB (20.9%) | 83 | `BELOW_115_POP` | +0.00–0.04 M / +0.01–0.13 M |
| `lua_1of8` | 8-core worker | `pre_pool` (slot 0) | +0 KiB | `hg` | **6** | 24 KiB (1.2%) | 6 | `BELOW_60_FLT` | *(at `#5268` 2.6 M/THP: ~2.6 M/worker)* |
| `lua_1of8` | 8-core worker | `hdr_pool` (slots 0, 1) | +0, +2 MiB | `hg` | 84, 109 | 336, 436 KiB | 81, 78 | `BELOW_115_POP` | *(covered by `#5268`)* |
| `musl_1of8` | 8-core worker | **`xm` (`pre_pool->scratch`)** | +1,196 KiB | **UNADVISED** | **5** | **20 KiB (1.0%)** | 3 | **`BELOW_60_FLT+UNADVISED`** | *(at `#5268` 2.2 M/THP: ~2.2 M/worker)* |
| `musl_1of8` | 8-core worker | `work_slab`, `hdr_pool` (0, 1) | +0, +0/+2M | `hg` | 102, 108, 103 | 408, 432, 412 KiB | 95, 105, 80 | `BELOW_115_POP` | *(covered by `#5268`)* |

- **Unadvised anonymous VMAs (`summary_part_a_unadvised_vmas.tsv`):** Across all 8 corpora, **`xm` (`5,120 KiB`, `c_wavefront.c:5668`) is the ONLY unadvised VMA that faults a 2 MiB THP** (`Rss = 2,056–2,068 KiB`, `AnonHugePages = 2,048 KiB`, `8–16` 4 KiB pages touched = `97–98.4%` wasted). The only other active unadvised `mmap` is `fn_sig_ext` (`256 KiB`, `Rss = 4 KiB`, `c_wavefront_base.h:3161`), which is `< 2 MiB` (ineligible for 2 MiB THP, though worth explicit `MADV_NOHUGEPAGE` if mTHP is ever enabled).
- **Note on unity `hot_slab` alignment slack:** On `radbin`/`lnk`/`raddbg`, `hot_slab` active `hwm_bytes = 6,258,752 B` (`6,112 KiB < 6 MiB`), with 3 THPs (`6,144 KiB`) in `smaps`. The unused `+6..+8 MiB` alignment slack has `Rss = 0 kB`, `AnonHugePages = 0 kB` in `smaps`, while `mincore()` sees `103–116` read-only shared zero-page PTEs (`nonzero_4k == 0`, zero physical memory zeroed).

### A3. Exact `raddbg` `grow_slab` Overflows (`#5313` Handoff Verification)

Across all 10 tested corpora, **only `raddbg_main.c`** triggers `wf_grow_*_cold` (`0` grows on `sqlite`, `shell`, `radbin`, `lnk`, `lua`, `musl`, `stdio_med`, `lua_1of8`, `musl_1of8`). All 10 grows land in `grow_slab` (`16 MiB` `MADV_HUGEPAGE`), allocating **`10,970,112 B` (`10.46 MiB` → 6 THPs = `12 MiB` zeroed past L3)** and copying **`4,347,145 B` (`4.15 MiB`)** via `memcpy` (matching `#5313`'s `~4.01 MB` / `0.682 M` cyc `memmove`). Full TSV: `summary_part_a_raddbg_grows.tsv`.

| # | Grow Function | Old Cap → New Cap | Live | Alloc Bytes | Copy Bytes (`memcpy`) | `grow_slab.used` After |
|---:|---|---|---:|---:|---:|---:|
| 0 | `wf_grow_macro_tables_cold` | `10,240 → 24,576` | 10,240 | 1,867,776 | 778,240 | 1,867,776 |
| 1 | `wf_grow_ident_tables_cold` | `36,864 → 73,728` | 36,864 | 3,170,304 | 1,585,152 | 5,038,080 |
| 2 | `wf_grow_str_pool_cold` | `393,216 → 1,572,864` | 393,142 | 1,572,864 | 393,142 | 6,610,944 |
| 3 | `wf_grow_lazy_toks_cold` | `81,920 → 163,840` | 81,916 | 819,520 | 409,580 | 7,430,464 |
| 4 | `wf_grow_pp_toks_cold` | `65,536 → 131,072` | 65,441 | 917,952 | 458,087 | 8,348,416 |
| 5 | `wf_grow_data_relocs_cold` | `2,048 → 16,384` | 2,048 | 262,144 | 32,768 | 8,610,560 |
| 6 | `wf_grow_structs_cold` | `2,048 → 4,096` | 2,048 | 163,840 | 81,920 | 8,774,400 |
| 7 | `wf_grow_fn_sigs_cold` | `2,560 → 8,192` | 2,560 | 294,912 | 92,160 | 9,069,312 |
| 8 | `wf_grow_relocs_cold` | `24,576 → 98,304` | 24,576 | 1,573,120 | 393,216 | 10,642,432 |
| 9 | `wf_grow_struct_fields_cold` | `6,144 → 16,384` | 6,144 | 327,680 | 122,880 | **10,970,112** |
| | **Total (10 overflows)** | | | **10,970,112 B (10.46 MiB)** | **4,347,145 B (4.15 MiB)** | **6 THPs (12 MiB)** |

### A4. Exact `MEDIUM_UNIT` `vfs_slab` Free Tail on `<stdio.h>` (`#5349` Cross-Link)

On `hello.c` (`#include <stdio.h>\nint main(void){printf("hi\n");return 0;}\n`, `init_flags = 0x5` = `ALREADY_ZERO | MEDIUM_UNIT`, `wf_libc_late = 1`):

- **2 MiB `vfs_slab` THP (`2,097,152 B`) breakdown (`summary_part_a_medium_vfs_5349.tsv`):**
  - 27 init tables (`t1s_sets` `128 KiB`, `t1_sets` `128 KiB`, `member_l1` `64 KiB`, `l2_idents` `256 KiB`, `members` `512 KiB`, `vfs_ht` `32 KiB`, `label_off` `128 KiB`, `t1_long` `128 KiB`, `hdr_cache`/HTs/cur_dir/switch_cases/arr_info/dirty_ids `~329 KiB`): **`vfs_floor = 1,705,024 B` (`1,665.06 KiB`)**.
  - **Exact free tail after `wf_engine_init_ex`:** **`392,128 B` (`382.94 KiB`)** (matching `#5349`'s `~383 KiB` estimate).
  - After reading `29` headers for `<stdio.h>` (`159,317 B` = `155.58 KiB` of VFS header text): **`vfs_used = 1,864,341 B` (`1,820.65 KiB`)**, leaving **`232,811 B` (`227.35 KiB`) still idle** at exit (with `182/512` 4 KiB pages touched inside that THP).
- **`eng->slab` 4 KiB pages & hardware counters on `stdio_med`:**
  - `eng->slab` faults **`114` distinct 4 KiB pages (`456 KiB`, `100` non-zero)**; across the 31 tables `#5349` proposes packing (`~313 KiB` compact caps), table-level `mincore` touches `76` table-pages (`66` non-zero, `~55–60` distinct 4 KiB pages after boundary sharing), while `tile` (`30` pages), `lazy_tile` (`13`), and remaining tables account for the rest.
  - Because `313 KiB + 155.6 KiB = 468.6 KiB > 382.94 KiB`, packing `~313 KiB` leaves `~70 KiB` for headers in the 2 MiB THP and spills `~86 KiB` (`~22` pages) into 2 `MADV_POPULATE_WRITE` 64 KiB steps — net saving `~35–40` distinct 4 KiB pages and `~40` `BUSTER_WF_FIRST` iovec entries.
  - Stock `stdio_med` baseline (CPU 2, 50 reps, 100.00% running share): **`0.268 ms`** wall, **`0.647 M` `cycles:u`**, **`0.666 M` `cycles:k`** (`clear_page_erms = 16.72%` = `0.111 M`), **`80` minor faults**, **`336` `dTLB-load-misses:u`** (`raw/perf_a/stdio_med.dtlb_on.csv`).

---

## Part B: `#5283` Pre-Faulted `memfd` Scratch Pool Floor (1 Core CPU 2 & 8 Physical Cores 0–7)

### B1. Real Stock `buster-wf-cc` on 8 Physical Cores (CPUs 0–7 via `parrun.c`, 11 Timed Reps + 1 Warmup)

All 8-core runs verified **100% SHA-256 byte-identical `.o` outputs** vs 1-process stock, **100.00% `perf stat` running share**, and **`PERF_RECORD_THROTTLE == 0`**. Full TSV: `summary_part_b_real_8core.tsv`.

| Benchmark (8 physical cores `0–7`) | THP | Wall Median (min–max) | `cycles:u` (M) | `cycles:k` (M) | MinFlt / rep | Peak RSS Sum | `clear_page_erms` `%k` / `M cyc` (`%tot`) | Top Kernel Symbols (`THP=off`) |
|---|---|---:|---:|---:|---:|---:|---:|---|
| `musl` (1,336u) | `on` | **11.272 ms** (11.17–11.41) | 182.43 | 219.69 | 2,624 | 155.3 MB | 73.93% / **162.42 M** (40.4%) | — |
| `musl` (1,336u) | `off` | **7.982 ms** (7.93–8.22) | 166.80 | 79.30 | 20,712 | 67.8 MB | **7.29% / 5.78 M (2.35%)** | `_raw_spin_lock` 14.0%, `clear_page_erms` 7.3%, `do_anonymous_page` 6.0%, `__d_lookup_rcu` 4.0%, `lock_vma_under_rcu` 3.6% |
| `lua` (33u) | `on` | **7.648 ms** (7.55–7.87) | 95.75 | 184.69 | 2,470 | 128.1 MB | 83.36% / **153.96 M** (54.9%) | — |
| `lua` (33u) | `off` | **4.444 ms** (4.27–4.58) | 87.60 | 48.54 | 17,050 | 51.7 MB | **5.37% / 2.61 M (1.91%)** | `_raw_spin_lock` 19.8%, `do_anonymous_page` 6.2%, `clear_page_erms` 5.4%, `ptep_clear_flush` 4.7%, `lock_vma_under_rcu` 4.6% |
| `8x sqlite3` | `on` | **14.044 ms** (13.62–15.24) | 399.27 | 156.16 | 3,126 | 182.6 MB | 68.57% / **107.08 M** (19.3%) | — |
| `8x sqlite3` | `off` | **12.422 ms** (12.20–12.56) | 385.48 | 69.80 | 19,865 | 150.1 MB | **8.87% / 6.19 M (1.36%)** | `_raw_spin_lock` 14.2%, `clear_page_erms` 8.9%, `do_anonymous_page` 6.6%, `next_uptodate_folio` 6.4%, `ptep_clear_flush` 4.8% |

**Key finding on Opus's `#5283` gate question:** Once `THP=off` eliminates the 2 MiB zeroing cliff on 8-core `musl` (`11.272 → 7.982 ms`, matching the `8.00–8.11 ms` baseline), **`clear_page_erms` is already only `7.29%` of kernel cycles (`5.78 M` cyc = `2.35%` of total cycles)**. The dominant kernel cost under `THP=off` is 4 KiB page-allocator/LRU/rmap lock contention (`_raw_spin_lock` `14.0%`, `do_anonymous_page` `6.0%`, `ptep_clear_flush` `3.1%`, `folio_add_lru` `2.9%`, `folio_add_new_anon_rmap` `2.6%`) plus VFS file open/read/write syscalls.

### B2. Exact Part A Measured Class 1 (Overwrite-Before-Read Scratch) vs Class 2 (Zero-Init) Working Sets

Contrary to `#5283`'s initial `~90%` Class 1 / `<10%` Class 2 assumption, Part A's `THP=off` per-arena `mincore()` census shows that **46%–86% of touched anonymous RAM is Class 2 zero-dependent** (`hot_slab`, `dense_slab`, `grow_slab`, `pre_pool`, `hdr_pool`, `vfs_slab` tables, zero-init `slab` arrays):

| Working Set | Workers (`N`) | `THP=on` AnonHugePages / Worker | Class 2 Zero-Init (`ZERO_KB`) | Class 1 Scratch (`SCRATCH_KB`) | Total Touched / Worker | Total Touched Across `N` |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg_1c` | 1 (CPU 2) | 50.0 MiB (25 THPs) | **19,484 KiB (45.9%)** | 22,968 KiB (54.1%) | 42,452 KiB (41.5 MiB) | 41.5 MiB |
| `sqlite_1c` | 1 (CPU 2) | 12.0 MiB (6 THPs) | **4,460 KiB (52.6%)** | 4,020 KiB (47.4%) | 8,480 KiB (8.3 MiB) | 8.3 MiB |
| `stdio_1c` | 1 (CPU 2) | 2.0 MiB (1 THP) | **896 KiB (72.5%)** | 340 KiB (27.5%) | 1,236 KiB (1.2 MiB) | 1.2 MiB |
| `musl_8c` (`musl_1of8`) | 8 (CPUs 0–7) | 16.0 MiB (8 THPs) | **5,608 KiB (85.9%)** | 924 KiB (14.1%) | 6,532 KiB (6.4 MiB) | **51.0 MiB** (43.8 MiB Class 2) |
| `lua_8c` (`lua_1of8`) | 8 (CPUs 0–7) | 14.0 MiB (7 THPs) | **4,736 KiB (78.5%)** | 1,296 KiB (21.5%) | 6,032 KiB (5.9 MiB) | **47.1 MiB** (37.0 MiB Class 2) |
| `sqlite_8c` | 8 (CPUs 0–7) | 12.0 MiB (6 THPs) | **4,460 KiB (52.6%)** | 4,020 KiB (47.4%) | 8,480 KiB (8.3 MiB) | **66.3 MiB** (34.8 MiB Class 2) |

### B3. Clean C `memfd` Scratch Pool Floor (`memfd_parrun` + `memfd_worker`, 31 Timed Reps; 51 on `stdio_1c`)

Parent creates `N` anonymous `memfd_create` descriptors ONCE and pre-faults/poisons every byte (`0xA5`) before the timed `fork+exec` loop. Children map fresh anon (`THP=on` / `THP=off` / `THP=off+MADV_POPULATE_WRITE`) or inherited `memfd` (`MAP_SHARED` / `MAP_SHARED|MAP_POPULATE` / `MAP_PRIVATE`) and clear dirty ranges in userspace via 4× unrolled aligned AVX-512 `vmovdqa64`. Every single run passed **100.00% `perf stat` running share** and **`PERF_RECORD_THROTTLE == 0`**. Full TSV: `summary_part_b_memfd_floor.tsv`.

#### 1-Core Floor (CPU 2: `raddbg_1c`, `sqlite_1c`, `stdio_1c`)

| Case | Mode | Wall Med (ms) | `cyc_u` (M) | `cyc_k` (M) | Total (M) | MinFlt / rep | `clear_page_erms` `%k` / `M cyc` | Delta vs `anon_thp_on` |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg_1c`** | `anon_thp_on` | **1.727** | 0.62 | 8.70 | 9.32 | 79 | 92.77% / **8.070 M** | baseline |
| `raddbg_1c` | `anon_thp_off` | 5.228 | 5.53 | 20.50 | 26.04 | 10,668 | 5.64% / 1.156 M | +3.501 ms |
| `raddbg_1c` | `anon_thp_off_pop` | 3.901 | 0.55 | 18.16 | 18.71 | 55 | 5.63% / 1.022 M | +2.174 ms |
| `raddbg_1c` | `memfd_shared_zero_all` | 4.129 | 12.07 | 10.12 | 22.19 | 10,999 | **0.00% / 0.000 M** | +2.402 ms |
| `raddbg_1c` | `memfd_shared_split` | **3.506** | 8.32 | 10.62 | 18.94 | 10,999 | **0.00% / 0.000 M** | **+1.779 ms (SLOWER)** |
| `raddbg_1c` | `memfd_shared_pop_split` | **1.205** | 1.85 | 4.46 | 6.31 | 386 | **0.00% / 0.000 M** | **-0.522 ms** *(+1.08 ms 4K dTLB → +0.56 ms net)* |
| `raddbg_1c` | `memfd_shared_unzero` | 3.166 | 6.16 | 10.85 | 17.01 | 10,999 | **0.00% / 0.000 M** | +1.439 ms (SLOWER) |
| `raddbg_1c` | `memfd_private_split` | 7.563 | 6.69 | 33.65 | 40.33 | 10,999 | 3.43% / 1.154 M | +5.836 ms (COW storm) |
| **`sqlite_1c`** | `anon_thp_on` | **0.203** | 0.17 | 0.99 | 1.16 | 60 | 62.95% / **0.620 M** | baseline |
| `sqlite_1c` | `anon_thp_off` | 0.880 | 1.36 | 3.08 | 4.44 | 2,175 | 7.91% / 0.243 M | +0.677 ms |
| `sqlite_1c` | `anon_thp_off_pop` | 0.580 | 0.17 | 2.63 | 2.79 | 55 | 8.28% / 0.217 M | +0.377 ms |
| `sqlite_1c` | `memfd_shared_zero_all` | 0.744 | 1.67 | 2.33 | 4.00 | 2,239 | 0.41% / 0.009 M | +0.541 ms |
| `sqlite_1c` | `memfd_shared_split` | 0.713 | 1.47 | 2.36 | 3.83 | 2,241 | **0.00% / 0.000 M** | +0.510 ms (SLOWER) |
| `sqlite_1c` | `memfd_shared_pop_split` | **0.306** | 0.40 | 1.18 | 1.58 | 121 | 1.10% / 0.013 M | **+0.103 ms (SLOWER)** |
| `sqlite_1c` | `memfd_shared_unzero` | 0.664 | 1.22 | 2.36 | 3.58 | 2,241 | 0.26% / 0.006 M | +0.461 ms (SLOWER) |
| `sqlite_1c` | `memfd_private_split` | 1.078 | 1.41 | 4.46 | 5.88 | 2,241 | 5.23% / 0.234 M | +0.875 ms |
| **`stdio_1c`** | `anon_thp_on` | **0.105** | 0.09 | 0.44 | 0.53 | 54 | 13.88% / **0.061 M** | baseline |
| `stdio_1c` | `anon_thp_off` | 0.203 | 0.26 | 0.74 | 1.00 | 363 | 4.92% / 0.036 M | +0.098 ms |
| `stdio_1c` | `anon_thp_off_pop` | 0.162 | 0.09 | 0.69 | 0.78 | 54 | 5.36% / 0.037 M | +0.057 ms |
| `stdio_1c` | `memfd_shared_zero_all` | 0.186 | 0.31 | 0.63 | 0.94 | 367 | 0.70% / 0.004 M | +0.081 ms |
| `stdio_1c` | `memfd_shared_split` | 0.181 | 0.29 | 0.63 | 0.92 | 368 | 0.60% / 0.004 M | +0.076 ms (SLOWER) |
| `stdio_1c` | `memfd_shared_pop_split` | **0.122** | 0.13 | 0.47 | 0.60 | 59 | 0.80% / 0.004 M | **+0.017 ms (SLOWER)** |
| `stdio_1c` | `memfd_shared_unzero` | 0.172 | 0.24 | 0.64 | 0.87 | 368 | 0.30% / 0.002 M | +0.067 ms (SLOWER) |
| `stdio_1c` | `memfd_private_split` | 0.229 | 0.29 | 0.89 | 1.18 | 369 | 3.61% / 0.032 M | +0.124 ms |

#### 8 Physical Cores Floor (CPUs 0–7: `musl_8c`, `lua_8c`, `sqlite_8c`)

| Case | Mode | Wall Med (ms) | `cyc_u` (M) | `cyc_k` (M) | Total (M) | MinFlt / rep | `clear_page_erms` `%k` / `M cyc` | Delta vs `anon_thp_off` | % of Real 8c `THP=off` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl_8c`** | `anon_thp_on` | 4.663 | 3.82 | 173.90 | 177.72 | 480 | 94.37% / **164.11 M** | +2.669 ms | — |
| `musl_8c` | `anon_thp_off` | **1.994** | 8.01 | 48.51 | 56.52 | 13,478 | 3.95% / 1.916 M | baseline | *(real: 7.982 / 8.11 ms)* |
| `musl_8c` | `anon_thp_off_pop` | 1.833 | 1.44 | 52.62 | 54.06 | 414 | 3.01% / 1.584 M | -0.161 ms | -2.0% |
| `musl_8c` | `memfd_shared_zero_all` | 1.822 | 40.21 | 16.91 | 57.12 | 13,876 | 0.78% / 0.132 M | -0.172 ms | -2.2% |
| `musl_8c` | **`memfd_shared_split`** | **1.513** | 27.12 | 16.57 | 43.69 | 13,869 | **0.88% / 0.146 M** | **-0.481 ms** | **-6.0% (`-5.9%` vs 8.11)** |
| `musl_8c` | **`memfd_shared_pop_split`** | **1.338** | 29.81 | 9.50 | 39.31 | 804 | **2.24% / 0.213 M** | **-0.656 ms** | **-8.2% (`-8.1%` vs 8.11)** |
| `musl_8c` | `memfd_shared_unzero` *(upper bound)* | 0.796 | 7.78 | 15.49 | 23.27 | 13,869 | 0.44% / 0.068 M | -1.198 ms | *(-15.0%; impossible w/ 86% Class 2)* |
| `musl_8c` | `memfd_private_split` | 3.025 | 10.29 | 98.91 | 109.20 | 13,877 | 1.72% / 1.701 M | **+1.031 ms (COW)** | +12.9% regression |
| **`lua_8c`** | `anon_thp_on` | 3.980 | 3.76 | 146.73 | 150.49 | 467 | 93.33% / **136.94 M** | +2.234 ms | — |
| `lua_8c` | `anon_thp_off` | **1.746** | 7.49 | 43.55 | 51.04 | 12,479 | 3.87% / 1.685 M | baseline | *(real: 4.444 ms)* |
| `lua_8c` | `anon_thp_off_pop` | 1.636 | 1.30 | 45.67 | 46.97 | 406 | 2.65% / 1.210 M | -0.110 ms | -2.5% |
| `lua_8c` | `memfd_shared_zero_all` | 1.517 | 32.58 | 15.89 | 48.48 | 12,829 | 0.72% / 0.114 M | -0.229 ms | -5.2% |
| `lua_8c` | `memfd_shared_split` | **1.162** | 20.46 | 15.27 | 35.73 | 12,830 | **0.73% / 0.112 M** | **-0.584 ms** | -13.1% |
| `lua_8c` | `memfd_shared_pop_split` | **0.963** | 16.98 | 8.70 | 25.69 | 773 | **0.39% / 0.034 M** | **-0.783 ms** | -17.6% |
| `lua_8c` | `memfd_shared_unzero` | 0.753 | 7.23 | 14.58 | 21.80 | 12,837 | 0.28% / 0.041 M | -0.993 ms | -22.3% |
| `lua_8c` | `memfd_private_split` | 2.723 | 9.37 | 85.62 | 94.99 | 12,846 | 1.58% / 1.353 M | **+0.977 ms (COW)** | +22.0% regression |
| **`sqlite_8c`** | `anon_thp_on` | 3.379 | 4.12 | 118.33 | 122.45 | 454 | 93.30% / **110.40 M** | +0.694 ms | — |
| `sqlite_8c` | `anon_thp_off` | **2.685** | 10.27 | 71.05 | 81.32 | 17,371 | 7.50% / 5.329 M | baseline | *(real: 12.422 ms)* |
| `sqlite_8c` | `anon_thp_off_pop` | 2.536 | 2.31 | 76.54 | 78.85 | 415 | 6.07% / 4.646 M | -0.149 ms | -1.2% |
| `sqlite_8c` | `memfd_shared_zero_all` | 2.673 | 73.29 | 21.24 | 94.53 | 17,894 | 0.86% / 0.183 M | -0.012 ms | -0.1% |
| `sqlite_8c` | `memfd_shared_split` | **1.367** | 23.07 | 20.02 | 43.09 | 17,886 | **0.46% / 0.092 M** | **-1.318 ms** | -10.6% |
| `sqlite_8c` | `memfd_shared_pop_split` | **0.887** | 16.53 | 10.37 | 26.89 | 934 | **0.20% / 0.021 M** | **-1.798 ms** | -14.5% |
| `sqlite_8c` | `memfd_shared_unzero` | 0.972 | 10.02 | 19.29 | 29.31 | 17,894 | 0.22% / 0.042 M | -1.713 ms | -13.8% |
| `sqlite_8c` | `memfd_private_split` | 4.043 | 12.63 | 135.03 | 147.66 | 17,892 | 3.69% / 4.983 M | **+1.358 ms (COW)** | +10.9% regression |

### B4. Kernel Mechanism Behind the `#5283` Result

1. **Why `MAP_SHARED` pre-faulted `memfd` cuts `cyc_k` by `3–5×` vs `anon_thp_off`:** Under `anon_thp_off` (`musl_8c`), `clear_page_erms` is only `3.95%` (`1.92 M` cyc); the real kernel bottleneck (`48.51 M` kCyc) is 8-core buddy-allocator / LRU spinlock contention (`_raw_spin_lock` `35.89%`, `do_anonymous_page` `30.51%`, `folio_add_lru` `3.80%`). Pre-faulted `MAP_SHARED` `memfd` never allocates or frees physical pages, replacing `do_anonymous_page` with `filemap_get_entry` (`16.57 M` demand) or `filemap_map_pages` (`9.50 M` `MAP_POPULATE`) and dropping `clear_page_erms` to `0.07–0.21 M` (`-99.9%` vs `THP=on`).
2. **Why `musl_8c` still misses the `>= 10%` (`>= 0.80 ms`) gate:** Because `85.9%` of a `musl` worker's touched RAM is Class 2 zero-dependent (`43.8 MiB` across 8 cores > 32 MiB L3), AVX-512 `vmovdqa64` re-zeroing burns `+19.1–21.8 M` user cycles, leaving `-0.481 ms` (`-6.0%`) demand or `-0.656 ms` (`-8.2%`) oracle-HWM `MAP_POPULATE`. Meanwhile `MAP_PRIVATE` triggers `copy_mc_enhanced_fast_string` (`31.8%` of `98.9 M` kCyc) and regresses `+1.031 ms`.
3. **Why `#5249` / `#5268` dominate `#5283`:** Under `make -j8`, `--scratch-fd` already requires a persistent per-slot launcher to hold open `memfd`s across invocations—almost the full lifecycle of `#5249`'s persistent worker server, which eliminates **all** `1.994 ms` of allocation/fault/teardown plus `fork+exec` and per-worker preamble re-captures, while `#5268` (`--jobs 8` parent-fork COW) achieves arena reuse and shared preamble pages inside one batch invocation with zero persistent daemon.

---

## Inventory

- `provenance.txt`: host hardware, kernel, THP/mTHP/shmem sysfs, Clang 23.1.4, `buster` HEAD (`e994f006`), build commands, and binary SHA-256s.
- `summary_part_a_{corpora,arenas,thps,raddbg_grows,medium_vfs_5349,unadvised_vmas}.tsv`: complete Part A tables.
- `summary_part_b_{real_8core,memfd_floor}.tsv`: complete Part B tables.
- `scripts/`: `wf_census_probe.h`, `make_probe.py`, `census_probe.patch`, `thpoff.c`, `parrun.c`, `memfd_worker.c`, `memfd_parrun.c`, and all 5 measurement runner scripts.
- `raw/`: unmodified `/proc/self/smaps`, `mincore` TSVs, `parity_sha256.tsv`, `perf stat -x,` CSVs, `perf report` kernel profiles, and before/after host-load logs.
- `SHA256SUMS`: SHA-256 digests of every file in this record.

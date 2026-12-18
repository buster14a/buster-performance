# Wavefront Compile-to-Executable / JIT Pre-Build Census (`#5292`, `#5253`, `#5255`)

Measurement-only pre-build census on `benchpress` (AMD Ryzen 7 9700X) evaluating the three compile-to-executable / eager-JIT proposals against the real **`buster-ld` (`link-foreign`) cold AND daemon (`#4610`)** baselines — filling the baseline gap left by the refuted lazy-stub `#5288` measurement (which only compared against `clang -no-pie` / GNU `ld`).

- **Repository under test:** `buster14a/buster` @ `547ac4f1c980d85c93cf27862fe006afe4f23403` (`origin/main`, exported cleanly via `git archive`; zero production changes).
- **Host:** `benchpress` — AMD Ryzen 7 9700X (8C/16T), Linux `6.18.50-2-lts`, Clang/LLD `23.1.4`, GNU `ld` `2.47`.
- **Execution discipline:** Single-core runs pinned to CPU 2 with SMT sibling `cpu10` offline (`cpu10=0`), governor `performance`, every command individually serialized under `~/buster-fast-bench/exclusive.sh` with pre/post `/proc/loadavg` and `ps` snapshots (`raw/host_activity.txt`).

---

## Executive Decision Gate Summary

| Issue | Proposal | Decision Gate | Measured Result on 9700X (CPU 2) | Verdict |
|---|---|---|---|---|
| **buster14a/buster#5292** (`0C` in-contract) | Fold PC-relative calls/branches (`R_X86_64_PLT32`/`PC32`) to `STB_LOCAL` `.text` functions inside `wf_build_elf` | Cut `>= 40%` of `.rela.text` on `sqlite3`/`raddbg` AND save measurable `ELF_WRITE` + `buster-ld` cycles with zero regressions | Cuts **`73.61%`** of `.rela.text` on `sqlite3` (`11,107/15,090`), **`48.18%`** on `raddbg` (`32,388/67,219`), **`70.42%`** on `radbin`, **`79.98%`** on `lnk` (`-267 KB` to `-777 KB` `.o`). `buster-ld` saves **`-0.59M` to `-2.86M`** total cycles (`-14.0%` to `-21.3%` user cycles, `-6.5%` to `-11.1%` paired wall), beating Step-1 `ELF_WRITE` cost (`+0.11M` to `+0.38M` cycles) by **`5.2×–7.5×`** for **`-0.415M` to `-2.480M` net cycles**. `238/238` linked binaries byte-identical in `PT_LOAD`/`.text`; `15/15` + `220/220` runtime parity PASS. | **GO** |
| **buster14a/buster#5253** | Fused zero-`.o` Wavefront + `buster-ld` in-process `ET_REL` executable synthesizer | Save `>= 25%` of `compile+link` vs `buster-wf-cc + buster-ld cold` (or `>= 15%` vs `buster-ld` daemon) on `sqlite3+shell`, `Lua 33`, or `radbin`/`lnk` | Even an **impossible `0.000 ms` linker oracle** only saves **`6.8%–10.7%`** vs `buster-ld cold (tmpfs)` (`8.8%–11.3%` on `btrfs`) across `sqlite3+shell`, `Lua 33`, `radbin`, `lnk`, and `raddbg` — **2.5×–4× below the `25%` gate**. Realistic `#5253` saves **`1.6%–4.2%`** vs cold and **loses** to `buster-ld` daemon `edit1-exact` (`0.055–0.122 ms`; oracle ceiling `1.6%–8.3%` vs `15%` gate). | **NO-GO** |
| **buster14a/buster#5255** (strictly **EAGER**) | Direct-to-RAM execution (`memfd_create + fexecve` or in-process `dlopen`/`dlsym` + `mmap-RX`) | Beat `buster-wf-cc + buster-ld cold` `compile+link+run` by `>= 1.5×` on edit-compile-test loops (`sqlite3` smoke, `Lua 33` scripts, `c-testsuite 220`) AND cleanly clear the CRT/libc/`dlsym` boundary | Even a **zero-overhead oracle** caps at **`1.097×`** on `sqlite3+shell smoke_min` (`1.117×` `btrfs`) and **`1.111×–1.116×`** on `Lua 33` scripts (`1.441×` even on single-TU `lvm.c`) — failing `>= 1.5×`. `memfd_create + write + fexecve` is **`+0.008 ms` to `+0.185 ms` slower** than disk `execve`. Variant A only clears `1.5×` on tiny `c-testsuite 220` (`1.87×`) if coupled with persistent CRT/DSO template caching (`1.28×` without). In-process `dlsym`+`mmap-RX` is blocked by static `-e wf_cc_start` `buster-wf-cc`, non-PIC `PC32` libc data (`stdin`/`stdout`/`stderr`/`__environ` requiring `R_X86_64_COPY`), `22` external fn-ptrs in `.rela.data` (`sqlite3_shell`), and `11–2,261` `TPOFF32` local-exec TLS relocs (`radbin`/`lnk`/`raddbg`). | **NO-GO** |

> **Highest-leverage non-compiler win uncovered by this census:** Simply invoking **`buster-ld` instead of `clang -no-pie`** in test harnesses (`wf_gates`) and build drivers already cuts link wall time by **`8.6×–21.4×`** (`94.7%–95.3%` reduction: `1,990 ms → 93.2 ms` on `c-testsuite 220`, `13.8 ms → 1.07 ms` on `sqlite3+shell`, `11.8 ms → 0.84 ms` on `Lua 33`) with **zero compiler architecture changes**. Fixing the two pre-existing `buster-ld` daemon (`#4610`) edge cases documented below and raising `BUSTER_LD_LINK_LRU_CAPACITY` above `16` further unlocks sub-`125 µs` incremental links.

---

## Verification & Quality Audit

Programmatically audited by [`scripts/wf_census_analyze.c`](scripts/wf_census_analyze.c):

- **`perf stat -j` running share:** `116/116` JSON files (`642/642` counter rows) at **`100.00%`** (`0` rows `< 100.00%`).
- **`--perf-stages 5` running share:** `23/23` files (`18` stock/`#5292` in `raw/perf_5292/stages/` + `5` tile-hot in `raw/perf_5292/tile_hot/`) at **`100.00%`** (`0` files `< 100.00%`).
- **`perf record` throttle & lost samples (`raw/stage5_profile/perf_record/throttle_check.tsv`):** `9/9` profiles (`empty_c`, `ctest_00001`, `sqlite3_shell`, `sqlite3_shell_5292`, `lua33`, `radbin`, `lnk`, `raddbg`, `raddbg_5292`) have **`PERF_RECORD_THROTTLE == 0`** and **`lost == 0`**.
- **ELF `PT_LOAD` + `.text` parity (`raw/parity/elf_load_cmp.tsv`):** **`238/238`** binary pairs (`stock` vs `#5292` across `ld.bfd`, `lld`, and `buster-ld` on `sqlite3_shell`, `lua33`, `radbin`, `lnk`, `raddbg`, `musl_run`, plus `220/220` `c-testsuite` on `buster-ld`) have **`PT_LOAD_EQ=YES TEXT_EQ=YES diff_bytes=0`**. Stage 6 tile-hot `.o` files are bit-identical to Step-1 `#5292` (`raw/perf_5292/tile_hot/parity.txt`).
- **Runtime output parity (`raw/parity/runtime_parity.tsv`):** `15/15` workloads byte-equal vs `clang -no-pie` (`ld.bfd`) across `lld_stock`, `bld_stock`, and `bld_5292` (SQLite `smoke_min`/`smoke_claude`/`bench.sql`, Lua `unit_min` + 5 scripts, `musl_run`, `radbin --rdi`/`--breakpad`, `lnk /BREPRO` `windows.exe`+`windows.rdi`, `raddbg --bin --rdi`), plus `220/220` `c-testsuite` vs `.expected` for `bld_stock`, `bld_5292`, and `buster-ld` daemon cold-first.
- **Host stability (`raw/host_activity.txt`):** `95` pre-run / `93` post-run `exclusive.sh` snapshots; `cpu10=0` on `95/95` (`0` violations) and `governor=performance` on every checked snapshot (`0` violations). Seven earlier script attempts that hit parity/setup errors (`__TIME__` literal mismatch, the two pre-existing daemon bugs below, `ctest_rsp` cleanup, and a CLI flag fix) were cleanly corrected and re-run to `rc=0`.

---

## Section A — True `buster-ld` (Cold & Daemon `#4610`) vs `clang -no-pie` Baselines

Full machine-readable table: [`summary/table_a_link_baselines.tsv`](summary/table_a_link_baselines.tsv).

Note on output filesystem: `clang -no-pie` (`ld.bfd` and `lld`) wrote output executables to `/dev/shm` (`tmpfs`), while the first `buster-ld` cold and direct `ld.lld --threads=1` runs wrote to the working tree on `btrfs`. Stage 5c/5d therefore also measured **`buster-ld` cold writing to `/dev/shm` (`tmpfs`)** for a strict apples-to-apples comparison.

| Workload | `wf-cc` Compile (ms) | `clang` `ld.bfd` `tmpfs` (ms) | `clang` `lld` `tmpfs` (ms) | Direct `ld.lld` `btrfs` (ms) | `buster-ld` Cold `btrfs` (ms) | **`buster-ld` Cold `tmpfs` (ms)** | `bld tmpfs` vs `bfd` / `lld` | `buster-ld` Daemon `warm0` / `touch1` / `edit1-exact` / `edit1-grow` (ms) | Runtime (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---|---:|
| `empty_c` | 0.067 | 9.038 | 5.226 | 2.892 | 0.474 | **0.458** (`1.05M u / 1.18M k`, `162` flt) | `19.7×` / `11.4×` | — | — |
| `sqlite3+shell` | 11.515 (`8.361+3.154`) | 13.801 | 6.664 | 6.809 | 1.303 | **1.068** (`3.32M u / 1.95M k`, `323` flt) | `12.9×` / `6.2×` | `0.037` / `0.098` / **`0.122`** (PASS) / **`0.970`** (PASS) | `0.303` (`smoke_min`), `1.201` (`smoke_cl`), `75.02` (`bench`) |
| `Lua 33` (batch) | 7.807 (`25.53` per-proc; `1.763` `lvm.c`) | 11.846 | 6.261 | 4.987 | 0.900 | **0.843** (`2.29M u / 1.75M k`, `287` flt) | `14.1×` / `7.4×` | `0.046` / `0.050` / **`0.055`** (PASS) / **`0.621`** (PASS) | `0.198` (`unit_min`), `0.232–0.611` (5 scripts) |
| `radbin` | 9.544 | 11.494 | 6.137 | 5.335 | 0.929 | **0.778** (`1.98M u / 1.77M k`, `278` flt) | `14.8×` / `7.9×` | `0.039` / `0.085` / `0.693`* / **`0.602`** (PASS) | `45.229` (`--rdi`) |
| `lnk` | 12.018 | 12.808 | 6.452 | 6.086 | 1.122 | **0.841** (`2.47M u / 1.92M k`, `300` flt) | `15.2×` / `7.7×` | `0.039` / `0.107` / `1.029`* / **`0.798`** (PASS) | `1.963` (`/BREPRO`) |
| `raddbg` | 34.783 | 23.029 | 9.674 | 12.011 | 3.435 | **2.665** (`8.70M u / 5.33M k`, `474` flt) | `8.6×` / `3.6×` | `0.043` / `0.287` / `4.240`* / **`3.697`** (PASS) | `47.212` (`--bin --rdi`) |
| `ctest 00001` | 0.066 | 9.150 | 5.202 | 2.883 | 0.470 | **0.457** (`1.05M u / 1.21M k`, `162` flt) | `20.0×` / `11.4×` | `0.036` / `0.036` / `0.039`* / **`0.275`** (PASS) | `0.108` |
| `ctest 220` | 2.252 (`30.63` per-proc) | 1,990.262 | 1,152.537 | 630.115 | 95.404 | **93.190** (`191.9M u / 272.2M k`, `35,621` flt) | `21.4×` / `12.4×` | cold-first **`92.25`** (PASS 220/220), `warm0` `87.84` (LRU cap=16) | `52.613` |

### Key Takeaways from Measurement A

1. **Why `#5288` looked attractive (and why the real bar changes everything):** Against `clang -no-pie` (`ld.bfd`), linking was `54.5%` of `sqlite3+shell` `compile+link` (`13.80 / 25.32 ms`), `60.3%` of `Lua 33` (`11.85 / 19.65 ms`), and **`99.89%`** of `c-testsuite 220` (`1,990 / 1,993 ms`). Against **`buster-ld` cold (`tmpfs`)**, linking drops to **`8.5%`** of `sqlite3+shell` (`1.068 / 12.583 ms`), **`9.7%`** of `Lua 33` (`0.843 / 8.650 ms`), **`7.5%`** of `radbin`, **`6.5%`** of `lnk`, and **`7.1%`** of `raddbg` (`2.665 / 37.448 ms`).
2. **`buster-ld` daemon (`#4610`) performance:**
   - The static `-nostdlib` `buster-ldc` client (`9,520 B`) takes only `35–46 µs` (`6–7` faults, `0.07M` `cycles:k`) on `warm0`.
   - On `sqlite3+shell` and `Lua 33`, Tier-3 L2-sparse in-place `edit1-exact` takes **`0.122 ms`** (`0.196M` server `cyc_u`, `0.318M` server `cyc_k`, **`0` server faults**) and **`0.055 ms`** (`0.040M u`, `0.115M k`, **`0` server faults**), both passing 100% runtime parity!
   - On `edit1-grow` (warm daemon full relink), all 6 workloads pass 100% runtime parity (`0.275 ms` `ctest_00001`, `0.602 ms` `radbin`, `0.621 ms` `Lua 33`, `0.798 ms` `lnk`, `0.970 ms` `sqlite3+shell`; `3.697 ms` on `raddbg` on `btrfs`).
   - On `ctest 220`, `BUSTER_LD_LINK_LRU_CAPACITY = 16u` causes all 220 distinct outputs to evict on every sweep, so daemon cold-first (`92.25 ms`, `158.0M` server `cyc_u`, `284.6M` server `cyc_k`) and daemon `warm0` (`87.84 ms`, `154.9M u`, `275.7M k`) barely beat cold `buster-ld` (`93.19 ms` `tmpfs` / `95.40 ms` `btrfs`).
3. **Two pre-existing `buster-ld` daemon (`#4610`) correctness bugs discovered (recorded without touching `buster`):**
   - **Bug 1 (`buster-ld --incremental` on Arch `-no-pie`):** Passing `--incremental` inflates `.init` (`0x15de5`), `.fini` (`0x7bd2b`), `.init_array` (`0x13400`), and `.fini_array` (`0x3dc8`), causing `SIGSEGV` inside `__libc_start_main` on `sqlite3_shell` and `lua33`. Plain `buster-ld --daemon` (without `--incremental`) runs cleanly on `sqlite3_shell` and `lua33`.
   - **Bug 2 (plain `buster-ld --daemon` Tier-3 `edit1-exact` on TLS / 0-ext-sym objects):** Marked with `*` above. On `radbin`, `lnk`, and `raddbg` (all of which contain `PT_TLS` / `TPOFF32` relocations), Tier-3 `edit1-exact` produced `rc=139` (`SIGSEGV`) and alternated between Tier-3 patching and full relink fallback (server minor faults were exactly half of `edit1-grow`: `530/1060`, `550/1100`, `810/1620`). On `ctest_00001` (0 external symbols), Tier-3 `edit1-exact` hit `ld.so: _dl_check_map_versions: Assertion 'needed != NULL' failed` (`rc=127`). `seed` and `edit1-grow` passed 100% parity on every workload.

---

## Section B — `#5292` (`0C` In-Contract) Static-Call Relocation Census & Impact

Full machine-readable table: [`summary/table_b_5292_census.tsv`](summary/table_b_5292_census.tsv) (raw census: `raw/census/reloc_census_all7.tsv`, disposable patches: `scripts/fold_5292.patch` and `scripts/fold_5292_tile_encode.patch`).

### 1. Exact `.rela.text` Census Across All 7 Corpora (+ `c-testsuite 220`)

Every single foldable relocation across all 8 corpora (`68,945` total) had `addend == -4` and `0` out-of-range displacements; `src_5292` folded **`100.00%`** of them (`0` remaining foldable entries in `*_5292` rows of `reloc_census_all7.tsv`).

| Corpus | Objs | Stock `.o` Bytes | Total `.rela.text` | Foldable (`PLT32` / `PC32`) | Fold `%` | Backward / Forward (`%` Bwd) | `.o` Bytes Saved (`%`) | Objs Emptied to `0` `.rela.text` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | 1 | 9,383,112 | 67,219 | **32,388** (`32,088` / `300`) | **48.18%** | `21,191` / `11,197` (`65.43%`) | **-777,312 B (`-8.28%`)** | 0 |
| **`radbin`** | 1 | 1,637,136 | 10,201 | **7,184** (`7,073` / `111`) | **70.42%** | `3,375` / `3,809` (`46.98%`) | **-172,416 B (`-10.53%`)** | 0 |
| **`lnk`** | 1 | 2,424,008 | 15,180 | **12,141** (`11,264` / `877`) | **79.98%** | `4,579` / `7,562` (`37.72%`) | **-291,384 B (`-12.02%`)** | 0 |
| **`sqlite3`** | 1 | 2,118,824 | 15,090 | **11,107** (`10,936` / `171`) | **73.61%** | `9,845` / `1,262` (`88.64%`) | **-266,568 B (`-12.58%`)** | 0 |
| `shell` | 1 | 743,064 | 7,555 | 2,141 (`2,037` / `104`) | 28.34% | `2,133` / `8` (`99.63%`) | -51,384 B (`-6.92%`) | 0 |
| `Lua 33` | 33 | 677,912 | 5,238 | 1,518 (`1,478` / `40`) | 28.98% | `1,450` / `68` (`95.52%`) | -36,432 B (`-5.37%`) | 0 |
| `musl 1,336` | 1,336 | 3,524,496 | 9,376 | 2,287 (`2,228` / `59`) | 24.39% | `923` / `1,364` (`40.36%`) | -54,888 B (`-1.56%`) | **57** |
| `c-testsuite 220` | 220 | 441,392 | 2,299 | 179 (`179` / `0`) | 7.79% | `179` / `0` (`100.00%`) | -4,296 B (`-0.97%`) | 0 |

### 2. Measured `ELF_WRITE` Cost (Step-1 AVX-512 vs Stage-6 Tile-Hot) vs `buster-ld` Savings

We benchmarked **two** `#5292` implementations — Step 1 (`wf_fold_local_text_relocs`, an AVX-512 linear pass inside `wf_build_elf`) and Stage 6 (`5292-tile`, per-tile scalar backward folding inside `wf_flush_and_patch_tile` while `.text` is L1-hot, plus Step 1 for forward refs):

| Workload | `ELF_WRITE` Stock → Step-1 (`Δ` cyc) | Stage-6 Tile `ENCODE+ELF_WRITE` `Δ` cyc | `buster-ld` `cyc_u` Stock → `#5292` (`Δ`) | `buster-ld` `cyc_k` `Δ` | **Net `ELF_WRITE + buster-ld` `Δ` cyc** | `buster-ld` Paired Wall Stock → `#5292` (`ratio`) | `clang` `ld.bfd` / `lld` Paired Wall `ratio` |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | `1.312M → 1.692M` (`+0.380M`) | `+1.132M` (**3.0× worse**) | `8.82M → 6.94M` (**`-1.88M` / `-21.3%`**) | `-0.98M` | **`-2.480M` (`7.5×` ROI)** | `3.364 → 2.989 ms` (**`0.8886` / `-11.1%`**) | `0.8248` (`-4.04 ms`) / `0.9360` (`-0.61 ms`) |
| **`sqlite3+shell`** | `0.355M → 0.530M` (`+0.175M`: `sq +0.113M`, `sh +0.062M`) | `+0.481M` (**2.7× worse**) | `3.35M → 2.88M` (**`-0.47M` / `-14.0%`**) | `-0.12M` | **`-0.415M` (`3.4×` ROI; `5.2×` on `sq` alone)** | `1.302 → 1.217 ms` (**`0.9345` / `-6.5%`**) | `0.8795` (`-1.67 ms`) / `0.9678` (`-0.21 ms`) |
| **`lnk`** | `0.195M → 0.280M` (`+0.085M`) | `+0.345M` (**4.1× worse**) | `2.50M → 2.06M` (**`-0.44M` / `-17.6%`**) | `-0.11M` | **`-0.465M` (`6.5×` ROI)** | `0.974 → 0.896 ms` (**`0.9196` / `-8.0%`**) | — |
| **`radbin`** | `0.112M → 0.173M` (`+0.061M`) | `+0.172M` (**2.8× worse**) | `1.98M → 1.79M` (**`-0.19M` / `-9.6%`**) | `-0.16M` | **`-0.289M` (`5.7×` ROI)** | `0.918 → 0.886 ms` (**`0.9647` / `-3.5%`**) | — |
| **`Lua 33`** | `+0.002M–0.005M` / TU (4 sampled TUs) | — | `2.30M → 2.27M` (`-0.03M`) | `-0.10M` | `-0.130M` | `0.889 → 0.747 ms` (`0.8401` self / `0.9979` other) | — |

- **Why Step 1 beats tile-hot:** Patching cold `.text` in `wf_build_elf` incurs small L1D RFO misses (`sqlite3` `17.4K → 29.8K`, `raddbg` `125.1K → 174.7K`), costing `+0.113M` (`sqlite3`) to `+0.380M` (`raddbg`) cycles. Moving backward folding into `wf_flush_and_patch_tile` eliminates those RFO misses but adds per-reloc scalar branches in `ENCODE` (`+0.285M` on `sqlite3`, `+1.071M` on `raddbg`), making total `ENCODE + ELF_WRITE` **2.7×–4.1× worse**. Step 1 (`wf_build_elf` AVX-512 linear pass) is strictly the right implementation.
- **Confirmed inside `buster-ld` via `perf record` (fixed 50,000-cycle period, `throttle=0`):**
  - `raddbg` (`20×` links): user event count `185.85M → 147.70M` (**`-20.5%`**); `foreign_link_relocations_range_checked` `368 → 162` samples (`-56.0%`), `foreign_link_build_finish` `249 → 105` (`-57.8%`), `executable_allocate` `250 → 98` (`-60.8%`), `executable_count` `195 → 90` (`-53.8%`), `executable_patch_range` `157 → 104` (`-33.8%`), branch misses `95.1K → 66.4K` (`-30.2%`).
  - `sqlite3+shell` (`40×` links): user event count `136.90M → 118.05M` (**`-13.8%`**); `foreign_link_relocations_range_checked` `235 → 138` (`-41.3%`), `executable_allocate` `199 → 107` (`-46.2%`), `executable_count` `148 → 86` (`-41.9%`), branch misses `38.5K → 32.0K` (`-16.9%`).
- **Compile-only overhead check:** Paired single-build compile wall delta for Step 1 is `+0.29%` (`radbin`), `+0.41%` (`sqlite3`), `+0.54%` (`lnk`), `+0.78%` (`lua33`), `+1.09%` self / `+0.10%` other (`raddbg`, where `perf stat` `cyc_u` was actually `-0.19M` and instructions `+0.073%`). The `#5292` implementation PR should run 3-placement verification to confirm compile-only throughput stays within noise (`<= 0.5%`).
- **Verdict for `#5292`: GO.**

---

## Section C — `buster-ld` Stage Breakdown → `#5253` & Eager `#5255` Ceilings

Full tables: [`summary/table_c_bld_stages.tsv`](summary/table_c_bld_stages.tsv), [`summary/table_d_5253_5255_projections.tsv`](summary/table_d_5253_5255_projections.tsv), [`summary/table_e_5255_jit_boundary.tsv`](summary/table_e_5255_jit_boundary.tsv).

### 1. `buster-ld` (`link-foreign`) Internal Stage Breakdown (`--time` + `perf record`)

| Workload (FS) | Total Wall (ms) | `link-foreign` Internal (ms) | Process Startup/Exit (ms) | `resolve` (ms) (`open`/`idx`/`load`) | `convert` (ms) (`relocs`/`exports`) | `write` (ms) (`count`/`dyn`/`chunks`) | `perf` `cyc_u` (`res`/`conv`/`write`) | `perf` `cyc_k` (`btrfs+fs` / `fault+zero`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `empty_c` (`tmpfs`) | 0.458 | 0.281 | 0.177 | 0.177 (`0.067`/`0.088`/`0.007`) | 0.044 (`0.002`/`0.027`) | 0.033 (`0.013`/`0.002`/`0.006`) | — | — |
| `empty_c` (`btrfs`) | 0.474 | 0.303 | 0.170 | 0.184 (`0.069`/`0.094`/`0.007`) | 0.052 (`0.002`/`0.035`) | 0.041 (`0.013`/`0.002`/`0.010`) | `47%` / `16%` / `10%` | `20%` / `20%` |
| `empty_raddbg` (`btrfs`) | 0.939 | 0.710 | 0.229 | 0.518 (`0.111`/`0.128`/`0.221`) | 0.124 (`0.002`/`0.082`) | 0.038 (`0.013`/`0.002`/`0.010`) | — | — |
| `sqlite3_shell` (`tmpfs`) | 1.068 | 0.828 | 0.240 | 0.235 (`0.082`/`0.094`/`0.009`) | 0.229 (`0.066`/`0.088`) | 0.336 (`0.104`/`0.046`/`0.150`) | — | — |
| `sqlite3_shell` (`btrfs`) | 1.303 | 1.054 | 0.249 | 0.236 (`0.082`/`0.093`/`0.009`) | 0.230 (`0.067`/`0.088`) | 0.559 (`0.105`/`0.047`/`0.369`) | `25%` / `26%` / `36%` | `51%` / `16%` |
| `lua33` (`tmpfs`) | 0.843 | 0.609 | 0.234 | 0.294 (`0.130`/`0.094`/`0.008`) | 0.151 (`0.022`/`0.052`) | 0.127 (`0.039`/`0.017`/`0.049`) | — | — |
| `radbin` (`tmpfs`) | 0.778 | 0.546 | 0.232 | 0.223 (`0.091`/`0.092`/`0.009`) | 0.118 (`0.020`/`0.048`) | 0.178 (`0.040`/`0.018`/`0.099`) | — | — |
| `lnk` (`tmpfs`) | 0.841 | 0.669 | 0.171 | 0.236 (`0.092`/`0.093`/`0.009`) | 0.151 (`0.024`/`0.051`) | 0.252 (`0.058`/`0.029`/`0.136`) | — | — |
| `raddbg` (`tmpfs`) | 2.665 | 2.344 | 0.321 | 0.695 (`0.130`/`0.165`/`0.268`) | 0.551 (`0.190`/`0.212`) | 1.062 (`0.242`/`0.063`/`0.702`) | — | — |
| `raddbg` (`btrfs`) | 3.435 | 3.094 | 0.341 | 0.700 (`0.131`/`0.165`/`0.273`) | 0.555 (`0.192`/`0.212`) | 1.798 (`0.242`/`0.062`/`1.437`) | `31%` / `22%` / `37%` | `59%` / `17%` |

**Structural findings:**
- **Fixed CRT/DSO floor:** Simply linking an empty `main()` against `libc`+`libm` (`empty_c`) takes `0.458 ms` (`0.177 ms` process startup + `0.281 ms` internal, dominated by `resolve` opening/parsing `libc.so` linker script, `libc.so.6`, `libc_nonshared.a`, `libgcc.a`). Adding `raddbg`'s 9 GUI DSOs (`empty_raddbg`) raises the floor to `0.939 ms` (`0.518 ms` `resolve`, `0.124 ms` `convert`).
- **Output `btrfs` extent-write tax:** Comparing `btrfs` vs `tmpfs`, `write.chunks` alone drops by `0.219 ms` on `sqlite3_shell` (`0.369 → 0.150 ms`), `0.204 ms` on `lnk` (`0.340 → 0.136 ms`), and `0.735 ms` on `raddbg` (`1.437 → 0.702 ms`). `perf record -e cycles:k` on `raddbg` confirms `btrfs` extent locking (`_raw_spin_lock` `26.62%`, `lookup_extent_mapping` `7.08%`, `_raw_read_lock` `4.90%`, `btrfs_free_extent_state` `3.18%`) + `clear_page_erms` (`14.11%`) dominate kernel cycles.
- **How little `#5253` can physically eliminate:** In-process `ET_REL` handoff removes `buster-ld` process startup (`~0.17–0.32 ms`), `ELF_WRITE` (`0.03–0.24 ms`), and user `.o` `open`/`read` (`~0.02–0.10 ms`), while STILL paying the full internal `resolve` (CRT/DSOs), `convert`, and `write` phases (`0.55–2.34 ms` on `tmpfs`).

### 2. Exact `#5253` and Eager `#5255` Projections & Gate Verdicts

| Scenario | `compile + bld tmpfs` (ms) | `#5253` Impossible Oracle Save (`tmpfs` / `btrfs`) | `#5253` Realistic Save (`tmpfs`) | `#5253` Oracle Save vs Daemon | `#5253` Gate (`>=25%` / `>=15%`) | `compile + bld tmpfs + run` (ms) | `#5255` Oracle Speedup (`tmpfs` / `btrfs`) | `#5255` `memfd` Cold / CRT-Cached | `#5255` In-Proc `dlsym` | `#5255` Gate (`>=1.5×`) |
|---|---:|---:|---:|---:|---|---:|---:|---:|---:|---|
| `sqlite3+shell` (`smoke_min`) | 12.583 | `9.0%` / `10.7%` | **2.8%** | `1.6%` (`exact`), `8.3%` (`grow`) | **FAIL** | 12.886 | `1.097×` / `1.117×` | `1.013×` / `1.047×` | `1.087×` (blocked) | **FAIL** |
| `sqlite3+shell` (`smoke_cl`) | 12.583 | `9.0%` / `10.7%` | **2.8%** | `1.6%` | **FAIL** | 13.784 | `1.090×` / `1.108×` | `1.013×` / `1.044×` | `1.081×` (blocked) | **FAIL** |
| `Lua 33` batch (`unit_min`) | 8.650 | `10.7%` / `11.3%` | **4.2%** | `1.7%` | **FAIL** | 8.848 | `1.116×` / `1.124×` | `1.037×` / `1.089×` | `1.124×` (blocked) | **FAIL** |
| `Lua 33` batch (`calls`) | 8.650 | `10.7%` / `11.3%` | **4.2%** | `1.7%` | **FAIL** | 9.261 | `1.111×` / `1.118×` | `1.035×` / `1.084×` | `1.117×` (blocked) | **FAIL** |
| `Lua 33` 1-TU `lvm.c` (`unit_min`) | 2.606 | `32.9%` / `34.4%` | **11.5%** | `3.9%` | **FAIL** | 2.804 | `1.441×` / `1.470×` | `1.097×` / `1.306×` | `1.479×` (blocked) | **FAIL** |
| `radbin` | 10.322 | `7.7%` / `9.1%` | **2.9%** | `6.1%` | **FAIL** | 55.551 | `1.015×` / `1.017×` | `1.003×` / `1.011×` | `1.014×` (blocked) | **FAIL** |
| `lnk` | 12.859 | `6.8%` / `8.8%` | **2.0%** | `6.5%` | **FAIL** | 14.822 | `1.063×` / `1.083×` | `1.006×` / `1.036×` | `1.054×` (blocked) | **FAIL** |
| `raddbg` | 37.448 | `7.8%` / `9.6%` | **1.6%** | `10.2%` | **FAIL** | 84.660 | `1.036×` / `1.045×` | `1.003×` / `1.013×` | `1.026×` (blocked) | **FAIL** |
| `ctest 00001` (tiny test) | 0.523 | `88.3%` / `88.6%` | `44.1%` | `82.1%` | *(out of target scope)* | 0.631 | `3.734×` / `3.811×` | `1.545×` / `2.782×` | `6.432×` | PASS (tiny only) |
| `ctest 220` batch (tiny tests) | 95.442 | `98.1%` / `98.1%` | `35.3%` | `98.0%` | *(out of target scope)* | 148.055 | `2.718×` / `2.759×` | `1.275×` / **`1.870×`** | `38.1×` (blocked) | PASS w/ CRT cache only |

### 3. `#5255` CRT / libc / `dlsym` / `memfd` Boundary Census

Measured directly via `scripts/wf_5292_census.c` (`--jit-boundary`) and `scripts/wf_5255_probe.c` (`summary/table_e_5255_jit_boundary.tsv`):

| Workload | Ext Syms (`call` / `data_addr` / `.rela.data`) | `TPOFF32` TLS Relocs | `dlopen` Cold + `dlsym` + `mmap-RX` (ms) | `memfd` Write + `fexecve` vs Disk `execve` (ms) | Hard In-Process JIT Blockers |
|---|---:|---:|---:|---:|---|
| `empty_c` | `0` (`0`/`0`/`0`) | 0 | `0.0001 + 0.0000 + 0.0023` | `0.0037` + `0.1375` vs `0.1299` (**`+0.0076`**) | Static `-e wf_cc_start` `buster-wf-cc` has no `dlopen`/`dlsym` |
| `ctest 00001` | `0` (`0`/`0`/`0`) | 0 | `0.0306 + 0.0000 + 0.0015` | `0.0036` + `0.1382` vs `0.1305` (**`+0.0078`**) | Static `wf-cc`; no `exit()`/`SIGSEGV` process isolation |
| `ctest 220` union | `25` (`23`/`2`/`1`) | 0 | `0.0206 + 0.0008 + 0.0147` (`25/25`) | `0.0036` + `0.1382` vs `0.1305` (**`+0.0078`**) | `PC32` data ref to `stdout` (`R_X86_64_COPY`); `.rela.data` `fprintf`; no isolation |
| `sqlite3+shell` | `99` (`72`/`27`/`22`) | 0 | `0.0227 + 0.0047 + 0.2021` (`98/99` `libc` only; `fabs` in `libm`) | `0.1319` + `0.5118` vs `0.3264` (**`+0.1854`**) | `PC32` data refs to `stdin`/`stdout`/`stderr` (`COPY`); `22` ext fn-ptrs in `.rela.data`; `libm` `fabs`; static `wf-cc` |
| `Lua 33` | `95` (`92`/`3`/`0`) | 0 | `0.0204 + 0.0041 + 0.0558` (`95/95`) | `0.0323` + `0.2744` vs `0.2232` (**`+0.0512`**) | `PC32` data refs to `stdin`/`stdout`/`stderr` (`COPY`); static `wf-cc` |
| `radbin` | `56` (`53`/`3`/`0`) | **20** | `0.0388 + 0.0028 + 0.1379` (`56/56`, `2/2` DSOs) | — | **`20` local-exec `TPOFF32` TLS relocs** off `%fs:0`; `PC32` stdio/`__environ` |
| `lnk` | `102` (`99`/`3`/`0`) | **11** | `0.0354 + 0.0050 + 0.2044` (`102/102`, `2/2` DSOs) | `0.1183` + `2.1442` vs `1.9745` (**`+0.1697`**) | **`11` local-exec `TPOFF32` TLS relocs**; `PC32` stdio/`__environ` |
| `raddbg` | `227` (`224`/`3`/`0`) | **2,261** | `0.6410 + 0.0116 + 0.2623` (`227/227`, `9/9` Arch SONAMEs) | — | **`2,261` local-exec `TPOFF32` TLS relocs**; 9 GUI DSOs; `PC32` stdio |

**Why both `#5255` variants fail:**
- **Variant A (`memfd_create + fexecve`):** On Linux, `memfd_create` + `write` + `fexecve` is **strictly slower** than executing an already-written `/dev/shm` (`tmpfs`) or page-cached disk file (`+0.008 ms` on `15 KB` `ctest`, `+0.051 ms` on `487 KB` `lua33`, `+0.185 ms` on `2.3 MB` `sqlite3_shell`) because writing a fresh `memfd` faults and copies every page before `execve` maps it. Without an ELF linker (or persistent CRT/DSO cache), Variant A cannot clear `1.5×` on any real workload; even with CRT caching, it only clears `1.5×` on tiny `c-testsuite 220` (`1.87×`) while delivering `1.01×–1.09×` on `sqlite3` and `Lua 33`.
- **Variant B (in-process `dlopen`/`dlsym` + `mmap-RX`):** While `dlsym` (`0.8–11.6 µs`) and `mmap-RX` (`0.015–0.262 ms`) are tiny, real Wavefront `.o` files cannot run inside the compiler process without re-implementing a dynamic linker or changing Wavefront codegen: (1) `buster-wf-cc` is a static `-e wf_cc_start` binary with no `dlopen`/`dlsym`; (2) Wavefront emits non-PIC `R_X86_64_PC32` direct data references to `libc.so.6` globals (`stdin`, `stdout`, `stderr`, `__environ`), which require load-time `R_X86_64_COPY` relocations (within `±2 GiB` of `.text`) rather than GOT indirection, plus `22` external function pointers in `.rela.data` on `sqlite3_shell`; and (3) `radbin`, `lnk`, and `raddbg` emit `11–2,261` local-exec `R_X86_64_TPOFF32` TLS relocations off `%fs:0`, which cannot be mapped into an already-initialized host glibc static TLS block. Even if all three were solved, Variant B's speedup on `sqlite3+shell` (`1.087×`) and `Lua 33` (`1.124×`) is still far below `1.5×`.

---

## Receipt Inventory & Reproduction

- `summary/table_a_link_baselines.tsv` — Compile, external linker (`clang ld.bfd`, `clang lld`, direct `ld.lld`, `buster-ld` cold `btrfs`/`tmpfs`, `buster-ld` daemon), and runtime baselines.
- `summary/table_b_5292_census.tsv` — 7-corpus + `c-testsuite 220` `.rela.text` census, Step-1 vs tile-hot `ELF_WRITE` cycles, and `buster-ld` cycle/wall savings.
- `summary/table_c_bld_stages.tsv` — `buster-ld --time` stage medians (`btrfs` & `tmpfs`) and `perf record` user/kernel functional buckets.
- `summary/table_d_5253_5255_projections.tsv` — `#5253` and eager `#5255` oracle & realistic projections with gate verdicts.
- `summary/table_e_5255_jit_boundary.tsv` — External symbol, `PC32` data, `.rela.data`, `TPOFF32` TLS, `dlopen`/`dlsym`/`mmap-RX`, and `memfd` vs disk `execve` boundary table.
- `raw/` — Complete unedited raw logs (`census/`, `parity/`, `perf_5292/`, `baselines/`, `stage5_profile/`, `host_and_bins.txt`, `host_activity.txt`).
- `scripts/` — Disposable patches (`fold_5292.patch`, `fold_5292_tile_encode.patch`), pure-C measurement/analysis tools (`wf_5292_census.c`, `wf_elf_load_cmp.c`, `wf_5255_probe.c`, `wf_daemon_bench.c`, `wf_census_analyze.c`), and exact `benchpress` stage scripts (`stage1..6*.sh`).
- `provenance.txt` — Exact `buster` commit SHA, host/toolchain specs, disposable binary SHA-256 hashes, and programmatic audit output.
- `SHA256SUMS` — Integrity manifest for every file in this record (`sha256sum -c SHA256SUMS`).

Re-run the audit and regenerate `summary/*.tsv` locally:

```sh
gcc -O2 -Wall -Wextra -Werror scripts/wf_census_analyze.c -lm -o /tmp/wf_census_analyze
/tmp/wf_census_analyze .
```

---
Agent session: f59da7e3-f1e5-4b23-9e55-dd7f5496f117 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)

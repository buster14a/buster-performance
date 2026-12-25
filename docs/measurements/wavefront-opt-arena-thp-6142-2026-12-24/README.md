# buster#6142: Wavefront Opt arena reuse and THP clearing (2026-12-24)

Measurements on the AMD Ryzen 7 9700X (`benchpress`, Linux `6.18.50-2-lts`, `transparent_hugepage/enabled = [always]`, `defrag = [madvise]`, `thp_fault_fallback = 0` throughout) with CI's staged LLVM 23.1.4 toolchain (`BUSTER_HOST_ARCH=znver5`).

- **Base:** `c43eb09ba` (`a1ce77f75` in the pre-rebase `perf stat` and census runs; `src/` is byte-identical between `a1ce77f75` and `c43eb09ba`)
- **Head:** `683e85093` (`75d956682` pre-rebase; identical diff over `src/`)
- **Non-optimizing drivers:** `same-code --file` confirms both `buster-wf-cc` (`-O0`) and `buster-wf-cxx` are byte-identical (`linked: the same file`).

## 1. Per-arena baseline census (`perf/baseline-census.log`)

With THP active on `main`, `wf_opt_codegen_begin`/`wf_opt_codegen_end` mapped and unmapped three optimizing arenas on every unit:

| arena | mapping on `main` | `lapi.c` touched (`nothp`) | `lapi.c` THP RSS | `sqlite3.c` touched (`nothp`) | `raddbg` touched (`nothp`) | `raddbg` THP RSS |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `cg->arena` (`WfOptEncWork`) | 128 MiB `MADV_HUGEPAGE` (1M-op stride) | 80 KiB | 18,432 KiB (9 THPs) | 332 KiB | 1,884 KiB | 20,480 KiB (10 THPs) |
| `cg->b2.arena` | 2 GiB `MADV_HUGEPAGE` (2 MiB dead `gen_*` header) | 108 KiB | 2,048 KiB (1 THP) | 3,160 KiB | 26,028 KiB | 36,864 KiB (18 THPs) |
| `cg->mod.arena` | `MADV_NOHUGEPAGE` + dense prefix | 204 KiB | 0 KiB (0 THPs) | 2,536 KiB | 14,872 KiB | 12,288 KiB (6 THPs) |

The remaining 2 THPs on `lapi.c` belong to `-O0` `WfEngine` (`vfs_slab` + `work_slab`).

## 2. 8-placement `wf_bench --sweep` (`opt/table.md`, `opt/manifest`, `opt/raw/`)

`buster-wf-opt -O2`, head `683e85093` over base `c43eb09ba` (`wf_bench --sweep`, `b0f53bb5c22b49d3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| raddbg | 0.9923 | 0.9920 | 0.9968 | 0.9955 | 0.9921 | 0.9965 | 0.9989 | 0.9999 | **0.9955** | 0.9999 | 0.9998 | 1.01% |
| lnk | 0.9728 | 0.9737 | 0.9757 | 0.9754 | 0.9698 | 0.9788 | 0.9803 | 0.9803 | **0.9758** | 0.9803 | 1.0005 | 0.35% |
| sqlite3 | 0.9794 | 0.9797 | 0.9795 | 0.9789 | 0.9773 | 0.9830 | 0.9852 | 0.9831 | **0.9808** | 0.9852 | 1.0021 | 0.95% |
| radbin | 0.9638 | 0.9628 | 0.9714 | 0.9681 | 0.9618 | 0.9679 | 0.9703 | 0.9707 | **0.9671** | 0.9714 | 1.0014 | 0.75% |
| lua33 | 0.7186 | 0.7152 | 0.7140 | 0.7174 | 0.7165 | 0.7180 | 0.7163 | 0.7190 | **0.7169** | 0.7190 | 1.0003 | 0.84% |
| ctest220 | 0.1710 | 0.1716 | 0.1730 | 0.1713 | 0.1735 | 0.1713 | 0.1742 | 0.1724 | **0.1723** | 0.1742 | 1.0006 | 0.66% |
| shell | 0.9248 | 0.9224 | 0.9232 | 0.9276 | 0.9267 | 0.9301 | 0.9291 | 0.9281 | **0.9265** | 0.9301 | 1.0030 | 0.84% |

Within the 1% gate: slowest placement across all 56 cells reads **0.9999**.

## 3. Interleaved `perf stat` and THP fault counts (`perf/ab1-perf-stat.log`, `perf/thp-counts.log`)

Non-multiplexed 4-HW + 1-SW counters on CPU 2 (`cycles:u`, `cycles:k`, `instructions:u`, `dTLB-load-misses:u`, `page-faults`), comparing `main`, `nothp` (`PR_SET_THP_DISABLE` on `main`), and `head`, with `/proc/vmstat` `thp_fault_alloc` (`thp_fault_fallback = 0` on every run):

| corpus | arm | `cycles:u` (M) | `cycles:k` (M) | total (M) | ratio vs `main` | `dTLB:u` | faults | THPs/run |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `lapi.c` (1u) | `main` | 7.72 | 4.73 | 12.45 | 1.000 | 1,683 | 400 | 12.0 |
| `lapi.c` (1u) | `nothp` | 7.93 | 3.22 | 11.15 | 0.895 | 3,838 | 1,123 | 0.0 |
| `lapi.c` (1u) | **`head`** | **7.50** | **1.97** | **9.46** | **0.760** | **1,750** | **428** | **2.0** |
| `lua33` (33u) | `main` | 106.08 | 45.40 | 151.48 | 1.000 | 18,278 | 1,466 | 321.0 |
| `lua33` (33u) | `nothp` | 105.25 | 16.65 | 121.89 | 0.805 | 57,459 | 5,224 | 0.0 |
| `lua33` (33u) | **`head`** | **100.90** | **7.94** | **108.83** | **0.718** | **7,024** | **1,164** | **10.0** |
| `ctest220` (220u) | `main` → **`head`** | — | — | — | **0.1723** (sweep) | — | — | 1,773.0 → **9.0** |
| `musl1336` (1,336u) | `main` | 445.77 | 1,055.10 | 1,500.87 | 1.000 | 353,128 | 22,867 | 10,587.0 |
| `musl1336` (1,336u) | `nothp` | 445.02 | 202.96 | 647.98 | 0.432 | 941,618 | 46,336 | 0.0 |
| `musl1336` (1,336u) | **`head`** | **382.44** | **30.23** | **412.67** | **0.275** | **14,071** | **1,256** | **8.5** |
| `shell.c` | `main` | 60.59 | 9.04 | 69.63 | 1.000 | 4,010 | 485 | 19.2 |
| `shell.c` | `nothp` | 61.32 | 8.53 | 69.85 | 1.003 | 15,938 | 3,290 | 0.0 |
| `shell.c` | **`head`** | **59.87** | **4.86** | **64.73** | **0.930** | **3,622** | **478** | **10.2** |
| `sqlite3.c` | `main` | 206.20 | 13.12 | 219.32 | 1.000 | 14,769 | 902 | 21.3 |
| `sqlite3.c` | `nothp` | 206.40 | 12.89 | 219.29 | 1.000 | 36,736 | 4,926 | 0.0 |
| `sqlite3.c` | **`head`** | **205.95** | **9.02** | **214.97** | **0.980** | **13,988** | **924** | **13.3** |
| `radbin_main.c` | `main` | 139.55 | 21.29 | 160.85 | 1.000 | 8,642 | 1,651 | 27.0 |
| `radbin_main.c` | `nothp` | 140.29 | 23.48 | 163.77 | 1.018 | 38,591 | 8,909 | 0.0 |
| `radbin_main.c` | **`head`** | **138.40** | **16.71** | **155.11** | **0.964** | **8,208** | **1,646** | **19.0** |
| `lnk.c` | `main` | 219.66 | 22.49 | 242.15 | 1.000 | 10,398 | 1,987 | 27.0 |
| `lnk.c` | `nothp` | 219.17 | 25.74 | 244.92 | 1.011 | 46,560 | 9,454 | 0.0 |
| `lnk.c` | **`head`** | **216.61** | **18.58** | **235.19** | **0.971** | **10,078** | **2,049** | **18.0** |
| `raddbg_main.c` | `main` | 577.63 | 46.77 | 624.40 | 1.000 | 28,144 | 3,998 | 55.0 |
| `raddbg_main.c` | `nothp` | 581.28 | 65.58 | 646.86 | 1.036 | 139,305 | 22,811 | 0.0 |
| `raddbg_main.c` | **`head`** | **575.10** | **42.35** | **617.45** | **0.989** | **28,345** | **4,129** | **47.0** |

## 4. Gates and sanitizers (`perf/gates*.log`)

- All 1,374 objects across Lua (33), SQLite, shell, radbin, lnk, raddbg, and musl (1,336) are byte-identical (`perf/ab1-perf-stat.log`).
- `wf_gates`: `build`, `self`, `tile`, `skip`, `ctest`, `sqlite`, `lua`, `musl`, `rad`, `opt`, `objcheck`, `san` ALL PASS (`perf/gates.log`, `perf/gates2.log`).
- Dedicated `buster-wf-opt` ASan+UBSan+LSan (`opt-asan`) across `lua33`, `lapi -> sqlite3 (arena grow) -> lvm (reuse) -> llex`, `radbin_main.c`, and 120 musl units: PASS with 0 errors and 0 leaks (`perf/gates2.log`).
- Dedicated poisoned-arena MSan (`opt-msan`, poisoning `WfOptIrArena` on init/reset/alloc) across `lua33`, `lapi -> sqlite3 -> lvm -> llex`, `radbin_main.c`, and 120 musl units: 0 new reports (only the three pre-existing SIMD padding/masked-gather sites in `wf_opt_enc_relax`, `wf_opt_capture_fn_cold`, and `wf_inl_copy_plain`; `perf/gates3.log`).

## 5. Peak and retained RSS on mixed batches, and non-THP reuse control (`perf/v2b-tests-and-rss.log`)

Measured via `perf/rss_probe.c` (`PTRACE_O_TRACEEXIT` reading `/proc/<pid>/status` right before `_exit(0)`, plus `wait4` `ru_minflt`), comparing unmodified `main` (`c43eb09ba`) vs `head` (`683e85093`) on `benchpress`:

| batch | THP | arm | peak `VmHWM` (kB) | exit `VmRSS` (kB) | exit `RssAnon` (kB) | `minflt` |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| `lapi -> sqlite3 -> lvm -> lapi` | on | `main` | 68,960 | 32,896 | 30,320 | 1,631 |
| `lapi -> sqlite3 -> lvm -> lapi` | on | **`head`** | **51,828** (-24.8%) | **43,464** (+10.3 MiB) | **40,888** | 2,411 |
| `lua33` (33u) | on | `main` | 48,080 | 21,012 | 18,436 | 1,482 |
| `lua33` (33u) | on | **`head`** | **27,220** (-43.4%) | **27,220** (+6.1 MiB) | **24,644** | 1,181 |
| `raddbg_main.c` (1u) | on | `main` | 159,352 | 87,600 | 51,624 | 5,900 |
| `raddbg_main.c` (1u) | on | **`head`** | **146,452** (-8.1%) | **146,452** | **110,476** | 4,410 |
| `lapi -> raddbg_main -> lapi` | on | `main` | 185,440 | 115,056 | 112,416 | 15,149 |
| `lapi -> raddbg_main -> lapi` | on | **`head`** | **173,984** (-6.2%) | **173,984** (+57.5 MiB) | **171,344** | 15,769 |
| `lapi -> sqlite3 -> lvm -> lapi` | off | `main` | 34,696 | 20,496 | 17,920 | 8,857 |
| `lapi -> sqlite3 -> lvm -> lapi` | off | **`head`** | **34,640** | **27,044** (+6.4 MiB) | **24,468** | 7,238 |
| `lua33` (33u) | off | `main` | 15,288 | 11,188 | 8,612 | 5,727 |
| `lua33` (33u) | off | **`head`** | **14,180** | **14,180** (+2.9 MiB) | **11,604** | 3,712 |
| `lapi -> raddbg_main -> lapi` | off | `main` | 138,116 | 96,824 | 94,184 | 37,400 |
| `lapi -> raddbg_main -> lapi` | off | **`head`** | **141,988** | **141,988** (+44.1 MiB) | **139,348** | 37,333 |

Non-THP (`PR_SET_THP_DISABLE`) 1-unit vs 32-unit small-batch `minflt` reuse control:
- `main` (per-unit mapping): `1u = 281`, `32u = 1,730`, `delta = 1,449` (`46.7` faults/unit) — fails `wf_opt_arena_reuse`'s `<= 930` gate.
- `head` (reused arenas): `1u = 275`, `32u = 801`, `delta = 526` (`17.0` faults/unit, 2.75× lower) — passes `wf_opt_arena_reuse`.

## 6. Combined-head 9700X verification (`5ffbd536e` / merge `ee323b5e9` over `681421d57`)

After `#6267`/`#6090` (inlining), `#6289` (`wf_equiv`), `#6089`, `#6306`, and `#6331` landed on `main` (`681421d57`), PR `#6330` was rebased onto `681421d57` as `391eafef2` + `5ffbd536e` (merged as `ee323b5e9`), preserving `#6267`/`#6090`'s `wf_inl_begin` sizing/layout and keeping `#6289`'s `wf_equiv` at build slot 23 with `buster-wf-opt-san` at slot 24 (`BUSTER_WF_BUILD_COUNT = 25u`).

### Combined-head 8-placement `wf_bench --sweep` (`opt-combined/table.md`, `opt-combined/manifest`, `opt-combined/raw/`)

`buster-wf-opt -O2`, head `5ffbd536e` over its base `681421d57` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `16feb54f7c8883c8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds (no `other processes busy` warnings; `settle` 0.61–1.49 s quiet).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| raddbg | 1.0005 | 0.9940 | 0.9971 | 0.9995 | 0.9954 | 0.9915 | 0.9973 | 0.9949 | **0.9963** | 1.0005 | 0.9990 | 0.73% |
| lnk | 0.9869 | 0.9768 | 0.9821 | 0.9838 | 0.9805 | 0.9777 | 0.9822 | 0.9820 | **0.9815** | 0.9869 | 1.0017 | 1.07% |
| sqlite3 | 0.9806 | 0.9762 | 0.9786 | 0.9778 | 0.9751 | 0.9753 | 0.9744 | 0.9738 | **0.9765** | 0.9806 | 0.9992 | 0.85% |
| radbin | 0.9790 | 0.9726 | 0.9734 | 0.9783 | 0.9732 | 0.9674 | 0.9778 | 0.9782 | **0.9750** | 0.9790 | 1.0018 | 0.98% |
| lua33 | 0.6964 | 0.6935 | 0.6971 | 0.6970 | 0.6934 | 0.6959 | 0.6965 | 0.6971 | **0.6959** | 0.6971 | 0.9984 | 0.56% |
| ctest220 | 0.1664 | 0.1669 | 0.1666 | 0.1667 | 0.1661 | 0.1645 | 0.1663 | 0.1673 | **0.1663** | 0.1673 | 1.0000 | 0.86% |
| shell | 0.9186 | 0.9160 | 0.9185 | 0.9211 | 0.9174 | 0.9156 | 0.9190 | 0.9191 | **0.9182** | 0.9211 | 1.0079 | 1.24% |

Within the 1% gate: the slowest placement reads **1.0005** (and `lua33` improved further from `0.7169` to `0.6959` and `ctest220` from `0.1723` to `0.1663` now that `#6090` invokes `wf_inl_begin` on ordinary `-O2` units and `inl_arena` reuse eliminates per-unit mappings).

### Combined-head gates and `same-code` (`perf/gates-combined.log`)

- `same-code --file` (`681421d57` vs `5ffbd536e`): `buster-wf-cc` (`linked: the same file, 2572 functions, 0 at another address`) and `buster-wf-cxx` (`linked: the same file, 1611 functions, 0 at another address`) are byte-identical.
- 9700X `wf_gates` (`perf/gates-combined.log`):
  - `self`: **PASS (33.49s)** — `arena reuse (#6142: small->no-inline->large(880798 body toks, grow)->small->no-inline, batch==standalone normal & --opt-verify, UBSan clang ref, non-THP minflt 1u=286 32u=812 delta=526) PASS`
  - `opt`: **PASS (32.70s)** — including `wf_opt_test --ir` group 20/20 `test_arena_dirty_top_and_reuse`
  - `san`: **PASS (47.81s)** — including slot-24 `buster-wf-opt-san` ASan+UBSan+LSan arena reuse & teardown
  - `equiv`: **PASS (37.73s)** — including slot-23 `wf_equiv` self-test and `buster-wf-cc` (18,001 fns) / `buster-wf-opt -O2` (15,560 fns)
- Hosted CI on `5ffbd536e`: 47/47 checks passed (`0 failed`).


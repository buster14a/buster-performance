# Wavefront Unity-Parallel (#5290) & Parallel `#include` I/O (#5258) Pre-Build Census on the Ryzen 7 9700X

[Compiler revision `e994f006`](https://github.com/buster14a/buster/tree/e994f0063e567c44ce8ab0da8df041ca8ed90134) · Issues: [#5290](https://github.com/buster14a/buster/issues/5290) (`--unity-parallel`) · [#5258](https://github.com/buster14a/buster/issues/5258) (parallel `#include` read/pre-lex) · Baseline reference: [Moonshot B / `#5265` (`dc9b50f28`)](../wavefront-moonshot-b-census-2026-12-17/README.md)

**Measured** on `benchpress` (AMD Ryzen 7 9700X) with **zero production changes** to `buster14a/buster`: stock warm/cold baselines, exact `#include` tree & cross-shard symbol/macro coupling (`probe_a_census`), independent `clang -fsyntax-only` per-shard isolation gates (`check_shard_iso`), stage-attributed per-shard `rdtsc` warm/cold cycles (`probe_a_timing`), and standalone 1T vs 8T parallel `#include` I/O floor across `THP=on` and `THP=off` (`bench_inc_io` + `run_io_bench`). **Modeled** from the measured per-shard medians: exact 8-core LPT schedules and Amdahl ceilings (`amdahl_5290.c`).

---

## Executive Decision-Gate Verdicts

| Issue | Decision Gate | Measured Result on `raddbg_main.c` (`e994f006`, 9700X) | Verdict |
|---|---|---|---|
| **#5290** (`--unity-parallel`) | (1) `>= 85%` of `.c` shard work cleanly `.h`-only (or trivial edges) **AND** (2) projected 8-core cold Amdahl ceiling `>= 3.5×` on `raddbg` | **(1) FAIL:** only **33.3%** (`31.7%` strict minus silent macro drop `demon_inc.c`) of top-level `.c` cycles (`21.4%` exp tokens, `46/63` shards) and **39.2%** (`37.7%` strict) of leaf `.c` cycles (`27.2%` tokens, `103/130` shards) compile cleanly from `.h` alone; `3,121` cross-top `static` call edges require unity-wide static linking; unhoisted ceiling is `1.20×–1.32×` cold.<br>**(2) FAIL:** even assuming **100% magic cross-shard hoisting, 0 ms snapshot/fork, 0 ms `#5268` cold memory zeroing, and 0 ms ELF merge**, the absolute zero-overhead 8-core cold ceiling is only **`2.16×` (`16.36 ms`, top) / `2.23×` (`16.10 ms`, leaf)** (`2.41× / 2.51×` warm) — barely matching `#5265`'s `2.19×` optimistic cold ceiling (`1.69×–2.19×` realistic) and crushed by serial `.h` preamble (`8.03–8.10 ms`, `22.6%`) + monolithic `zydis.c` (`6.17 ms`, `17.2%`; `disasm_inc.c` `6.48 ms`). Realistic cold ceiling with `#5268` zeroing + merge is `~1.6–1.9×`. | **NO-GO** |
| **#5258** (parallel `#include` read/pre-lex) | Cuts cold `raddbg` wall by `>= 1.5 ms` (`>= 4%`) net of thread wake/sync overhead | **FAIL:** stock 1T `raddbg` I/O (`<64K read + >=64K mmap + 4K touch`, `THP=on`) already takes only **`1.21–1.28 ms`** standalone (`1.94 ms` `OPEN_READ` inside cold `buster-wf-cc`; `6.93–7.56 M` `cyc_k` out of `#5265`'s `11.85 M` and full stock's `24.54 M`). Net 8-thread savings on `THP=on` (`kf0`, net of `0.088 ms` thread spawn/join floor) are only **`0.32 ms` (`0.9%` of `34.53 ms`)** in include order, **`0.63 ms` (`1.8%`)** even with oracle LPT manifest order, and **`0.75 ms` (`2.2%`)** even with `THP=off` + LPT (which regresses the rest of 1T compile by `6–21%`). Pure 8T `read_all` (`2.78–3.29 ms`, `66.6–88.3 M` `cyc_k`) is **`2.2×–2.6×` slower than stock 1T hybrid** due to `#5268` simultaneous 2 MiB THP `clear_page_erms` DRAM saturation, and `keep_fds=1` across 8 threads triggers a **150× Linux `expand_files`/`synchronize_rcu` cliff (`123–143 ms`)**. | **NO-GO** |

---

## Host, Toolchain, Parity & Perf Hygiene

Full details in [`provenance.txt`](provenance.txt) and [`SHA256SUMS`](SHA256SUMS).

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8 physical cores `0–7`, max boost `5582.3 MHz`, invariant TSC `3.800 GHz`), Linux `6.18.50-2-lts`, `THP=[always]`, `defrag=[madvise]` (never modified), `cpu10/online=0` (untouched).
- **Locking & Pinning:** Every build, parity check, and timed run held `EXCLUSIVE_OWNER=agy-5290-5258 ~/buster-fast-bench/exclusive.sh` per run; 1T runs pinned to CPU 2 (`taskset -c 2`), 8T runs pinned to physical cores `0–7` (`taskset -c 0-7`).
- **Compiler & Flags:** Pinned CI Clang `23.1.4` (`efdd1dbd089b99bf...`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`. Parity probes link [`tools/fixed.c`](tools/fixed.c) (`-Wl,--wrap=time`) so `lnk.c`'s `__TIME__` is deterministic.
- **100% Object Parity:** **12 / 12 SHA-256 MATCH** against stock `e994f006` ([`baseline/ref_stock.sha256`](baseline/ref_stock.sha256)):
  - `probe_a_census`: 4/4 MATCH ([`part_a/census_parity.txt`](part_a/census_parity.txt))
  - `probe_a_timing` (`top` + `leaf`): 8/8 MATCH ([`part_a/timing_parity.txt`](part_a/timing_parity.txt))
- **Zero Perf Multiplexing:** **100.00% `running` share** verified on all **108 / 108** `perf` measurements (`8` warm `--perf-stages`, `4` cold `wf_bench`, `96` Part B `run_io_bench` `perf stat -j` rows).

---

## Stock Baselines (`e994f006`)

Receipts: [`baseline/baseline_perf_stages.txt`](baseline/baseline_perf_stages.txt), [`baseline/baseline_cold_wf_bench.txt`](baseline/baseline_cold_wf_bench.txt).

| Corpus | Warm ms | Warm SUM (M) | `LEX` | `INTERN` | `PP` | `STRUCT` | `FILE_SCOPE` | `FUNC_BODY` | `ENCODE` | `ELF_WRITE` | Cold ms (`wf_bench` med) | Cold `cyc_u` (M) | Cold `cyc_k` (M) | Cold flt |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 28.897 | 152.747 | 25.735 | 20.489 | 22.476 | 2.116 | 16.906 | 59.017 | 4.716 | 1.290 | **34.530** | 161.23 | **24.54** | 1,382 |
| `radbin` | 8.001 | 43.682 | 9.278 | 5.765 | 9.873 | 0.456 | 3.285 | 13.881 | 1.032 | 0.110 | **9.601** | 43.97 | **8.59** | 383 |
| `lnk` | 10.321 | 55.640 | 9.915 | 6.400 | 10.172 | 0.521 | 3.792 | 23.018 | 1.627 | 0.191 | **12.069** | 56.98 | **9.12** | 403 |
| `sqlite3` | 8.190 | 43.472 | 9.847 | 3.799 | 5.072 | 0.327 | 1.848 | 20.676 | 1.607 | 0.216 | **8.507** | 43.46 | **3.16** | 350 |

---

## Part A — Unity Shard Structure, Cross-Shard Coupling & 8-Core LPT Ceiling (#5290)

Receipts: [`patches/probe_a_census.patch`](patches/probe_a_census.patch), [`patches/probe_a_timing.patch`](patches/probe_a_timing.patch), [`tools/check_shard_iso.c`](tools/check_shard_iso.c), [`tools/amdahl_5290.c`](tools/amdahl_5290.c), [`part_a/amdahl_5290_report.txt`](part_a/amdahl_5290_report.txt), and per-corpus `*_inc_tree.tsv`, `*_macro_edges.tsv`, `*_sym_edges.tsv`, `iso_*.tsv`, `time_*.tsv`.

### A1. Exact `#include` Tree Structure & Dominant Stragglers

| Corpus | Include Events | Unique Files | Depth-1 Layout (`H` vs `C` blocks) | Top `.h` / Top `.c` (+tail) / Leaf `.c` | Total Raw Bytes (`H%` / `C%`) | Total Exp Toks (`H%` / `C%`) | Largest `.h` Preamble | Largest `.c` Shard(s) |
|---|---:|---:|---|---:|---:|---:|---|---|
| `raddbg` | 1,238 | 759 | Clean 2-block: `H(62) -> C(63)` | `62` / `63` / `177` (`130` non-empty) | `32,315,710` (`42.5%` / `57.5%`) | `3,724,055` (`13.6%` / `86.4%`) | `base_inc.h` (`4.23 MB`, `305K` toks, 611 files); `raddbg.meta.h` (`6.35 MB`); `render_inc.h` (`1.00 MB`, `64K` toks) | **`disasm_inc.c` (`12.35 MB`, `1,490,371` toks = `40.0%` total; `zydis.c` alone = `11.87 MB`, `1,448,992` toks!)**; `raddbg_inc.c` (`1.63 MB`, `608,483` toks; `raddbg_core.c` = `878 KB`, `373K` toks) |
| `radbin` | 837 | 506 | Clean 2-block: `H(33) -> C(34)` | `33` / `34` / `76` (`62` non-empty) | `7,021,156` (`67.0%` / `33.0%`) | `951,854` (`36.8%` / `63.2%`) | `base_inc.h` (`4.23 MB`, `305K` toks = `32.1%` total) | `base_inc.c` (`770 KB`, `207K` toks = `21.8%`); `rdi_make_local.c` (`56K`); `codeview.c` (`47K`) |
| `lnk` | 923 | 547 | **Interleaved 6-block:** `H(21)->C(19)->H(1)->C(1)->H(5)->C(4)->H(3)->C(4)->H(7)->C(7)->H(15)->C(16)` | `52` / `51` / `96` (`83` non-empty) | `7,918,318` (`64.9%` / `35.1%`) | `1,126,784` (`32.1%` / `67.9%`) | `base_inc.h` (`4.23 MB`, `305K` toks = `27.1%` total) | `base_inc.c` (`770 KB`, `207K` toks); `lnk.c#<tail>` (`68K` toks); `rdi_make_local.c` (`56K`) |
| `sqlite3` (control) | 334 | 170 | Monolithic `H(20)` | `20` / `0` / `0` | `10,290,838` (`100%` / `0%`) | `702,361` (`100%` / `0%`) | `sqlite3.c` (`9.51 MB`) + system headers | *(none — non-unity control)* |

### A2. Cross-Shard Coupling Census & Independent `clang -fsyntax-only` Isolation Gate

#### 1. Macro & C Declaration Mutations Originating Inside `.c` Shards (`probe_a_census`)

| Corpus | `.c` `#define` / `#undef` (redef `.h` / undef `.h` / live EOF) | `.c`-Only C Decls (`typedef` / `enum` / `struct_def` / `fn` / `var`) | Cross-Top Macro Edges (`cross_leaf`) | Cross-Top Compile-Time Symbol Edges (`typedef` / `struct` / `fn_undecl_h` / `var_undecl_h` / `dup_def`) | Cross-Top `FN_STATIC_LINK` Edges (Call Refs) |
|---|---:|---:|---:|---:|---:|
| `raddbg` | `1,236` / `308` (`12` / `10` / `926`) | `255` / `3,189` / `221` / `748` / `422` | **26** (`173` total; incl. `1` `REDEF_H`, `10` `CROSS_UNDEF`, `6` silent `#ifdef`) | **51** edges / `32` distinct names (`4` / `4` / `29` / `14` / `0`) — `15` via 3rd-party `.h` in `.c`, **`36` (`22` names) true `.c`-only** | **3,121** (`40,844` refs; + `787` intra-top leaf) |
| `radbin` | `831` / `223` (`10` / `8` / `618`) | `44` / `4` / `30` / `324` / `40` | **0** (`8` intra-top leaf via `cpuid.h`) | **5** edges / `4` distinct names (`1` / `1` / `3` / `0` / `0`) | **530** (`7,731` refs) |
| `lnk` | `818` / `196` (`10` / `8` / `630`) | `80` / `53` / `63` / `729` / `58` | **23** (`46` total; incl. `uh=1` `XXH3_state_t` into `lnk_hasher.h`!) | **114** edges / `87` distinct names (`6` / `4` / `96` / `5` / `3` `DUP_DEF`) | **1,519** (`12,033` refs) |
| `sqlite3` | `0` / `0` | `0` | `0` | `0` | `0` |

#### 2. Exact Offending Cross-Top Symbols & Macros

- **`raddbg` — True `.c`-defined symbols missing from `.h` preamble (22 distinct names, 36 edges):**
  - **Globals (`7`):** `ui_state` (`ui_core.c` -> `raddbg_core.c` [176 refs], `raddbg_widgets.c` [63], `raddbg_views.c` [9]); `rd_cmd_kind_info_table` (`raddbg.meta.c` -> `raddbg_main.c#<tail>`); `async_tick_start_cond_var`, `async_loop_again`, `async_loop_again_high_priority`, `is_async_thread` (`base_entry_point.c` -> `dbg_info.c`, `artifact_cache.c`); `utf8_class` (`base_strings.c` -> `mdesk.c`, `text.c`, `font_cache.c`).
  - **Structs & Typedefs (`2`):** `UI_LineEditDrawData` (`ui_basic_widgets.c` -> `raddbg_widgets.c`); `rr_lzb_simple_context` (`rdi_parse.c` -> `rdi_make_local.c`).
  - **Undeclared-in-`.h` Functions (`13`):** `e_type_expand_info__omit`, `e_type_expand_range__omit`, `e_type_irext__list`, `e_type_access__list`, `e_type_expand_info__list`, `e_type_expand_range__list` (`eval_types.c` -> `raddbg_core.c`); `rdi_vmap_idx_from_section_kind_voff` (`rdi_parse.c` -> `disasm.c`, `eval_core.c`, `eval_ir.c`, `dbg_engine_user.c`, `eval_visualization_core.c`); `rdi_section_kind_from_checksum_kind` (`rdi.c` -> `dbg_engine_user.c`, `raddbg_views.c`); `rr_lzb_simple_encode_veryfast` (`rdi_parse.c` -> `rdi_make_local.c`); `ui_line_edit_draw` (`ui_basic_widgets.c` -> `raddbg_widgets.c`); `str8_compar` (`base_strings.c` -> `rdi_from_codeview.c`); `gnu_string_from_property_flags_x86` (`gnu.c` -> `elf_dump.c`); `gnu_linkmap64_from_linkmap32` (`gnu.c` -> `gnu_parse.c`); plus `rdi_string_from_eval_op` (caught by `clang -fsyntax-only` in `eval2.c`).
  - **Third-party/system `.h` included inside an earlier `.c` shard (10 distinct names):** `XXH_NAMESPACEXXH128_hash_t`, `XXH_INLINE_XXH3_128bits`, `XXH_INLINE_XXH3_64bits_withSeed` (`base_strings.c -> xxhash.h` -> `dbg_engine_user.c`, `font_cache.c`); `stbi_load_from_memory`, `stbi_image_free` (`linux_window_manager.c -> stb_image.h` -> `raddbg_core.c`); `__get_cpuid`, `__get_cpuid_count` (`base_strings.c -> cpuid.h` -> `x64.c`); `__assert_single_arg`, `__assert_fail` (`assert.h` re-included in `zydis.c`/`sinfl.h`).
  - **Silent macro coupling (26 cross-top edges — invisible to syntax-only compilers!):**
    - **`#ifdef ELF_C`, `GNU_C`, `GNU_PARSE_C`, `ELF_PARSE_C`, `STAP_PARSE_C`** defined in earlier `.c` shards (`elf.c`, `gnu.c`, `gnu_parse.c`, `elf_parse.c`, `stap_parse.c`) and tested in `linux/demon/linux_demon.c` -> isolating `demon_inc.c` **passes `clang -fsyntax-only` while silently compiling out ELF/GNU/STAP support!**
    - **`Expect` (`REDEF_H`)** redefined inside `lib_rdi/rdi_parse.c` and expanded in `font_cache/font_cache.c`.
    - **`STBI_INCLUDE_STB_IMAGE_H`** defined via `linux_window_manager.c` and tested in `raddbg_core.c`.
    - **`XXH128_hash_t`, `XXH3_128bits`, `XXH3_64bits_withSeed`** expanded in `dbg_engine_user.c` and `font_cache.c`.
    - **`assert.h` (`_ASSERT_H`, `assert`, `static_assert`, ...)** `CROSS_UNDEF` across shards.
- **`radbin` — Offending cross-top symbols (`4` active + `2` dead-static caught by `clang`):** `rr_lzb_simple_context` (typedef+struct), `rr_lzb_simple_encode_veryfast`, `gnu_string_from_property_flags_x86`, `str8_compar`; plus `clang -fsyntax-only` catches `__get_cpuid` (`x64.c`) and `str8_compar_case_sensitive` (`hash_table.c`) inside deferred uncalled `static` functions.
- **`lnk` — Interleaved `.h`/`.c` coupling (`87` distinct symbol names + `23` cross-top macro edges + `3` `DUP_DEF` on `cpuid`):**
  - `lnk_hasher.h:23` uses `XXH3_state_t` defined inside `base/base_strings.c -> xxhash.h` -> **hoisting all 52 `.h` includes to the top causes 0/51 shards (100% FAIL!) to compile!**
  - `lnk.c#<tail>` calls 70+ undeclared-in-`.h` `internal` functions across earlier linker `.c` files; `pdb_builder.c` defines `PDB_PSI_ADDR_MAP_RADIX_{MIN_,}COUNT` + `PDB_PsiAddrMapSort{Record,Task}` used in `lnk_debug_info.c`; `blake3_dispatch.c` and `martins_hash/{sha256,sha1,md5}.h` collide on `cpuid` (`3` `DUP_DEF` edges).

#### 3. Independent `clang -fsyntax-only` Shard Isolation Gate (`check_shard_iso`)

| Corpus & Mode | PASS Shards | PASS Exp Toks (% of `.c`) | **PASS Cold Cycles (% of `.c`)** | Strict Clean Cycles (minus silent macro drop) | Unhoisted 8W Cold Ceiling |
|---|---:|---:|---:|---:|---:|
| `raddbg` (`top`, 63 shards) | `46 / 63` (`73.0%`) | `21.4%` (`687K / 3,218K`) | **33.3%** | **31.7%** | `1.22×` (`1.20×` strict) |
| `raddbg` (`leaf`, 130 non-empty) | `103 / 130` (`79.2%`) | `27.2%` (`874K / 3,218K`) | **39.2%** | **37.7%** | `1.34×` (`1.32×` strict) |
| `radbin` (`top`, 34 shards) | `29 / 34` (`85.3%`) | `79.5%` (`479K / 602K`) | **81.1%** | **81.1%** | `1.39×` |
| `radbin` (`leaf`, 62 non-empty) | `56 / 62` (`90.3%`) | `74.6%` (`449K / 602K`) | **74.8%** | **74.8%** | `1.60×` |
| `lnk` (`top`, `hoist_h=0`, 51 shards) | `16 / 51` (`31.4%`) | `43.1%` (`330K / 765K`) | **37.9%** | **37.9%** | `1.10×` |
| `lnk` (`leaf`, `hoist_h=0`, 83 non-empty) | `37 / 83` (`44.6%`) | `36.0%` (`276K / 765K`) | **29.1%** | **29.1%** | `1.17×` |
| `lnk` (`top` / `leaf`, `hoist_h=1`) | **`0 / 51` (`0.0%`)** / **`0 / 83` (`0.0%`)** | **`0.0%`** | **`0.0%`** | **`0.0%`** | **`1.00×` (broken)** |

Even though `73%–79%` of `raddbg` shards pass by **count**, the `17` failing top-level shards (`18` incl. silent `demon_inc.c`) contain the heaviest compilation units (`disasm_inc.c`, `raddbg_inc.c`, `eval_inc.c`, `dbg_engine_inc.c`, `rdi_make_local.c`, `rdi_from_codeview.c`, `text.c`, `eval2.c`, `font_cache.c`, `raddbg_main.c#<tail>`), accounting for **66.7%–68.3%** of all `.c` cycles (`78.6%` of `.c` tokens).

### A3. Per-Shard Stage Cycles & Exact 8-Core LPT/Amdahl Ceiling vs `#5265` (`dc9b50f28`)

All timings are 5-rep per-shard medians converted via exact 9700X invariant TSC (`3.800 GHz`), with `98.4%–99.3%` of total compile cycles accounted and `-3.1%..+4.1%` probe overhead vs uninstrumented stock.

| Corpus & Granularity | Mode | Stock 1T ms | Probe 1T ms (`ovh`) | `INIT` + `THP_POP` | `H_PREAMBLE` (% 1T) | `C_SHARDS` (% 1T) | `ELF_WRITE` + `DEF_OVH` | Max Shard (`% 1T`) | `LPT_8W` (eff) | **#5290 Zero-Ovh Ideal 8W** | **#5265 `dc9b50f28` (`T2_real..T1_opt`)** |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg` (`top`, 63)** | **cold** | 34.530 | 35.399 (`+2.5%`) | 0.761 ms | **8.028 ms (`22.7%`)** | 25.234 ms (`71.3%`) | 1.092 ms | `disasm_inc.c` **6.477 ms (`18.3%`)** | 6.477 ms (`48.7%`) | **`2.16×` (`16.36 ms`)** | `1.69×–2.19×` (`15.79–20.44 ms`) |
| **`raddbg` (`leaf`, 172)** | **cold** | 34.530 | 35.942 (`+4.1%`) | 0.746 ms | **8.099 ms (`22.5%`)** | 25.764 ms (`71.7%`) | 1.092 ms | `zydis.c` **6.165 ms (`17.2%`)** | 6.165 ms (`52.2%`) | **`2.23×` (`16.10 ms`)** | `1.69×–2.19×` (`15.79–20.44 ms`) |
| `raddbg` (`top`, 63) | warm | 28.897 | 27.986 (`-3.2%`) | 0.000 ms | 5.274 ms (`18.8%`) | 21.831 ms (`78.0%`) | 0.590 ms | `disasm_inc.c` 5.732 ms (`20.5%`) | 5.732 ms (`47.6%`) | **`2.41×` (`11.60 ms`)** | `2.03×–2.23×` (`13.07–14.31 ms`) |
| `raddbg` (`leaf`, 172) | warm | 28.897 | 28.353 (`-1.9%`) | 0.000 ms | 5.243 ms (`18.5%`) | 22.282 ms (`78.6%`) | 0.582 ms | `zydis.c` 5.468 ms (`19.3%`) | 5.468 ms (`50.9%`) | **`2.51×` (`11.29 ms`)** | `2.03×–2.23×` (`13.07–14.31 ms`) |
| `radbin` (`top`, 34) | cold | 9.601 | 9.764 (`+1.7%`) | 0.327 ms | **3.679 ms (`37.7%`)** | 5.489 ms (`56.2%`) | 0.132 ms | `base_inc.c` 1.874 ms (`19.2%`) | 1.874 ms (`36.6%`) | **`1.62×` (`6.01 ms`)** | `1.57×–1.88×` (`5.18–6.19 ms`) |
| `radbin` (`leaf`, 76) | cold | 9.601 | 9.916 (`+3.3%`) | 0.339 ms | **3.721 ms (`37.5%`)** | 5.583 ms (`56.3%`) | 0.133 ms | `base_strings.c` 0.682 ms (`6.9%`) | 0.698 ms (`99.9%`) | **`2.03×` (`4.89 ms`)** | `1.57×–1.88×` (`5.18–6.19 ms`) |
| `radbin` (`top` / `leaf`) | warm | 8.001 | 8.093 / 8.140 | 0.000 ms | 2.809 / 2.805 ms | 5.057 / 5.086 ms | 0.118 ms | 1.752 / 0.619 ms | 1.752 / 0.636 ms | **`1.73×` / `2.29×`** | `1.88×–2.10×` (`3.84–4.29 ms`) |
| `lnk` (`top`, 51) | cold | 12.069 | 12.423 (`+2.9%`) | 0.357 ms | **3.904 ms (`31.4%`)** | 7.731 ms (`62.2%`) | 0.260 ms | `base_inc.c` 1.998 ms (`16.1%`) | 1.998 ms (`48.4%`) | **`1.91×` (`6.52 ms`)** | `1.75×–2.13×` (`5.73–6.99 ms`) |
| `lnk` (`leaf`, 96) | cold | 12.069 | 12.559 (`+4.1%`) | 0.360 ms | **3.899 ms (`31.0%`)** | 7.849 ms (`62.5%`) | 0.265 ms | `<root_tail>` 0.860 ms (`6.8%`) | 0.982 ms (`99.9%`) | **`2.28×` (`5.51 ms`)** | `1.75×–2.13×` (`5.73–6.99 ms`) |
| `lnk` (`top` / `leaf`) | warm | 10.321 | 10.276 / 10.330 | 0.000 ms | 2.824 / 2.815 ms | 7.080 / 7.184 ms | 0.203 ms | 1.829 / 0.808 ms | 1.829 / 0.898 ms | **`2.12×` / `2.64×`** | `2.15×–2.42×` (`4.29–4.83 ms`) |
| `sqlite3` (control) | cold / warm | 8.507 / 8.190 | 8.535 / 7.850 | 0.277 / 0 | 8.145 / 7.737 ms | 0.000 ms | 0.049 / 0.039 ms | — | 0.000 ms | **`1.00×`** | `1.97×–2.24×` / `2.10×–2.33×` |

#### Top-8 Cold `.c` Shards of `raddbg_main.c` (`top` vs `leaf`, ms @ 3.800 GHz)

| Rank | Top Shard (`ISO`) | Total ms (`%1T`) | `IO` | `LEX` | `INT+PP` | `FS+ST` | `FN_IM` | `FN_DF` | `ENC` | Leaf Shard (`ISO`) | Total ms (`%1T`) |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|
| 1 | `disasm/disasm_inc.c` (`FAIL`) | **6.477 (`18.3%`)** | 0.020 | 1.416 | 2.623 | 1.841 | 0.226 | 0.292 | 0.057 | `third_party/zydis/zydis.c` (`FAIL`) | **6.165 (`17.2%`)** |
| 2 | `raddbg/raddbg_inc.c` (`FAIL`) | **5.819 (`16.4%`)** | 0.027 | 0.282 | 0.759 | 0.620 | 0.000 | 3.527 | 0.610 | `raddbg/raddbg_core.c` (`FAIL`) | **2.535 (`7.1%`)** |
| 3 | `base/base_inc.c` (`PASS`) | **2.293 (`6.5%`)** | 0.080 | 0.294 | 0.599 | 0.174 | 0.160 | 0.842 | 0.140 | `raddbg/raddbg_eval.c` (`FAIL`) | **1.490 (`4.1%`)** |
| 4 | `eval/eval_inc.c` (`FAIL`) | **1.057 (`3.0%`)** | 0.030 | 0.058 | 0.179 | 0.129 | 0.012 | 0.560 | 0.089 | `base/base_strings.c` (`FAIL`) | **0.819 (`2.3%`)** |
| 5 | `dbg_engine/dbg_engine_inc.c` (`FAIL`) | **0.986 (`2.8%`)** | 0.013 | 0.065 | 0.165 | 0.054 | 0.000 | 0.601 | 0.089 | `raddbg/raddbg_views.c` (`FAIL`) | **0.798 (`2.2%`)** |
| 6 | `ui/ui_inc.c` (`PASS`) | **0.821 (`2.3%`)** | 0.016 | 0.026 | 0.228 | 0.051 | 0.000 | 0.420 | 0.079 | `dbg_engine/dbg_engine_ctrl.c` (`PASS`) | **0.768 (`2.1%`)** |
| 7 | `rdi_make/rdi_make_local.c` (`FAIL`) | **0.766 (`2.2%`)** | 0.013 | 0.038 | 0.196 | 0.051 | 0.000 | 0.402 | 0.068 | `raddbg/raddbg_widgets.c` (`FAIL`) | **0.746 (`2.1%`)** |
| 8 | `dwarf/dwarf_inc.c` (`PASS`) | **0.720 (`2.0%`)** | 0.032 | 0.039 | 0.296 | 0.028 | 0.003 | 0.271 | 0.046 | `base/base_hash.c` (`PASS`) | **0.684 (`1.9%`)** |

**Why `#5290` fails structurally on `raddbg`:**
1. **Irreducible `.h` preamble (`8.03–8.10 ms` cold, `22.6%` of 1T; `37.7%` on `radbin`, `31.4%` on `lnk`):** `base_inc.h` alone expands `305K` tokens across 611 files (incl. AVX-512 intrinsics), `raddbg.meta.h` is `6.35 MB`, and `render_inc.h` pulls `glext.h`.
2. **Monolithic `zydis.c` straggler (`6.17 ms` cold, `17.2%` of 1T):** Even at leaf granularity (`172` shards), 8-core LPT worker loads are `[6.17, 2.80, 2.80, 2.80, 2.80, 2.80, 2.80, 2.80] ms` — **7 of 8 cores sit idle for `3.37 ms` (`52.2%` efficiency)** waiting on `zydis.c`'s giant decoder tables (`LEX + INTERN + PP + FILE_SCOPE = 5.58 ms` inside one file!).
3. **Zero-overhead ceiling is already `<= 2.23×` cold**, before paying ANY of: (a) cross-shard manifest/hoist pass, (b) cloning the post-`.h` `WfEngine` state (506K tokens / 25K macros / 20K+ idents) to 8 workers, (c) `#5268` 8-worker simultaneous cold memory zeroing (`2.2–2.6 M cyc` per 2 MiB huge page past L3), or (d) Phase-3 unity ELF + `static` symbol merge (`3,121` cross-top static edges). Including realistic cold worker zeroing + snapshot + merge (`+2–4 ms`) yields **`~1.6–1.9×` cold** on `raddbg` (`~1.3–1.6×` `radbin`, `~1.5–1.8×` `lnk`, `1.00×` `sqlite3`).

---

## Part B — Parallel `#include` Fan-Out & I/O Floor (#5258)

Receipts: [`tools/bench_inc_io.c`](tools/bench_inc_io.c), [`tools/run_io_bench.c`](tools/run_io_bench.c), [`part_b/io_bench_results.tsv`](part_b/io_bench_results.tsv), [`part_b/io_bench_kf0_followup.tsv`](part_b/io_bench_kf0_followup.tsv), [`part_b/lists/`](part_b/lists/).

### B1. Stock Engine Cold I/O Footprint (`probe_a_timing` `IO_STATS` + `OPEN_READ`)

Stock single-file unity `buster-wf-cc` (`c_wavefront_pp.c:wf_pp_push_fd_cold`) `read()`s files `< 64 KiB` into its 2 MiB THP-backed VFS arena and **`mmap(..., PROT_READ, MAP_PRIVATE | MAP_FIXED, fd, 0)`s files `>= 64 KiB`** directly into the top of `src_arena`:

| Corpus | Unique Files | `< 64 KiB` (`read`) | `>= 64 KiB` (`mmap`) | Stock `open` Calls (`hdr` cache hits) | Cold Engine `OPEN_READ` (`top` mode) | Stock Full Cold `cyc_k` (`#5265` Phase-1 `cyc_k`) |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg` | 759 (`32.32 MB`) | 712 (`5.33 MB`, `16.6%`) | 47 (`26.95 MB`, `83.4%`) | 771 (`169`) | **1.936 ms** | `24.54 M` (**`11.85 M`**) |
| `radbin` | 506 (`7.02 MB`) | 484 (`3.56 MB`, `50.7%`) | 22 (`3.47 MB`, `49.3%`) | 508 (`124`) | **0.967 ms** | `8.59 M` (`5.62 M`) |
| `lnk` | 547 (`7.92 MB`) | 521 (`3.83 MB`, `50.4%`) | 25 (`3.77 MB`, `49.6%`) | 552 (`145`) | **1.039 ms** | `9.12 M` (`6.09 M`) |

### B2. Standalone 1T (CPU 2) vs 8T (Cores `0–7`) × `THP=on` vs `THP=off` (`keep_fds=0`, `running=100.00%`)

`io_med_ms` times `mmap(arena) + thread spawn/barrier + openat/fstat/(read|mmap[+touch])/close + join`; `outer_med_ms` is fresh-process `fork+exec+waitpid` wall time (`15–21` reps wall, `5` reps `perf stat -j`; `THP=off` via per-process `prctl(PR_SET_THP_DISABLE)` + `MADV_NOHUGEPAGE`, sysfs untouched).

| Benchmark (`keep_fds=0` unless noted) | `THP` | 1T `io_ms` (`outer_ms`) | 8T `io_ms` (`outer_ms`) | Net 8T `io` Gain (`outer`) | `%` of Stock Cold Wall | 1T `cyc_k` (M) | 8T `cyc_k` (M) | 1T / 8T `min_flt` | 8T `spawn+join` (ms) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `empty` (0 files — thread floor) | on | 0.004 (`0.140`) | 0.089 (`0.228`) | `-0.085 ms` (`-0.088`) | — | 0.39 | 0.93 | 64 / 82 | **0.076** |
| `empty` (0 files — thread floor) | off | 0.003 (`0.139`) | 0.088 (`0.219`) | `-0.085 ms` (`-0.080`) | — | 0.39 | 0.90 | 64 / 85 | **0.076** |
| **`raddbg` `hybrid_touch` (stock-faithful, `kf0`)** | **on** | **1.282 (`1.656`)** | **0.964 (`1.269`)** | **`+0.318 ms` (`+0.387`)** | **`0.92%` (`1.12%`)** | **7.56** | **23.16** | 616 / 657 | 0.094 |
| `raddbg` `hybrid_touch` (`kf1` stock 1T ref) | on | 1.208 (`1.671`) | *(132.22 ms RCU cliff!)* | — | — | **6.93** | *(16.84)* | 616 / 657 | — |
| `raddbg` `hybrid_touch` (`kf0`) | off | 1.776 (`2.203`) | 0.695 (`0.947`) | `+1.081 ms` (`+0.586` vs 1T on) | `1.70%` vs stock 1T on | 10.23 | 17.50 | 1,941 / 2,223 | 0.080 |
| **`raddbg` `hybrid_touch` (`lpt1` oracle, `kf0`)** | **on** | **1.275 (`1.691`)** | **0.647 (`0.967`)** | **`+0.628 ms` (`+0.724`)** | **`1.82%` (`2.10%`)** | **7.29** | **22.62** | 624 / 659 | 0.094 |
| `raddbg` `hybrid_touch` (`lpt1` oracle, `kf0`) | off | 1.761 (`2.231`) | 0.527 (`0.821`) | `+1.234 ms` (`+0.748` vs 1T on) | `2.17%` vs stock 1T on | 10.33 | 17.40 | 1,947 / 2,203 | 0.086 |
| `raddbg` `hybrid_notouch` (`kf0`) | on | 0.815 (`1.047`) | 0.527 (`0.828`) | `+0.288 ms` (`+0.219`) | `0.83%` | 5.39 | 15.87 | 162 / 207 | 0.087 |
| `raddbg` `read_all` (shared VMA, no `mmap`) | on | 3.397 (`3.849`) | 2.886 (`3.346`) | `+0.510 ms` (**`-1.60 ms` vs 1T hybrid!**) | **regresses** | 20.75 | **76.56** | 175 / 239 | 0.132 |
| `raddbg` `read_all` (shared VMA, no `mmap`) | off | 5.693 (`6.350`) | 3.359 (`3.727`) | `+2.333 ms` (**`-2.08 ms` vs 1T hybrid!**) | **regresses** | 33.24 | 57.56 | 8,067 / 8,323 | 0.142 |
| `raddbg` `read_split` (8 private VMAs) | on | 3.337 (`3.772`) | 3.024 (`3.637`) | `+0.313 ms` (**`-1.74 ms` vs 1T hybrid!**) | **regresses** | 20.85 | **66.57** | 175 / 205 | 0.128 |
| `raddbg` `read_all` (`lpt1`, `kf0`) | on | 3.396 (`3.890`) | 2.782 (`3.268`) | `+0.614 ms` (**`-1.51 ms` vs 1T hybrid!**) | **regresses** | 20.75 | **85.88** | 177 / 226 | 0.123 |
| `radbin` `hybrid_touch` (`kf0`) | on | 0.600 (`0.818`) | 0.361 (`0.595`) | `+0.239 ms` (`+0.223`) | `2.49%` (`2.32%`) | 3.68 | 13.20 | 202 / 234 | 0.081 |
| `radbin` `read_all` (`kf0`) | on | 0.617 (`0.818`) | 0.592 (`0.846`) | `+0.025 ms` (**`-0.027` outer!**) | **regresses outer** | 4.85 | 20.21 | 131 / 176 | 0.091 |
| `lnk` `hybrid_touch` (`kf0`) | on | 0.654 (`0.879`) | 0.397 (`0.644`) | `+0.257 ms` (`+0.236`) | `2.13%` (`1.96%`) | 3.97 | 16.04 | 221 / 258 | 0.083 |
| `lnk` `read_all` (`kf0`) | on | 0.670 (`0.873`) | 0.638 (`0.908`) | `+0.033 ms` (**`-0.034` outer!**) | **regresses outer** | 5.43 | 25.17 | 136 / 183 | 0.091 |

### B3. Three Systems-Level Findings Explaining Why `#5258` Cannot Move Cold `raddbg`

1. **Stock `mmap(>=64K)` already eliminated 83.4% of `raddbg`'s copy/zeroing traffic:** Only `6.93–7.56 M` `cyc_k` (`1.21–1.28 ms`) is actual file `openat + fstat + read/mmap + page-fault` across all 759 files — `58.5%` of `#5265`'s `11.85 M` Phase-1 `cyc_k` and `28.2%` of full stock's `24.54 M` `cyc_k`. The remaining `~4.9 M` `cyc_k` in `#5265` (and `~17 M` in full stock) is anonymous compiler slab/table zeroing, not file I/O. Even eliminating 100% of stock file I/O (`1.28 -> 0.00 ms`) could not reach the `1.5 ms` gate!
2. **8-thread `read()` hits `#5268`'s 2 MiB THP `clear_page_erms` wall:** Reading all `32.32 MB` into anonymous memory on 8 cores explodes kernel cycles `3.7×` (`20.75 M -> 76.56–85.88 M cyc_k`), making 8T `read_all` (`2.78–2.89 ms`) and 8T `read_split` (`3.02–3.29 ms`) more than **2.2× slower** than stock single-threaded `hybrid_touch` (`1.28 ms`). Even `hybrid_touch` on 8 cores triples `cyc_k` (`7.56 M -> 23.16 M`) from `mm->mmap_lock` + concurrent VFS arena zeroing, netting only `0.32 ms` (`0.92%`) in include order and `0.63 ms` (`1.82%`) with oracle LPT scheduling.
3. **Linux `files_struct` `expand_files` / `synchronize_rcu` 150× trap (`keep_fds=1`):** Stock single-threaded `buster-wf-cc` skips `close()` on included headers (`wf_hdr_fd_done`) until `_exit(0)`. When 8 threads share `current->files` (`files->count > 1`) and grow the fd table past `64 -> 128 -> 256 -> 512 -> 1024` open fds simultaneously, Linux stalls on RCU grace periods (`123–143 ms` wall with only `9–17 M` CPU cycles across `raddbg`, `radbin`, and `lnk` — a **150× catastrophe**!). Any future multi-threaded reader must close fds immediately (`keep_fds=0`).

---

## Implications for Single-File Multicore Wavefront

Neither `#5290` (file-level unity sharding, capped at `2.16×–2.23×` cold ideal by `.h` preamble + `zydis.c`, and requiring cross-shard hoisting + unity static linking + macro-mutation handling) nor `#5258` (parallel `#include` reading, capped at `0.32–0.63 ms` = `0.9%–1.8%` net wall gain) breaks the `< 3×` cold ceiling established in Moonshot B (`dc9b50f28`). Reaching `3.5×+` on cold single-file unity compiles requires attacking the two actual irreducible walls directly:
1. **Cross-build / persistent `.h` preamble state** (eliminating the `8.0–8.1 ms` cold `.h` preamble + `base_inc.h` / `raddbg.meta.h` re-parsing, which is `22.6%` of `raddbg`, `37.7%` of `radbin`, and `31.4%` of `lnk`).
2. **Intra-file parallelism inside large monolithic `.c` files** (specifically `zydis.c` `6.17 ms` = `17.2%` of `raddbg`, `raddbg_core.c` `2.54 ms`, and `sqlite3.c` `8.15 ms`), where file-level sharding has zero leverage.

---
Agent session: 685d8bb3-fa62-4ace-83d1-4a4f02fa0c97 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)

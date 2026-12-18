# Wavefront #5490 Pre-Build Census: Single-Core `0C` `WF_STG_LEX` Directive Handling

- **Issue:** [buster14a/buster#5490](https://github.com/buster14a/buster/issues/5490) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), Roadmap [#5219](https://github.com/buster14a/buster/issues/5219), Phase [#5296](https://github.com/buster14a/buster/issues/5296))
- **Predecessor Checked First:** [`wavefront-5483-v35a-lex-census-2026-12-18`](https://github.com/buster14a/buster-performance/tree/b400b6e83/docs/measurements/wavefront-5483-v35a-lex-census-2026-12-18) (`b400b6e83`) — `wf_lex_tile_core` and `wf_warp_inactive_if` were NOT re-measured.
- **Baseline:** `buster14a/buster` clean `origin/main` at `a8718545394531359781c10b19429195f5e12888` (ZERO production edits; exported via `git archive` into `~/buster-fast-bench/census-5490-lex-directives/`).
- **Host & Toolchain:** Ryzen 7 9700X (`benchpress`, Linux `6.18.50-2-lts`, CPU 2 pinned, `cpu10` offline, `performance` governor, pinned CI Clang `23.1.4` `-O3 -march=znver5`, `perf 7.2.9-1`, per-command `exclusive.sh`).
- **Hygiene & Verification:**
  - `.text` byte-identity between stock and `-gline-tables-only`: **4/4 executable sections IDENTICAL** (`.text` = `1,433,773 B`, SHA-256 `2f787540639c0bb445d9ed50822e41092ac7458d44c5f6529021e065571c313e`).
  - Hardware PMC passes (`perf stat -r 5`, strictly `<= 4` PMCs/pass across 21 passes): **`100.00%` minimum running share** across all 7 corpora.
  - `perf record` captures (`cycles:u`, `instructions:u`, `L1-dcache-load-misses:u`, `L1-icache-load-misses:u`, `branch-misses:u`, LBR `-j any,u`, IBS Op `cnt_ctl=0`): **`49/49` captures with `PERF_RECORD_THROTTLE == 0`**.
  - Lock-hold settle telemetry: all holds settled quietly (`0.00–0.03` busy CPUs, zero busy background processes; see [summary_hygiene.tsv](summary_hygiene.tsv)).
  - Part 2 passive read-only probe parity: **`1,374 / 1,374` exact `.o` SHA-256 parity** (`1,373/1,374` direct + `lnk/lnk.o` verified byte-identical same-second via `cmp -s` because `lnk_config.c` embeds `__TIME__`; see [parity_1374_log.txt](parity_1374_log.txt)).
  - Single-stage ownership: excludes lazy `wf_pp_parse_macro_body_cold` (owned by `WF_STG_PP`, reported separately for reference), AND explicitly splits `#include` calls between `WF_STG_LEX` direct calls (`18.4%` `musl` / `28.8%` `lua`) and `WF_STG_PP` compositional replay calls via `wf_hdr_cont_advance_cold` (`81.6%` `musl` / `71.1%` `lua`, `c_wavefront.c:4106–4108`) so nothing is double-counted with `#5489`.

---

## Executive Verdict: **NARROW GO** (3 Concrete Mechanisms on `musl1336` + `raddbg_main.c`; **NO-GO** on `sqlite3.c` and `#if`/`#ifdef`)

| #5490 GO Gate Criterion | Required for GO | Strict `WF_STG_LEX`-Only Ceiling | Full Directive-Handler Ceiling *(incl. `wf_hdr_cont_advance_cold` `#include`)* | Result |
|---|---:|---:|---:|---|
| **`sqlite3.c` removable** | `>= 1.0 M` cyc | `0.58–0.98 M` (`0.49–0.80 M` top 3) | `0.58–0.98 M` (`0.49–0.80 M` top 3) | **FAIL (NO-GO)** |
| **`raddbg_main.c` removable** | `>= 2.5 M` cyc | `2.11–3.13 M` (`1.96–2.85 M` top 3) | `2.11–3.13 M` (`1.96–2.85 M` top 3) | **BORDERLINE** (M2+M3+M1 = `1.88–2.73 M`) |
| **`musl1336` removable** | `>= 3.0 M` cyc | `2.41–3.58 M` (`2.21–3.23 M` top 3) | **`3.92–5.70 M`** (**`3.72–5.35 M`** top 3) | **PASS** (full `#include` handler; borderline LEX-only) |
| **`.text.wf_hot_fe` L1I regression** | `0 B` regression | **`0 B`** (all directive code lives in `.text.wf_warm_fe`) | **`0 B`** | **PASS** |

### Why **NARROW GO** (Not Broad Directive Rewrite, Not Flat NO-GO)
1. **`sqlite3.c` is fragmented below gate (`NO-GO`):** Only `12,949` executed directives across `3.578 M` cycles:u (`3.152 M` IBS0); `65.6%` of directive bursts have length 1 (`3,660 / 5,575`) and only `3,178` `#define`s occur in streaks `>= 4`. Even summing every mechanism yields `0.58–0.98 M` (`< 1.0 M`).
2. **`#if` and `#ifdef` are near floor (`NO-GO`):** `wf_try_eval_if_flat` already handles **`93.9%–99.5%`** of all `#if`/`#elif` lines (`42` escapes on `sqlite3`, `127` on `lua`, `23` on `musl`, `138` on `raddbg`); `wf_pp_eval_if_cold` is only **`0.011–0.087 M` cycles**. `wf_is_macro_defined_src` is `0.128–0.460 M` cycles and dominated by inherent macro-definedness entropy (`26.6%–49.6%` true).
3. **Three concrete, PC-exact hardware bottlenecks pass the `musl1336` gate (`3.72–5.35 M` full `#include`-handler scope; `2.21–3.23 M` strict `WF_STG_LEX`-only) and deliver `1.96–2.85 M` on `raddbg_main.c` (`1.03–1.53 M` on `lua`) with `0 B` `.text.wf_hot_fe` impact:**
   - **M4 (`#include` handler — `1.85–2.60 M` `musl`, `0.53–0.73 M` `lua`, `0.08–0.12 M` `raddbg`):**
     - `81.6%` (`11,379 / 13,939`) of `musl` and `71.1%` (`4,115 / 5,785`) of `lua` `wf_pp_handle_include_impl_cold` calls originate from recorded `WfHdrIncPoint`s (`wf_hdr_cont_advance_cold`, `WF_STG_PP` timer at `c_wavefront.c:4106`) yet re-run a **scalar byte-by-byte filename copy loop** (`c_wavefront_pp.c:12375` — the **#1 single LBR mispredict PC in all directives on both `musl` (`9.30 K`, `0.238 M`) and `lua` (`9.29 K`, `0.238 M`)**, burning `46.7%` of `wf_pp_handle_include_impl_cold` IBS0 on `lua`!), `strlen`, `wf_pp_hash_name`, and the inline VFS HT probe. Caching resolved `(vidx, nhash, is_angled)` in `WfHdrIncPoint` + 64 B AVX-512 name scan removes **`1.10–1.45 M`** on `musl` and **`0.50–0.68 M`** on `lua`.
     - In `wf_cond_hdr_try_cold` (`2.099 M` cycles:u / `1.225 M` IBS0 / `156.8 K` L1D misses / `21.22 K` LBR bmiss on `musl`), **Clang 23.1.4 auto-vectorized the `"avoids Zen 5 microcoded VPGATHERDQ!"` loop (`c_wavefront_pp.c:11436`) straight into `vpgatherqq` (`14.1%` IBS0 at `0x4789c8`/`0x478950`)** AND left `L11444`/`L11449` (`nid == 0 || ...`) branchy (`21.22 K` bmiss = `0.543 M` @25.6c). Disabling gather vectorization + precomputing `(neg_word, neg_bit)` branchlessly removes **`0.75–1.15 M`** on `musl`.
   - **M3 (`#define` fast-path + fused `>=4` streak batching — `1.45–2.10 M` `musl`, `0.80–1.23 M` `raddbg`, `0.23–0.38 M` `lua`, `0.18–0.32 M` `sqlite3`, 100% `WF_STG_LEX`-owned):**
     - **Why `musl` still burns `5.83 M` (`5.47 M` excl. `#undef`) in `#define` after `#5271`:**
       1. `#5271`'s `wf_prefetch_define_burst_leaf` is **bypassed on `86.5%` (`4,160 / 4,808`) of `musl`'s `>=4` `#define` streaks** (`48,928` defines = `80.1%` of `musl`'s `61,071` `#define`s!) because `c_wavefront_lex.c:3550` skips prefetch whenever `eng->batch_ident_persist && !eng->hdr_rec_active` (`99.99%` of `musl` defines have `batch_ident_persist == true`!), leaving `73.6 K` L1D misses (`1.72`/define) in `wf_register_define` (`2.745 M` cyc, `9.57 M` insns) while `L3548` still mispredicts **`8.35 K` times (`0.214 M`)**!
       2. **`71.3%` (`12,948 / 18,171`) of `musl`'s escapes into `wf_pp_define_full_cold` (`2.099 M` cyc) are trivial 1-token ident aliases (`9,332` = `51.4%`) or 1-token `U`/wide ints (`3,616` = `19.9%`)**.
       3. **`def_esc_empty_cmt == 0` across ALL 7 corpora (0 / 44,904 calls!)** — meaning all **`29,442` calls** (`16,033` `musl`, `3,925` `raddbg`, `3,124` `lua`) to `wf_pp_tail_is_ws_or_comment` at `c_wavefront_pp.c:9160` are **100% dead redundant work** on `<=64 B` lines!
     - Deleting the dead empty check + fast-pathing 1-tok ident/`U`-int + replacing the separate `wf_prefetch_define_burst_leaf` (`0.618 M` `raddbg`, `0.216 M` `musl`) with a fused 8-wide batched `#define` streak removes **`1.45–2.10 M` `musl`** and **`0.80–1.23 M` `raddbg`**.
   - **M2 + M1 (SIMD `wf_pp_tail_is_ws_or_comment` `/* */` + `wf_warp_directive_line` tail + branchless `#`-ws/cont — `1.08–1.50 M` `raddbg`, `0.42–0.65 M` `musl`, `0.29–0.44 M` `sqlite3`, 100% `WF_STG_LEX`-owned):**
     - `raddbg` has **`5,080`** `>64 B` single-int `#define`s with long trailing `/* ... */` comments (`5,323` `/* */` hits in `wf_pp_tail_is_ws_or_comment`), which scans **1 byte per iteration** (`c_wavefront_lex.c:2459`), burning **`0.935 M` IBS0 / `0.650 M` cycles:u (`1.20 M` insns)** on `raddbg` (`0.178 M` IBS0 on `sqlite3`) right after `wf_warp_directive_line` (`1.014 M` cycles:u on `raddbg`) already scanned the same line! Vectorizing `/* */` + sharing tail status removes **`0.70–0.95 M` on `raddbg`**.
     - Inside `wf_handle_directive`, branchless `#`-ws (`L3469`, `3.0–4.8 K` bmiss), compact dispatch + `#ifdef`/`#ifndef` unification (`L3486`/`L3712`), single-test continuation (`L3905`), and hoisted `def_streak` (`L3548`) remove **`0.38–0.55 M` `raddbg`**, **`0.40–0.60 M` `musl`**, and **`0.16–0.24 M` `sqlite3`**.

---

## Part 1: Hardware PMC, Zero-Skid LBR, & IBS0 PC Breakdown (All 7 Corpora)

### 1.1 Directive Sub-Pool Totals (`cycles:u` / `IBS0` M cyc, `100.00%` Running Share)

Full per-symbol breakdown in [summary_part1_directives.tsv](summary_part1_directives.tsv). Lazy `wf_pp_parse_macro_body_cold` (`WF_STG_PP`-owned) is strictly excluded from totals and listed separately below.

| Directive Sub-Pool | `sqlite3` | `shell` | `lua` (33) | `musl` (1,336) | `radbin` | `lnk` | `raddbg` |
|---|---:|---:|---:|---:|---:|---:|---:|
| **Dispatch** (`wf_handle_directive*`, `warp_dir_line`, `skip_dir_end`, `tail_ws`) | 1.669 / 1.495 | 0.794 / 0.825 | 1.665 / 1.424 | 4.050 / 3.154 | 1.657 / 1.454 | 1.686 / 1.502 | **4.343** / 3.661 |
| **`#define` + `#undef`** (`register_define*`, `define_full_cold`, `prefetch_burst`, `unregister`, intern cold) | 0.730 / 0.604 | 0.514 / 0.371 | 1.103 / 0.993 | **5.831** / 4.300 | 1.292 / 1.026 | 1.274 / 1.024 | **3.629** / 2.599 |
| **`#ifdef`/`#ifndef`** (`is_macro_defined*`, `pre_note_tested`, `hdr_rec_dep`) | 0.243 / 0.135 | 0.135 / 0.031 | 0.747 / 0.494 | 0.715 / 0.454 | 0.186 / 0.089 | 0.128 / 0.083 | 0.460 / 0.190 |
| **`#if`/`#elif` eval** (`try_eval_if_flat`, `eval_if_cold`, `if_name_value`, `ifx_*`, `skip_operand`) | 0.856 / 0.709 | 0.709 / 0.602 | **1.578** / 1.598 | 1.078 / 0.896 | 0.856 / 0.835 | 0.974 / 0.790 | 1.141 / 0.713 |
| **`#include` full tree** (`handle_include*`, `cond_hdr_try`, `hdr_try_match`, `open_or_vfs`, `pop`, guards)¹ | 0.078 / 0.209 | 0.171 / 0.215 | **1.772** / 1.756 | **5.888** / 4.731 | 0.470 / 0.398 | 0.423 / 0.601 | 0.713 / 0.983 |
| **`#pragma` / `#line`** | 0.000 / 0.000 | 0.000 / 0.000 | 0.000 / 0.000 | 0.000 / 0.000 | 0.000 / 0.000 | 0.000 / 0.011 | 0.032 / 0.000 |
| **TOTAL Directive Handler (`cycles:u` / `IBS0` M)** | **3.578** / 3.152 | **2.323** / 2.045 | **6.865** / 6.264 | **17.562** / 13.535 | **4.462** / 3.801 | **4.484** / 4.011 | **10.317** / 8.146 |
| **TOTAL Directive `insns` (M) / `IPC`** | 7.254 / 2.03 | 4.342 / 1.87 | 16.104 / 2.35 | 43.864 / 2.50 | 10.578 / 2.37 | 11.873 / 2.65 | 19.801 / 1.92 |
| **TOTAL Directive `bmiss` (K) / `@25.6 cyc` (M)** | 46.9 / 1.201 | 31.5 / 0.806 | 77.1 / 1.975 | 134.0 / 3.429 | 52.9 / 1.355 | 53.3 / 1.366 | 99.7 / 2.551 |
| **TOTAL Directive `L1D` / `L1I` misses (K)** | 38.4 / 38.7 | 28.5 / 31.7 | 150.4 / 95.5 | 614.5 / 272.6 | 64.5 / 62.3 | 77.1 / 63.9 | 156.9 / 102.7 |
| *(Excluded `WF_STG_PP` lazy: `wf_pp_parse_macro_body_cold`)* | *0.696* | *0.193* | *0.736* | *1.010* | *1.593* | *1.513* | *2.583* |

¹ *Single-stage ownership note:* On single-TU corpora (`sqlite3`, `shell`, `radbin`, `lnk`, `raddbg`), 100% of `#include` runs under `WF_STG_LEX`. On batch corpora (`musl`, `lua`), `wf_pp_handle_include_cold` is called both from `wf_handle_directive_slow_cold` (`WF_STG_LEX`: `2,560 / 13,939 = 18.4%` on `musl`, `1,668 / 5,785 = 28.8%` on `lua`) and from `wf_hdr_cont_advance_cold` (`WF_STG_PP` timer at `c_wavefront.c:4106`: `11,379 = 81.6%` on `musl`, `4,115 = 71.1%` on `lua`). Note that V3.5-A's 4-symbol `#include` subtotal (`2.212 M` `musl`, `0.941 M` `lua` here vs `1.968 M` / `0.957 M` at `7f176179`) excluded `wf_cond_hdr_try_cold` (`2.099 M` `musl`) and `wf_hdr_try_match_cold` (`0.703 M` `musl`, `0.403 M` `lua`).

### 1.2 Why `wf_handle_directive` Alone Drives `14.8%–26.1%` of All `LEX` LBR Mispredicts (and `22.1%–39.6%` With Dispatch Helpers)

Exact zero-skid Zen 5 LBR (`-j any,u`) mispredict attribution inside `wf_handle_directive` (`c_wavefront_lex.c:3449–3948`, scaled `K` branch misses; full table in [summary_part1_lbr_directives.tsv](summary_part1_lbr_directives.tsv) & [summary_part1_pc_exact.txt](summary_part1_pc_exact.txt)):

| Branch Site Inside `wf_handle_directive` | Mechanism / Root Cause | `sqlite3` (K) | `lua` (K) | `musl` (K) | `raddbg` (K) | Removable? |
|---|---|---:|---:|---:|---:|---|
| `L3590–3646` `#define <=64B` kind ladder | `nlen==nl_off` vs ws vs digit vs `full_cold` (`vlen==1/2/3+`) | 1.69 | 2.69 | **9.06** | **7.35** | Partial (~40–50% via unified/batched `#define`) |
| `L3548` `def_streak >= 3 && def_pf_rem == 0` | Fires every 16 defines; bypassed on `4,160` `musl` streaks! | 0.66 | 1.83 | **8.35** | **6.66** | Yes (~60–70% via fused streak loop) |
| `L3486` `switch (d2)` + `L3712` `c2=='d'/'n'` | Binary tree over `'en'/'el'/'de'/'if'/'un'` + `#if`/`#ifdef`/`#ifndef` | **5.90** | **5.87** | **7.87** | **9.88** | Partial (~35%; directive-kind transition entropy is inherent) |
| `L3905–3947` inter-directive continuation | 3-way ladder (`'\n'+'#'` vs `<=' '` vs `'#'`) + `while (running)` | 2.62 | 3.18 | **7.63** | **5.28** | Partial (~50% via single 64 B ws-skip + 1 test) |
| `L3469` leading ws after `#` (`#  define`) | `BUSTER_UNLIKELY` branch mispredicts on indented directives (`17–28%`!) | **3.00** | **4.40** | 2.86 | **4.82** | **100% removable** (branchless SIMD ws-skip) |
| `L3582` `m_nl`/`m_bs` + `L3539` `stop_lex` + `L3489` `#endif` + rest | Inherent line length / tile flush / trailing comment | 3.55 | 3.92 | 4.77 | 10.32 | Low (~10–20%) |
| **Total `wf_handle_directive` LBR (`K` / `@25.6c` M)** | **`6,326 B` in `.text.wf_warm_fe`** | **17.42 K** (`0.446 M`) | **21.89 K** (`0.560 M`) | **40.54 K** (`1.038 M`) | **44.31 K** (`1.134 M`) | `~6.5–15 K` (`0.17–0.38 M`) |

### 1.3 Key Zero-Skid IBS0 & LBR Hot PCs Outside `wf_handle_directive`

- **`wf_pp_handle_include_impl_cold` (`c_wavefront_pp.c:12375–12377`):** Scalar byte-by-byte filename copy loop (`0x47f4d0..0x47f4f4`) + `strlen` (`0x47f539`) burns **`0.373 M` IBS0 (`46.7%` of function) + `9.29 K` LBR bmiss (`0.238 M`) on `lua`**, and **`0.505 M` IBS0 (`31.1%`) + `9.30 K` LBR bmiss (`0.238 M`) on `musl`** — the single hottest directive mispredict PC on both corpora.
- **`wf_cond_hdr_try_cold` (`c_wavefront_pp.c:11436, 11444–11449`):** On `musl` (`2.099 M` cycles:u, `1.225 M` IBS0, `156.78 K` L1D misses), Clang 23.1.4 auto-vectorized line 11436 into **`vpgatherqq (%r12,%zmm0,8),%zmm1{%k1}`** (`14.1%` IBS0 at `0x4789c8`/`0x478950`), while `L11444`/`L11449` (`while (hit)` + `if (nid == 0 || ...)`) burn **`21.22 K` LBR bmiss (`0.543 M` @25.6c)**.
- **`wf_pp_tail_is_ws_or_comment` (`c_wavefront_lex.c:2459`):** Scalar byte-by-byte `/* ... */` scanner (`0x468470..0x468485`) burns **`0.935 M` IBS0 / `0.650 M` cycles:u (`1.20 M` insns, `3.21 K` LBR bmiss)** on `raddbg` (`0.178 M` IBS0 on `sqlite3`).
- **`wf_register_define` (`c_wavefront_intern.c:2063, 2173–2267`):** On `musl` (`2.745 M` cycles:u, `2.167 M` IBS0, `9.57 M` insns, `73.6 K` L1D misses), `intern_t1m` + `hash_helper` take `0.811 M` IBS0 (`1.849 M` cycles:u, `3.82 K` LBR bmiss on length tier `(nlen-9)<=15`), and scattered 6-array macro writes (`WfMacro`, `mac_fast`, `mac_fast_id`, `macro_of_ident`, `macro_ident_id`, `macro_pdep`, `is_macro_bits`, `is_defined_bits`, `defined_bloom`) take `1.023 M` IBS0 (`0.607 M` cycles:u).

---

## Part 2: Passive Read-Only Directive Taxonomy & Escape Audit (`1,374/1,374` `.o` Parity)

Full 176-metric table in [summary_part2_taxonomy.tsv](summary_part2_taxonomy.tsv) and per-directive costs in [summary_part2_per_directive.tsv](summary_part2_per_directive.tsv).

### 2.1 Exact Directive Counts & Cycles/Directive by Kind

| Corpus | Total Dirs | `cyc/dir` (`ins/dir`) | `#define` (empty / 1-int / 1-id / 1-str+oth / multi-obj / func) | `#undef` | `#ifdef` / `#ifndef` | `#if` / `#elif`(act+inact) | `#else` / `#endif` | `#include` (dir / total calls) | `#pragma` / `#line` / `#` |
|---|---:|---:|---|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 12,949 | 276.3 (`560`) | **5,241** (`574` / `2,837` / `546` / `61` / `545` / `678`) | 225 | 1,652 / 1,229 | 1,580 / 78 | 354 / 2,290 | 300 / 300 | 0 / 0 / 0 |
| `shell` | 7,965 | 291.7 (`545`) | **3,582** (`555` / `1,595` / `615` / `59` / `407` / `351`) | 285 | 670 / 498 | 1,043 / 62 | 206 / 1,198 | 421 / 421 | 0 / 0 / 0 |
| `lua` (33) | 18,163 | 378.0 (`887`) | **6,692** (`1,215` / `1,047` / `793` / `160` / `2,124` / `1,354`) | 811 | 818 / 671 | 4,216 / 103 | 700 / 2,482 | 1,670 / **5,785** | 0 / 0 / 0 |
| `musl` (1,336) | 85,636 | 205.1 (`512`) | **61,071** (`9,419` / `37,145` / `9,332` / `270` / `2,770` / `2,136`) | 7,038 | 3,785 / 680 | 4,535 / 142 | 96 / 5,718 | 2,560 / **13,939** | 11 / 0 / 0 |
| `radbin` | 16,807 | 265.5 (`629`) | **8,446** (`776` / `2,378` / `1,289` / `154` / `952` / `2,901`) | 732 | 1,364 / 878 | 1,696 / 140 | 353 / 2,325 | 835 / 835 | 38 / 0 / 0 |
| `lnk` | 17,295 | 259.3 (`687`) | **8,559** (`791` / `2,408` / `1,315` / `179` / `974` / `2,896`) | 712 | 1,373 / 861 | 1,888 / 146 | 363 / 2,403 | 921 / 921 | 69 / 0 / 0 |
| `raddbg` | 38,962 | 264.8 (`508`) | **26,415** (`1,023` / `18,120` / `1,765` / `237` / `1,811` / `3,463`) | 891 | 1,916 / 1,998 | 2,101 / 218 | 431 / 3,691 | 1,236 / 1,236 | 65 / 0 / 0 |

### 2.2 Exact Escape Audit into `wf_pp_define_full_cold` & `wf_pp_eval_if_cold`

- **`wf_pp_define_full_cold` mutually exclusive escape reasons (`100%` accounted):**

| Corpus | Total Escapes (`%` of `#define`) | `func_like` | `single_ident` | `u_or_wide_int` | `paren/neg/L_int` | `multi_le64` | `multiline_splice` | `plain_int_missed` | `str/chr/oth` | **`empty_cmt`** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 2,000 (`38.2%`) | 678 (`33.9%`) | 546 (`27.3%`) | 90 (`4.5%`) | 118 (`5.9%`) | 451 (`22.6%`) | 12 | 33 | 61 | **0** |
| `lua` | 4,478 (`66.9%`) | 1,354 (`30.2%`) | 793 (`17.7%`) | 5 (`0.1%`) | 594 (`13.3%`) | 1,547 (`34.5%`) | 22 | 3 | 160 | **0** |
| `musl` | **18,171** (`29.8%`) | 2,136 (`11.8%`) | **9,332** (`51.4%`) | **3,616** (`19.9%`) | 524 (`2.9%`) | 2,285 (`12.6%`) | 5 | 0 | 270 | **0** |
| `raddbg` | **7,696** (`29.1%`) | **3,463** (`45.0%`) | 1,765 (`22.9%`) | 163 (`2.1%`) | 152 (`2.0%`) | 1,451 (`18.9%`) | 254 | 175 | 237 | **0** |

- **`wf_pp_eval_if_cold` escape reasons (`wf_try_eval_if_flat` rejections; `0` unclassified across all 7 corpora):**

| Corpus | `if_flat_calls` | Flat Coverage (`%`) | Escapes to `eval_if_cold` | `__has_*` builtin | Bitwise/Arith (`&\|^~<<>>*/%?:`) | `char_lit` | `u_or_wide_int` | `func_macro` | `macro_val_fail` | `splice` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1,618 | **97.4%** | 42 (`0.052 M`) | 18 | 20 | 1 | 0 | 0 | 1 | 2 |
| `shell` | 1,085 | **93.9%** | 66 (`0.030 M`) | 14 | 52 | 0 | 0 | 0 | 0 | 0 |
| `lua` | 4,283 | **97.0%** | 127 (`0.087 M`) | 98 | 28 | 1 | 0 | 0 | 0 | 0 |
| `musl` | 4,625 | **99.5%** | 23 (`0.011 M`) | 0 | 10 | 4 | 7 | 0 | 2 | 0 |
| `raddbg` | 2,253 | **93.9%** | 138 (`0.063 M`) | 99 | 32 | 0 | 3 | 4 | 0 | 0 |

### 2.3 Mixed Directive Bursts, `#define` Streaks, `#5271` Prefetch Bypass, & `warp_directive_line` / `tail_ws` Share

| Metric | `sqlite3` | `lua` (33) | `musl` (1,336) | `raddbg` |
|---|---:|---:|---:|---:|
| Mixed bursts total / len `==1` (`%`) | 5,575 / 3,660 (`65.6%`) | 5,643 / 2,209 (`39.1%`) | 15,234 / 7,870 (`51.7%`) | 8,429 / 4,325 (`51.3%`) |
| Directives in mixed bursts `>=2` / `>=4` (`%` of all dirs) | 9,234 / 6,224 (`48.1%`) | 14,678 / 10,092 (`55.6%`) | **75,723 / 71,859** (`83.9%`) | **34,473 / 28,624** (`73.5%`) |
| Burst breaks by `/*` block comment / `//` line comment | **2,696** / 5 | **3,447** / 2 | 215 / 5 | **3,639** / 1,113 |
| Pure `#define`s in streaks `>=4` (`%` of `#define`, max) | 3,178 (`60.6%`, max 411) | 2,373 (`35.5%`, max 411) | **48,928** (`80.1%`, max 1,416) | **20,244** (`76.6%`, max 411) |
| `#5271` prefetch triggers executed vs **bypassed (`batch_ident_persist`)** | 507 / **0** | 174 / **247** (`58.7%`) | 648 / **4,160** (**`86.5%` bypassed!**) | 3,255 / **0** |
| `#ifndef X` + `#define X` (total / header-guard top / 3-line `#endif`) | 215 / 123 / 95 | 306 / 185 / 122 | 312 / 173 / 64 | 996 / 524 / 233 |
| `wf_warp_directive_line` calls (from `def_gt64` / `slow_ev` / `extra_64B`) | 3,829 (858 / 2,083 / 2,750) | 2,910 (316 / 468 / 1,822) | 4,705 (707 / 130 / 1,883) | **11,095** (**8,138** / **8,362** / **15,730**) |
| `wf_pp_tail_is_ws_or_comment` calls (`def_gt64` / `def_full_emp` / `bcmt_true` / `false`) | 2,172 (581 / 1,319 / 656 / 1,390) | 3,777 (11 / 3,124 / 15 / 3,167) | **17,898** (2 / **16,033** / 5 / **16,166**) | **9,668** (**5,105** / 3,925 / **5,323** / 4,146) |

### 2.4 `#include` Sub-Phase Cycle Split on `musl` & `lua` (`cycles:u` / `IBS0`)

| `#include` Sub-Phase | `musl` (`13,939` calls: `2,560` LEX + `11,379` PP cont) | `lua` (`5,785` calls: `1,670` LEX + `4,115` PP cont) |
|---|---:|---:|
| **1. Name parse/copy/hash + path/VFS/cache lookup** *(impl_cold L12348–12554 + `open_or_vfs` + `vfs_ht`)* | **2.313 M** (`39.3%`) / `2.020 M` IBS0 *(parse/copy = `1.309 M`)* | **0.912 M** (`51.5%`) / `0.763 M` IBS0 *(parse/copy = `0.640 M`)* |
| **2. Guard check & guard detection/noting** *(`hdr_guard_note` + `detect_guard` + VFS guard check)* | 0.271 M (`4.6%`) / `0.155 M` IBS0 | 0.059 M (`3.3%`) / `0.174 M` IBS0 |
| **3. Replay & cond-hdr match** *(`wf_cond_hdr_try_cold` `2.099 M` + `wf_hdr_try_match_cold` `0.703 M`)* | **2.937 M** (`49.9%`) / `1.874 M` IBS0 | **0.505 M** (`28.5%`) / `0.424 M` IBS0 |
| **4. Stack push/pop & `hdr_rec` bookkeeping** *(`push_cached`/`push_fd`/`pop`/`hdr_rec_*`)* | 0.368 M (`6.2%`) / `0.681 M` IBS0 | 0.295 M (`16.6%`) / `0.395 M` IBS0 |
| **Full `#include` Tree Total** *(V3.5-A 4-sym subset: `2.212 M` `musl`, `0.941 M` `lua`)* | **5.888 M** (`422.4 cyc/call`) / `4.731 M` IBS0 | **1.772 M** (`306.2 cyc/call`) / `1.756 M` IBS0 |

---

## Part 3: Strict Bottom-Up Removable Ceiling Table & `.text.wf_hot_fe` Budget

- **Section Byte Budgets (`wf_cc_stock.o`, `readelf -SW` in [wf_cc_sections.txt](wf_cc_sections.txt)):**
  - `.text.wf_hot_fe`: **`19,034 B`** (`18.59 KiB` / `32 KiB` L1I, `13,734 B` headroom) — **ZERO directive functions live here**, and ALL proposed mechanisms keep `.text.wf_hot_fe` delta strictly **`0 B`**.
  - `.text.wf_warm_fe`: **`228,691 B`** (`223.33 KiB`) — holds all directive handlers (`wf_handle_directive` `6,326 B`, `wf_pp_define_full_cold` `6,205 B`, `wf_try_eval_if_flat` `5,955 B`, `wf_pp_handle_include_impl_cold` `5,939 B`, `wf_cond_hdr_try_cold` `3,663 B`, `wf_register_define` `2,126 B`, `wf_warp_directive_line` `1,502 B`).
- **Zen 5 mispredict price:** `25.6 cyc/bmiss` bare. Every row below lists **strictly removable** work (NEVER raw symbol totals) with **zero overlap** between mechanisms (full TSV in [summary_part3_ceilings.tsv](summary_part3_ceilings.tsv)):

| Mechanism | Owner Stage | Bottom-Up Removable `(insns, bmiss × 25.6c, L1D/L1I)` | `sqlite3` (M cyc) | `raddbg` (M cyc) | `musl` (M cyc) | `lua` (M cyc) | `.text.wf_hot_fe` | Verdict |
|---|---|---|---:|---:|---:|---:|---:|---|
| **M1:** `wf_handle_directive` branchless `#`-ws (`L3469`) + dispatch/cont (`L3486`/`L3905`) + `def_streak` (`L3548`) | `WF_STG_LEX` | `0.15–0.50 M` insns; `6.5–15 K` bmiss (`0.17–0.38 M`); shrinks `6.3 KB` func | `0.16–0.24` | `0.38–0.55` | `0.40–0.60` | `0.25–0.38` | `0 B` | Bundle w/ M2 |
| **M2:** SIMD `wf_pp_tail_is_ws_or_comment` `/* */` (`L2459`) + shared `wf_warp_directive_line` tail | `WF_STG_LEX` | `1.6 M` insns (`raddbg`); `4.5 K` bmiss (`0.12 M`); eliminates double `/* */` scan | `0.13–0.20` | **`0.70–0.95`** | `0.02–0.05` | `0.02–0.04` | `0 B` | **GO (`raddbg`)** |
| **M3a:** `#define` dead `tail_ws` (`L9160`) deletion + 1-tok ident / `U`-int fast path + SIMD install | `WF_STG_LEX` | `1.06 M` insns (`musl`); `10 K` bmiss (`0.26 M`); deletes `16,033` dead `tail_ws` calls | `0.08–0.14` | `0.25–0.38` | **`0.65–0.85`** | `0.18–0.28` | `0 B` | **GO (`musl`)** |
| **M3b:** Fused 8-wide batched `#define` streak (`>=4` runs, replacing `wf_prefetch_define_burst_leaf`) | `WF_STG_LEX` | `0.88 M` call/loop insns + deletes prefetch pass (`0.62 M` `raddbg` / `0.22 M` `musl`) + L1D overlap | `0.10–0.18` | **`0.55–0.85`** | **`0.80–1.25`** | `0.05–0.10` | `0 B` | **GO (`musl`+`raddbg`)** |
| **M4a:** SIMD `#include` name copy (`L12375`) + cached `(vidx, nhash, is_angled)` in `WfHdrIncPoint` | `WF_STG_LEX` (`18.4%`) + `WF_STG_PP` cont (`81.6%`) | `3.4 M` insns (`musl`); `12 K` bmiss (`0.31 M`); `45 K` L1D misses | `0.02–0.04` | `0.08–0.12` | **`1.10–1.45`** *(0.20–0.27 LEX)* | **`0.50–0.68`** *(0.14–0.20 LEX)* | `0 B` | **GO (`musl`+`lua`)** |
| **M4b:** Fix Clang `vpgatherqq` (`L11436`) + branchless `(neg_word, neg_bit)` in `wf_cond_hdr_try_cold` | `WF_STG_LEX` (`18.4%`) + `WF_STG_PP` cont (`81.6%`) | `15–18 K` bmiss (`0.38–0.46 M`) + eliminates microcoded `vpgatherqq` | `0.00` | `0.00` | **`0.75–1.15`** *(0.14–0.21 LEX)* | `0.03–0.05` | `0 B` | **GO (`musl`)** |
| **M5:** `#if` (`wf_if_skip_operand` / `L2929`) + `#ifdef` (`wf_is_macro_defined_src`) | `WF_STG_LEX` | `0.2–0.5 M` insns; `2–4 K` bmiss (`wf_try_eval_if_flat` already `93.9–99.5%`) | `0.09–0.18` | `0.15–0.28` | `0.20–0.35` | `0.23–0.40` | `0 B` | **NO-GO** |
| **NON-OVERLAPPING SUM (Strict `WF_STG_LEX`-Only)** | `WF_STG_LEX` only | M1+M2+M3a+M3b+M5 + `18.4%` M4a/b | `0.58–0.98` | `2.11–3.13` | `2.41–3.58` | `0.90–1.45` | `0 B` | **Borderline** |
| **NON-OVERLAPPING SUM (Full Directive Handler)** | `WF_STG_LEX` + `#include` cont | M1+M2+M3a+M3b+M4a+M4b+M5 (`0%` overlap w/ `#5489` PP macro exp) | **`0.58–0.98`** (FAIL) | **`2.11–3.13`** (Borderline) | **`3.92–5.70`** (**PASS**) | **`1.26–1.93`** | **`0 B`** | **NARROW GO (M2+M3+M4)** |

---

## Receipt Index

- `provenance.txt` — host, kernel, CPU, governor, Clang `23.1.4`, `perf`, `.text` 4/4 section byte-identity SHA-256s, completion hygiene
- `summary_hygiene.tsv` — `exclusive.sh` settle telemetry, `100.00%` PMC running share, `49/49` zero-throttle proof
- `summary_part1_directives.tsv` — all 7 corpora × 58 directive symbols (`cycles:u`, `IBS0`, `insns`, `IPC`, `bmiss`, `L1D`, `L1I`, bytes)
- `summary_part1_lbr_directives.tsv` & `summary_part1_pc_exact.txt` — zero-skid Zen 5 LBR buckets and PC-exact IBS0/`cycles:u` decompositions
- `summary_part2_taxonomy.tsv` & `summary_part2_per_directive.tsv` — 176 passive probe counters + cycles/directive across all 7 corpora
- `summary_part3_ceilings.tsv` — strict bottom-up removable ceiling table & GO/NO-GO scoring
- `directive_symbol_sizes.txt` & `wf_cc_sections.txt` — `.text.wf_hot_fe` / `.text.wf_warm_fe` byte budgets and per-symbol sizes
- `ref_objects.sha256` & `parity_1374_log.txt` — `1,374/1,374` object parity verification
- `raw/part1/` & `raw/part2/` — raw `perf stat` JSONs, `perf report` outputs, LBR TSVs, throttle receipts, passive probe TSVs
- `patches/` & `scripts/` — `probe_dir_5490.h`, `apply_probe_5490.py`, capture and analysis scripts
- `SHA256SUMS` — SHA-256 manifest of every file in this record

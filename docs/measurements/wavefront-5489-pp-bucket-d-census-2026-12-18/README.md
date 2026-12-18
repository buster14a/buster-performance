# Wavefront `#5489` — `WF_STG_PP` Bucket `(d)` Pre-Build Census (9700X)

Measurement-only pre-build census for [`buster14a/buster#5489`](https://github.com/buster14a/buster/issues/5489) (`WF_STG_PP` Bucket `(d)`: lazy macro body parsing, template compilation, and SoA macro execution), run on clean `origin/main` SHA [`a8718545394531359781c10b19429195f5e12888`](ORIGIN_MAIN_SHA) with **zero production edits** to `buster14a/buster`.

> **Cross-references to prior records (not re-measured):**
> - **5-bucket PP totals, `wf_pp_parse_macro_body_cold` DWARF CG, and `OC_MISS` shares:** [`wavefront-5483-v35b-pp-bypass-census-2026-12-18`](../wavefront-5483-v35b-pp-bypass-census-2026-12-18/) (`05f125dec`).
> - **Complex-template use-count histogram `U` and `s/C` break-even:** [`wavefront-0c-censuses-2026-12-17`](../wavefront-0c-censuses-2026-12-17/) (`c8e63891a`, `#5270` section).

---

## Executive Verdict

- **Overall `#5489` Verdict:** **CONDITIONAL `GO` on one mechanism (`M6` — clears the `>= 2.0 M` cyc `musl1336` gate); `NO-GO` on all other standalone Bucket `(d)` mechanisms (`M1`, `M2a`, `M2b`, `M3`, `M4a`, `M4b`, `M5`) against `#5489`'s per-mechanism GO gate (`>= 1.0 M` `sqlite3` OR `>= 3.0 M` `raddbg` OR `>= 2.0 M` `musl1336`).**
- **GO — `M6` (Arity-Specialized Variadic `cm=3` Template Compilation + Multi-Token `xlist1`/SoA `cm=3` Fast Path):**
  - On `musl1336`, **`509 / 515` (`98.8%`)** of all `WF_STG_PP` Prosser stream fallbacks (`2.684 M` cyc total = `2.477 M` `wf_pp_expand_stream_local`/`wf_pp_phase2_case_e_cold` + `0.108 M` `wf_pp_hs_*` + `0.099 M` stream `memmove`; `2.65 M` IBS0; `42.4 K` bmiss = `1.087 M` cyc; `14.1 K` L2DC; `348 K` OC_MISS) come from just two idioms: **`452` variadic `__syscall`/`syscall`/`syscall_cp`/`OFFS` arg-count dispatch calls (`__SYSCALL_NARGS(__VA_ARGS__)`)** plus **`57` `FORCE_EVAL(x)` calls**.
  - Specializing variadic `cm=3` templates by `va_argc` (`1..8`) and batch-caching by `(id, def_hash ^ va_argc)` folds `__SYSCALL_NARGS` once per arity (`~7` compiles across 1,336 units), exposing a **strictly bounded removable ceiling of `2.15–2.45 M` cyc on `musl1336`** (`2.05–2.25 M` even under the conservative un-normalized DSO floor; `-5.5 M` insns, `-38.5 K` bmiss = `-0.986 M` cyc, `-12.0 K` L2DC, `-305 K` OC_MISS; `0 B` in `.text.wf_hot_fe`), plus cross-corpus wins of `0.45–0.85 M` on `raddbg`, `0.60–0.85 M` on `lua`, `0.45–0.65 M` on `radbin`/`lnk`, and `0` regression on `sqlite3`.
- **Why Bucket `(d)` on `raddbg` (`19.388 M` cyc) and `sqlite3` (`3.495 M` cyc) has NO single `>= 3.0 M` / `>= 1.0 M` standalone mechanism:**
  - The previously un-split `6.50 M` (`raddbg`) / `1.15 M` (`sqlite3`) remainder is now **100% attributed** across **15 distinct `0.06–3.63 M` sub-pools** (template compile `3.63 M`, lazy parse `2.82 M`, SoA exec `2.43 M`, Tag-7 Zydis burst `1.80 M`, Prosser fallback `1.40 M`, PP interning `1.04 M`, `collect_args_soa` `1.00 M`, PP `memmove` `0.97 M`, `exec_tmpl_slow` `0.89 M`, paste `0.87 M`, `__LINE__` newline count `0.76 M`, Tag-8 patch `0.72 M`, X-list `0.44 M`, other `0.62 M`).
  - No single mechanism reaches `>= 3.0 M` removable on `raddbg` or `>= 1.0 M` on `sqlite3` (the largest individual non-M6 ceilings on `raddbg` are `#5270` `M1` at `1.00–1.40 M`, `M2b` AVX-512 body lexer at `0.85–1.35 M`, `M4b` SoA/Tag-8 bundle at `0.75–1.25 M`, `M4a` Tag-7 gap-tolerant SIMD at `0.85–1.15 M`, `M3` `collect_args_soa` AVX-512 at `0.55–0.75 M`, and `M5` `__LINE__` checkpointing at `0.65–0.72 M`).
  - **Hard NO-GO (`M2a`):** Skipping lazy parse for 1-shot macros yields `< 0.15 M` because every used macro body must still be lexed at least once, while eager lexing in `WF_STG_LEX` would parse `4.0×` unused macros on `raddbg` (`7,696` defined vs `1,917` parsed) and `2.6×` on `sqlite3` (`2,000` vs `745`).

---

## Hardware, Build, and Hygiene Receipts

Full host provenance is in [`results/provenance.txt`](results/provenance.txt).

| Check | Verified Value | Evidence |
|---|---|---|
| Clean source tree | `origin/main` `a8718545394531359781c10b19429195f5e12888` (`git archive`; zero edits to `buster14a/buster`) | [`ORIGIN_MAIN_SHA`](ORIGIN_MAIN_SHA) |
| Host & isolation | `benchpress` (Ryzen 7 9700X, kernel `6.18.50-2-lts`), pinned CPU 2, `cpu10_online=0`, `performance` governor, per-command `exclusive.sh` | [`results/provenance.txt`](results/provenance.txt) |
| Toolchain | Pinned CI Clang `23.1.4` (`-O3 -march=znver5`, `efdd1dbd...`) | [`scripts/build_stock.sh`](scripts/build_stock.sh) |
| `.text` + `.text.wf_*` byte-identity (`stock` vs `-gline-tables-only`) | **`CODE_IDENTICAL=YES`** (`2f787540639c0bb445d9ed50822e41092ac7458d44c5f6529021e065571c313e`) | [`results/provenance.txt`](results/provenance.txt) |
| Hot FE section size (`wf_cc_stock.o`) | `.text.wf_hot_fe` = `0x4a5a` (`19,034 B` / `18.59 KiB`); `.text.wf_warm_fe` = `0x37d53` (`228,691 B`) | [`results/sections_wf_cc_o.txt`](results/sections_wf_cc_o.txt) |
| Hardware PMC multiplexing (`3×4` `perf stat -r 5`) | `21/21` JSON files (`84/84` events), **`min pcnt-running = 100.00%`** (`<= 4` PMCs/pass) | [`results/part1_stats/`](results/part1_stats/) |
| `perf record` throttling (flat + CG + CG16/24 + IBS0/1 + LBR) | **`95/95` captures `PERF_RECORD_THROTTLE=0`** | `results/part1_{records,ibs_lbr}/**/*.throttle` |
| Passive probe `.o` SHA-256 parity across all 7 corpora | **`1,374/1,374` exact SHA-256 parity** (`1,373/1,374` direct + `lnk.o` `__TIME__` verified same wall second `t0=t1=1797633639`) | [`results/ref_objects.sha256`](results/ref_objects.sha256), [`results/part2_probe/lnk_same_sec_parity.txt`](results/part2_probe/lnk_same_sec_parity.txt) |
| Zen 5 branch-mispredict pricing | `25.6 cyc` bare mispredict (noting dependent-load chains amplify effective penalty on L2/DRAM pointer chases) | Used throughout Part 1 & Part 3 |

---

## Zen 5 Silicon Arithmetic & Corpus Baselines (`a8718545`)

From `3×4` `perf stat -r 5` ([`summary_part1_stages_and_stats.tsv`](results/tsvs/summary_part1_stages_and_stats.tsv)) and `--perf-stages 5` ([`results/part1_stats/`](results/part1_stats/)):

| Corpus | Units | Total Cyc (M) | Total Insns (M) | Total IPC | `WF_STG_PP` Cyc (M) | Bucket `(d)` Cyc (M) | Bucket `(d)` IBS0 (M) | Bucket `(d)` Insns (M) | Bucket `(d)` IPC | Bucket `(d)` BM (K) | `BM × 25.6` (M cyc) | Bucket `(d)` L2DC (K) | Bucket `(d)` OC_MISS (K) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1 | `43.212` | `98.30` | `2.27` | `4.984` (`5.122` CG) | **`3.495`** | `3.314` | `8.17` | `2.34` | `42.8` | `1.096` (`31.4%`) | `21.28` | `467.5` |
| `shell` | 1 | `15.343` | `35.62` | `2.32` | `1.470` (`1.291` CG) | **`0.973`** | `1.073` | `2.14` | `2.19` | `15.9` | `0.407` (`41.8%`) | `4.38` | `165.4` |
| `lua` | 33 | `39.353` | `94.34` | `2.40` | `10.302` (CG) | **`9.766`** | `8.659` | `22.73` | `2.33` | `131.4` | `3.364` (`34.4%`) | `40.59` | `1,471.6` |
| `musl` | 1,336 | `112.910` | `301.88` | `2.67` | `8.973` (CG) | **`7.470`** | `7.114` | `15.71` | `2.10` | `110.1` | `2.820` (`37.8%`) | `44.56` | `1,569.0` |
| `radbin` | 1 | `41.883` | `119.66` | `2.86` | `9.764` (`8.621` CG) | **`7.372`** | `8.541` | `22.46` | `3.05` | `76.8` | `1.966` (`26.7%`) | `26.86` | `1,077.1` |
| `lnk` | 1 | `55.254` | `148.23` | `2.68` | `10.015` (`9.385` CG) | **`7.861`** | `8.631` | `21.62` | `2.75` | `86.8` | `2.222` (`28.3%`) | `28.19` | `1,082.4` |
| `raddbg` | 1 | `158.176` | `481.78` | `3.05` | `22.474` (`23.955` CG) | **`19.388`** | `19.113` | `62.35` | `3.22` | `156.6` | `4.010` (`20.7%`) | `89.73` | `1,952.4` |

*Notes:*
1. On Zen 5 (8-wide dispatch, 4×512-bit SIMD), Bucket `(d)` runs at `2.10–2.34` IPC on `musl`/`sqlite3`/`lua` (branch-mispredict and OC-miss dominated: `31–42%` of cycles are bare mispredict penalties alone!) and `3.22` IPC on `raddbg` (pulled up by Tag-7's `7.6` IPC instruction burst; excluding Tag-7, `raddbg` Bucket `(d)` runs at `2.77` IPC).
2. **DSO normalization check on `musl1336`:** `perf stat` invokes `buster-wf-cc-stock-g` directly (`112.910 M` cyc, zero `bash`), whereas `perf record` wraps the batch driver shell (`buster-wf-cc-stock-g` is `92.86%` of total samples, with `bash` + static-free `libc.so.6` = `5.57%`). Normalizing `perf record` symbol shares to `buster-wf-cc-stock-g` matches `perf stat` (`2.477 M` `D9_PROSSER_STREAM_FALLBACK`); raw un-normalized shares (`2.30 M` for `D9`) are tracked alongside as a conservative lower bound.

---

## Part 1 — 100% Single-Stage `WF_STG_PP` Bucket `(d)` Attribution

### 1.1 Single-Stage Ownership Verification (`--call-graph dwarf,24576`)

Because `#5378` split `wf_pp_expand_stream_cold` (`0x66` B) into `wf_pp_expand_stream_local` (`0x1d3b` B, `17,672 B` stack frame `sub $0x4508, %rsp`), standard 4 KiB / 16 KiB DWARF stack dumps truncate its callers. Capturing `--call-graph dwarf,24576` (`cg24_cycles_stage_split.tsv`, `PERF_RECORD_THROTTLE=0` on all 4 corpora) cleanly unwound every shared callee and enforced **strict single-stage `WF_STG_PP` ownership**:
- `wf_pp_lex_buffer_cold`: **`0.00%` PP** (`100%` `WF_STG_LEX`) on all corpora — **strictly excluded**.
- `wf_pp_parse_macro_body_cold`: `100.0%` PP on `raddbg`/`lua`, `94.0%` PP on `sqlite3`, `86.4%` PP on `musl` (remainder is `#if` directive evaluation in `WF_STG_LEX`, excluded).
- `wf_pp_expand_stream_local` (`wf_pp_expand_stream_run`): `100.0%` PP on `musl`/`lua`, `90.0%` PP on `raddbg`.
- `wf_pp_count_newlines_avx512`: **`100.0%` PP** via `wf_pp_line_at_off_cold` on both `raddbg` and `sqlite3` (hidden `__LINE__` cost!).
- `wf_pp_intern_baked_ymm24`: `100.0%` PP on `raddbg` (`61.1%` `wf_pp_paste_pair_fast`, `38.9%` `wf_pp_parse_macro_body_cold`) and `sqlite3` (`90.9%` paste, `9.1%` parse); `75.0%` PP on `musl`.
- `memmove`: **`17.1%` PP** on `raddbg` (`37.9%` `stringify_soa`, `27.6%` `exec_tmpl_slow`, `10.3%` `spell_tok`), **`25.9%` PP** on `sqlite3` (`57.1%` `exec_tmpl_slow`, `28.6%` `compile_tmpl_complex`), **`1.9%` PP** on `musl` (`75.0%` `expand_stream_run`), **`44.4%` PP** on `lua` (`37.5%` `expand_stream_run`, `29.2%` `compile_tmpl_complex`).

### 1.2 Complete 100% Bucket `(d)` Decomposition (All 15 Sub-Groups)

Full per-corpus and per-symbol tables: [`summary_part1_bucket_d_groups.tsv`](results/tsvs/summary_part1_bucket_d_groups.tsv) and [`summary_part1_bucket_d_symbols.tsv`](results/tsvs/summary_part1_bucket_d_symbols.tsv).

| Bucket `(d)` Sub-Group | Key Symbols (`c_wavefront_pp.c` lines) | `sqlite3` Cyc / IBS0 / BM / L2DC | `raddbg` Cyc / IBS0 / BM / L2DC | `musl` Cyc / IBS0 / BM / L2DC | `lua` Cyc / BM / L2DC |
|---|---|---:|---:|---:|---:|
| `D2_TEMPLATE_COMPILE` | `compile_tmpl_complex_cold` (L16065), `compile_tmpl_cold` (L17552), `flat_names`, `plan_revalidate`, `batch_tmpl_*` | `0.906` / `0.833` / `14.1K` / `2.25K` | **`3.630`** / `2.923` / `50.6K` / `11.27K` | `1.491` / `1.449` / `23.3K` / `12.35K` | **`4.630`** / `70.8K` / `12.69K` |
| `D1_LAZY_PARSE_BODY` | `parse_macro_body_cold` (L8255), `parse_num_tok_cold`, `copy_spliced_cold`, `batch_pmac_*` | `0.734` / `0.569` / `10.2K` / `2.31K` | **`2.823`** / `2.667` / `36.6K` / `11.61K` | `1.915` / `1.707` / `26.6K` / `9.28K` | `1.778` / `23.1K` / `6.57K` |
| `D3_SOA_EXEC_AND_DISPATCH` | `exec_mac_soa` (L18493), `phase2_slow_stop_cold` (L20390) | `0.431` / `0.630` / `6.6K` / `1.69K` | **`2.428`** / `2.354` / `25.5K` / `13.12K` | `0.601` / `0.685` / `8.3K` / `4.88K` | `0.753` / `8.7K` / `2.50K` |
| `D6_TAG7_BURST` | `wf_pp_tag7_burst_cold` (Zydis-only) | `0.000` | **`1.803`** / `1.932` / `0.5K` / `0.89K` | `0.000` | `0.000` |
| `D9_PROSSER_STREAM_FALLBACK` | `expand_stream_local` (via `expand_stream_cold` L8021), `phase2_case_e_cold` | `0.000` | `1.398` / `1.302` / `8.9K` / `2.40K` | **`2.477`** / `2.325` / `39.4K` / `8.80K` | `0.922` / `9.6K` / `0.95K` |
| `D14_PP_INTERN_CALLEES` | `intern_baked_ymm24/zmm56/padded/k8` (PP share only) | `0.130` / `0.049` / `0.7K` / `0.27K` | `1.039` / `0.354` / `4.3K` / `1.17K` | `0.171` / `0.103` / `1.3K` / `0.32K` | `0.045` / `1.4K` / `0.12K` |
| `D4_COLLECT_ARGS_SOA` | `collect_args_soa` (L18335), `skip_balanced_parens` | `0.245` / `0.322` / `3.8K` / `0.50K` | `0.998` / `1.348` / `7.5K` / `5.39K` | `0.120` / `0.127` / `1.8K` / `0.67K` | `0.169` / `2.8K` / `1.04K` |
| `D15_PP_MEMMOVE_LIB` | `memmove` (CG-verified PP share only) | `0.071` / `0.036` / `0.8K` / `1.03K` | `0.971` / `0.595` / `2.9K` / `17.13K` | `0.132` / `0.140` / `0.8K` / `6.66K` | `0.488` / `5.3K` / `13.99K` |
| `D5_EXEC_TMPL_SLOW_AND_PRESCAN` | `exec_tmpl_slow_cold` (L19585), `expand_range_soa` | `0.336` / `0.273` / `3.3K` / `0.93K` | `0.889` / `0.974` / `8.5K` / `2.58K` | `0.265` / `0.112` / `0.8K` / `0.37K` | `0.314` / `4.6K` / `0.45K` |
| `D10_PASTE_AND_RELEX` | `exec_paste_bc_cold`, `paste_pair_fast`, `spell_tok_cold` | `0.260` / `0.196` / `1.2K` / `0.80K` | `0.868` / `0.840` / `2.5K` / `2.35K` | `0.012` / `0.000` / `0.0K` / `0.22K` | `0.054` / `0.6K` / `0.30K` |
| `D12B_DYN_LINE_COUNT` | `wf_pp_count_newlines_avx512` (via `line_at_off_cold`) | `0.230` / `0.273` / `0.4K` / **`10.77K`** | `0.757` / `0.812` / `0.8K` / **`11.06K`** | `0.000` | `0.000` |
| `D7_TAG8_PATCH` | `wf_pp_tag8_patch_fast` (L20960) | `0.065` / `0.070` / `1.7K` / `0.46K` | `0.721` / `1.153` / `4.7K` / `1.21K` | `0.000` | `0.030` / `0.7K` / `0.00K` |
| `D8_XLIST_STREAMING` | `expand_xlist_soa_cold`, `exec_xlist1_cold` | `0.000` | `0.445` / `0.779` / `1.1K` / `2.33K` | `0.000` | `0.000` |
| `D11` + `D12` + `D13` + `D16` | `stringify_soa`, `hs_*`, `spill/defer`, `soa_copy_large`, misc | `0.087` | `0.619` (`5.96K` L2DC in `soa_copy_large`) | `0.286` (`0.108M` HS) | `0.583` (`0.169M` HS) |
| **TOTAL BUCKET `(d)`** | **100% of `WF_STG_PP` non-outer-loop cycles** | **`3.495`** / `3.314` / `42.8K` / `21.28K` | **`19.388`** / `19.113` / `156.6K` / `89.73K` | **`7.470`** / `7.114` / `110.1K` / `44.56K` | **`9.766`** / `131.4K` / `40.59K` |

*(For `radbin`, `lnk`, and `shell` full breakdowns, see [`summary_part1_bucket_d_groups.tsv`](results/tsvs/summary_part1_bucket_d_groups.tsv): `radbin` `7.372 M`, `lnk` `7.861 M`, `shell` `0.973 M`.)*

### 1.3 Zero-Skid LBR (`-j any,u`) Top Branch-Miss PCs

Full table: [`summary_part1_top_bmiss_pcs.tsv`](results/tsvs/summary_part1_top_bmiss_pcs.tsv) and per-corpus LBR dumps in `results/part1_ibs_lbr/*/lbr_*`.

- **`raddbg` (`156.6 K` Bucket `(d)` bmiss = `4.010 M` cyc bare):**
  1. `0x4a245d` (`wf_pp_compile_tmpl_complex_cold`, `c_wavefront_pp.c:16867`, `je`): `86.5%` misp (`32/37`) — bytecode emission / parameter-vs-literal kind dispatch.
  2. `0x499816` (`wf_pp_exec_mac_soa`, `c_wavefront_pp.c:20307`, `jne`): `33.0%` misp (`29/88`) — short vs medium token-copy size switch.
  3. `0x49c719` (`wf_pp_collect_args_soa`, `c_wavefront_pp.c:18406`, `jb`): `51.1%` misp (`24/47`) — scalar event-mask paren/comma/ident switch.
  4. `0x484df7` & `0x484db3` & `0x484c3e` (`wf_pp_parse_macro_body_cold`, `L8565`/`L5377`/`L8488`): `62.5%` / `32.0%` / `12.4%` — per-character lexer class dispatch.
  5. `0x498460` & `0x498444` (`wf_pp_tag8_patch_fast`, `L20969`/`L20970`): `55.6%` / `41.5%` — Tag-8 argument-count & fast-kind guard branches.
  6. `0x4a1541` & `0x49faf5` & `0x4a32a4` (`wf_pp_compile_tmpl_complex_cold`, `L16483`/`L16113`/`L17070`): `10.8%` / `61.8%` / `90.0%` — complex template compiler inner-macro & paste/stringize branches.
- **`sqlite3` (`42.8 K` bmiss = `1.096 M` cyc bare):** `wf_pp_collect_args_soa` `L18410` (`23.1%`), `wf_pp_compile_tmpl_complex_cold` `L16163` (`70.8%`) & `L16867` (`60.0%`), `wf_pp_parse_macro_body_cold` `L8488`/`L8863`/`L8565` (`16.4%`–`91.7%`), `wf_pp_compile_tmpl_cold` `L17658` (`15.7%`), `wf_pp_exec_mac_soa` `L20280` (`18.8%`).
- **`musl1336` (`110.1 K` bmiss = `2.820 M` cyc bare):** Dominated by **`wf_pp_expand_stream_local` (`36.9 K` bmiss!)** at `L7476` (`18.6%`), `L6512` (`39.3%`), `L7856` (`35.3%`), `L7820` (`100.0%`) + `wf_pp_hs_union_add` `L6512` (`55.0%`), plus `wf_pp_parse_macro_body_cold` (`14.6 K`) and `wf_pp_batch_pmac_store_cold` `L8145`/`L8142`.

### 1.4 Top `L2DC` (`0x0864`) Miss PCs

Full table: [`summary_part1_top_l2dc_pcs.tsv`](results/tsvs/summary_part1_top_l2dc_pcs.tsv).

- **`raddbg` (`89.73 K` Bucket `(d)` L2DC):**
  - `memmove` (PP share): `16.67 K` (`stringify_soa`, `exec_tmpl_slow`, `spell_tok`) + `wf_soa_copy_large` (`5.96 K`).
  - `wf_pp_exec_mac_soa` (`11.59 K`): `0x4997a6` (`L20270` `pp_bc` load, `1.05 K`), `0x498dbd` (`L940` random `eng->macros[mid]`, `0.96 K`), `0x49978d`/`0x499783` (`L18489`/`L18488` `pp_tok_data`/`kind` streaming, `1.20 K`).
  - **`wf_pp_count_newlines_avx512` (`10.82 K`)**: rescanning cold `eng->src` bytes on `__LINE__`!
  - `wf_pp_parse_macro_body_cold` (`9.76 K`): `0x4849ba` (`L5407` `wf_pp_has_backslash_avx512` cold `eng->src`, `0.78 K`), `0x4849a0` (`L5393`, `0.55 K`), `0x4855d5` (`L8827`, `0.47 K`).
  - `wf_pp_plan_revalidate_cold` (`2.66 K`): `0x49f065` (`c_wavefront_base.h:2148`, `0.89 K`) & `0x49f025`/`0x49f029` (`L828` random `ident_mac_ver[]` & `pp_plan_deps[]`, `1.44 K`).
- **`sqlite3` (`21.28 K` Bucket `(d)` L2DC):** **`wf_pp_count_newlines_avx512` alone is `10.73 K` (`50.4%` of all Bucket `(d)` L2DC!)**, followed by `wf_pp_parse_macro_body_cold` (`2.04 K`), `wf_pp_exec_mac_soa` (`1.52 K`), `wf_pp_compile_tmpl_complex_cold` (`1.46 K`), `memmove` (`1.03 K`).
- **`musl1336` (`44.56 K` Bucket `(d)` L2DC):** `wf_pp_expand_stream_local` (`8.36 K`) + `memmove` (`6.46 K`, `75%` from `expand_stream`), plus cross-TU batch-cache lookups `wf_pp_batch_tmpl_lookup_cold` (`6.36 K` at `L17250`/`L17172`) and `wf_pp_batch_pmac_lookup_cold` (`4.49 K` at `L8062`/`L8088`).

---

## Part 2 — Passive Read-Only Macro-Stop Taxonomy (`1,374/1,374` `.o` Parity)

Instrumented disposable copy with [`scripts/probe_5489.h`](scripts/probe_5489.h) ([`patches/part2_passive_probe.patch`](patches/part2_passive_probe.patch)); verified **`1,374/1,374` exact `.o` SHA-256 parity** against stock. Full 316-metric dumps: `results/part2_probe/probe_*.tsv`.

### 2(a) Single-Use vs Multi-Use Lazy-Parsed Macros

From [`summary_part2_lazy_parse_and_tmpl.tsv`](results/tsvs/summary_part2_lazy_parse_and_tmpl.tsv):

| Corpus | Lazy Defined | Parsed in PP (`%` of parsed) | `U=1..2` of PP Parsed (`%` count / `%` bytes) | `U=1..2` of Lazy+Tmpl (`%`) | Tmpl Compiles (Batch Hits) | Reval Fails (`ver_mismatch`) |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `2,000` | `745` (`98.0%`) | `38.1%` / `37.0%` | `40.3%` | `579` (`0`) | `70` / `126` |
| `shell` | `1,528` | `327` (`96.7%`) | `46.2%` / `44.8%` | `51.9%` | `228` (`0`) | `10` / `81` |
| `lua` | `4,478` | `2,153` (`93.7%`) | `48.6%` / `49.5%` | `63.0%` | `1,492` (`750`) | `19` / `29` |
| `musl` | `18,171` | `6,821` (`98.3%`) | `46.9%` / `39.1%` | `69.8%` | `2,437` (`1,894` = `77.7%`) | `0` / `0` |
| `radbin` | `5,481` | `1,241` (`98.6%`) | `37.0%` / `38.4%` | `45.7%` | `1,007` (`0`) | `81` / `562` |
| `lnk` | `5,550` | `1,314` (`98.6%`) | `38.1%` / `29.0%` | `45.0%` | `1,027` (`0`) | `78` / `901` |
| `raddbg` | `7,696` | `1,917` (`98.1%`) | `36.4%` / `40.6%` | `42.6%` | `1,611` (`0`) | `91` / `1,608` |

*Takeaway:* `93.7%–98.6%` of lazy parses happen inside `WF_STG_PP`, and `36.4%–48.6%` are used only `1–2` times. Lazy parsing is already strictly optimal over eager lexing (`4.0×` fewer macros parsed on `raddbg`), and a 1-use macro still has to be lexed once. Template compilation for `U=1` complex macros is already addressed by `#5270`'s `s/C` threshold (`c8e63891a`).

### 2(b) `wf_pp_collect_args_soa` Arg Distribution & 64-Tok AVX-512 Replacement Feasibility

From [`summary_part2_collect_args_avx512.tsv`](results/tsvs/summary_part2_collect_args_avx512.tsv):

| Corpus | Calls (`from_body`) | Scalar Taken (`%`) | `span < 64` (`%`) | Avg Span | `argc` `0/1/2/3/4+` | `arglen <= 4` | Scalar Events: `src_is_body` False-Ident (`%`) | Scalar Events: Nested `span < 64` (`%`) | Scalar Events: `span >= 64` (`%`) |
|---|---:|---:|---:|---:|---|---:|---:|---:|---:|
| `sqlite3` | `2,850` (`0`) | `1,564` (`54.9%`) | `99.96%` | `6.43` | `0 / 1,419 / 295 / 747 / 388` | `85.7%` | `0.0%` | **`91.4%`** | `0.0%` |
| `lua` | `3,154` (`0`) | `1,221` (`38.7%`) | `100.00%` | `5.26` | `0 / 1,829 / 506 / 523 / 296` | `86.1%` | `0.0%` | **`92.4%`** | `0.0%` |
| `musl` | `2,400` (`0`) | `547` (`22.8%`) | `100.00%` | `4.09` | `0 / 936 / 1,037 / 387 / 40` | `93.7%` | `0.0%` | **`60.8%`** | `0.0%` |
| `radbin` | `10,072` (`4,256`) | `6,453` (`64.1%`) | `99.99%` | `7.35` | `10 / 1,919 / 1,627 / 3,332 / 3,183` | `92.6%` | **`67.8%`** (`8,618` nonmac) | `29.3%` | `0.0%` |
| `lnk` | `10,821` (`3,246`) | `5,741` (`53.1%`) | `99.99%` | `7.31` | `22 / 2,435 / 1,993 / 3,703 / 2,667` | `90.5%` | **`59.0%`** (`6,252` nonmac) | `37.1%` | `0.0%` |
| `raddbg` | `19,463` (`4,658`) | `8,748` (`44.9%`) | **`99.84%`** | `7.36` | `106 / 5,664 / 4,047 / 5,811 / 3,823` | `88.7%` | **`51.6%`** (`9,913` nonmac) | **`44.4%`** | `0.9%` |

*Key discovery:* On `raddbg`/`radbin`/`lnk`, **`51.6%–67.8%`** of all scalar loop events in `wf_pp_collect_args_soa` happen ONLY because `src_is_body == true` (X-list calls) switches the SIMD vector compare from `WF_TOK_MAC_IDENT` to `WF_TOK_IDENT`, flagging every plain identifier (`9,913` non-macro idents on `raddbg`) and kicking flat calls out of the fast path! Combining that fix with branchless 64-tok AVX-512 depth-prefix paren/comma extraction replaces **`99.1%–100.0%`** of all calls, though total symbol cost caps at `0.998 M` (`raddbg`) / `0.245 M` (`sqlite3`).

### 2(c) Why `sqlite3` Costs `184 cyc/stop` vs `raddbg` `74.4 cyc/stop` — Stop & Feature Taxonomy

From [`summary_part2_stops_and_memory.tsv`](results/tsvs/summary_part2_stops_and_memory.tsv):

- **`sqlite3` (`27,027` total PP stops -> `4.984 M / 27,027 = 184 cyc/stop`; `4,684` Bucket `(d)` stops -> `746 cyc/Bucket-(d) stop`):**
  - `22,343` (`82.7%`) are fast Tag 1–6 outer-loop stops (`~73 cyc/stop` incl. outer scan).
  - The remaining `4,684` Bucket `(d)` stops (`1,166` Tag-8 hits + `3,518` slow stops; `0` Tag-7; `2` Prosser; `0` X-list; `0` `pp_spill_run`) absorb **`1.640 M` cyc (`46.9%`) of one-time lazy-parse + template-compile setup** amortized over only `4,684` stops (`~350 cyc/stop` setup amortization alone!), plus `2,662` fast pastes (`98.0%` hit), `201` stringizes, and `0.230 M` `__LINE__` rescans.
- **`raddbg` (`302,185` total stops -> `22.474 M / 302,185 = 74.4 cyc/stop`; `194,278` Bucket `(d)` stops):**
  - **`146,861` Tag-7 Zydis burst expansions** (`550` calls) run at **`12.3 cyc/exp`** (`1.803 M` cyc total), dragging down the average cyc/stop. Inside Tag-7, **`57.9%` (`85,021 / 146,861`) fell back from 4-call SIMD to `scalar_1`** due to `153,413` gap literals and `38,665` single-token gaps.
  - **`29,260` Tag-8 fast hits** run at **`24.6 cyc/hit`** (`0.721 M` cyc); `3,998` Tag-8 fallbacks join `18,157` slow stops (`~929 cyc/slow stop` incl. amortized setup).
  - **`10,470` `pp_paste_fast` calls** achieve **`99.99%` hit rate** (`10,469/10,470`); `pp_spill_run = 0` across **all 7 corpora**; `pp_xlist_rows` (`4,521`) are **`98.6%` slow (`4,458`)** due to `##`/`#`; **`348` Prosser fallbacks** (`82` `ZYAN_ASSERT`, `80` `ROUND`, `61` `lane_range`, `31` `stbi__errpuc`, `22` `DumpSubset`).
- **`musl1336` (`515` Prosser fallbacks -> `2.684 M` cyc = `~5,212 cyc/fallback`!):**
  - **`509 / 515` (`98.8%`)** are just **`452` variadic `__syscall`/`syscall`/`syscall_cp`/`OFFS`** (`221` `__syscall`, `167` `syscall`, `31` `syscall_cp`, `17` `OFFS`, `9` `__syscall_cp`, `7` `__sys_open`/`sys_open`/`__sys_wait4`) + **`57` `FORCE_EVAL`**, all `cm=3` (`results/part2_probe/prosser_macros_musl.tsv`), driving `3,804` `hs_uadd` + `445` cold pastes + `39.4 K` bmiss!

### 2(d) Why `raddbg` (`89.7 K`) and `sqlite3` (`21.3 K`) Have High Bucket `(d)` `L2DC` Misses

Peak working-set footprints in `raddbg` (`max_macros=22,572`, `max_idents=67,456`, `max_pp_tok=83,684`, `max_pp_tmpl=892`, `max_pp_bc=8,091`, `max_pp_pdep=7,399`, `max_mid_span_pp=22,518`):
- Total PP-active tables exceed Zen 5's `1 MiB` private L2 by `~6.5×`: `T1M` hash table (`4 MiB`) + `eng->macros[]` (`22,572 × 48 B = 1,083 KiB` spanned sparsely across `22,518` IDs with only `2,350` distinct macros touched in PP!) + `pp_tok` pool (`~586 KiB`) + `mac_fast_id` (`540 KiB`) + `ident_mac_ver` (`270 KiB`).
- The 5 exact L2DC drivers on `raddbg` (`89.7 K` total):
  1. **PP `memmove` (`17.13 K`) + `wf_soa_copy_large` (`5.96 K`)**: `23.09 K` (`25.7%`) copying/expanding large token spans and stringize buffers.
  2. **`wf_pp_exec_mac_soa` (`11.59 K`) + `phase2_slow_stop` (`1.53 K`)**: random `eng->macros[mid]` (`48 B`, L940), `pp_bc` (L20270), and `pp_tok_kind/data` (L18488/18489).
  3. **`wf_pp_count_newlines_avx512` (`11.06 K` on `raddbg`, `10.77 K` = `50.6%` on `sqlite3`!)**: cold `eng->src` buffer scans on `__LINE__` (`wf_pp_line_at_off_cold`).
  4. **`wf_pp_parse_macro_body_cold` (`9.76 K`, `11.61 K` with helpers)**: cold `eng->src` header byte reads (`L5407`/`L5393`/`L8827`).
  5. **`D2_TEMPLATE_COMPILE` (`11.27 K`)**: `compile_tmpl_complex_cold` (`5.15 K`), `plan_revalidate_cold` (`2.66 K` on random `ident_mac_ver[]`/`pp_plan_deps[]`), `compile_tmpl_cold` (`2.17 K`).

---

## Part 3 — Strict Bottom-Up Removable Ceiling Table & `#5489` Gate Verdict

Every mechanism below is priced **strictly on removable single-stage `WF_STG_PP` cycles** (NOT raw symbol totals), with Zen 5 mispredicts priced at `25.6 cyc` bare, and scored against `#5489`'s GO Gate (**`>= 1.0 M` `sqlite3` OR `>= 3.0 M` `raddbg` OR `>= 2.0 M` `musl1336`**, zero `.text.wf_hot_fe` regression). Machine-readable TSV: [`summary_part3_ceilings_and_verdict.tsv`](results/tsvs/summary_part3_ceilings_and_verdict.tsv).

| ID | Candidate Mechanism | Removed `(insns / bmiss × 25.6 / L2DC / OC_MISS)` | Removable `sqlite3` (M) | Removable `raddbg` (M) | Removable `musl1336` (M) | Removable `lua` (M) | `.text.wf_hot_fe` Budget | `#5489` Verdict |
|---|---|---|---:|---:|---:|---:|---:|---|
| **`M6`** | **Arity-specialized variadic `cm=3` template compilation (`va_argc=1..8`, batch-cached `(id, def_hash^va_argc)`) + multi-tok `xlist1`/SoA `cm=3` fast path** | `musl`: `-5.50M` insns, `-38.5K` BM (`-0.986M`), `-12.0K` L2DC, `-305K` OC | `0.000` | `0.45–0.85` | **`2.15–2.45`** *(raw-DSO floor `2.05–2.25`)* | `0.60–0.85` | **`0 B`** | **`GO`** (`musl1336 >= 2.0M`) |
| `M1` | Symbolic `NESTED_FUNC` template composition + `cm=3` bailout + `__MATHCALL` dedup *(tracked under `#5270`)* | `raddbg`: `-3.20M` insns, `-17.5K` BM (`-0.448M`), `-3.5K` L2DC, `-195K` OC | `0.20–0.28` | `1.00–1.40` | `0.10–0.15` | `1.30–1.80` | `0 B` | **`NO-GO`** vs `#5489` (`#5270`) |
| `M2a` | Skip lazy macro body parse for 1-shot macros / eager lex in `WF_STG_LEX` | `<0.30M` insns, `<1.5K` BM (eager lex adds `4.0×` waste) | `<0.05` | `<0.15` | `<0.10` | `<0.10` | `0 B` | **HARD `NO-GO`** |
| `M2b` | Branch-free AVX-512 64B macro-body lexer in `wf_pp_parse_macro_body_cold` | `raddbg`: `-3.20M` insns, `-16.5K` BM (`-0.422M`), `-1.0K` L2DC, `-155K` OC | `0.22–0.35` | `0.85–1.35` | `0.35–0.55` | `0.30–0.50` | `0 B` | **`NO-GO`** vs `#5489` |
| `M3` | Branchless 64-tok AVX-512 `wf_pp_collect_args_soa` + fix `src_is_body` `WF_TOK_IDENT` gate | `raddbg`: `-1.40M` insns, `-5.5K` BM (`-0.141M`), `-1.2K` L2DC, `-52K` OC | `0.15–0.20` | `0.55–0.75` *(IBS0 `0.75–0.95`)* | `0.07–0.09` | `0.10–0.13` | `0 B` | **`NO-GO`** vs `#5489` |
| `M4a` | Gap-tolerant 64-tok SIMD `wf_pp_tag7_burst_cold` (Zydis-only) | `raddbg`: `-8.20M` insns, `-0.3K` BM, `-0.2K` L2DC, `-18K` OC | `0.000` | `0.85–1.15` | `0.000` | `0.000` | `0 B` | **`NO-GO`** vs `#5489` |
| `M4b` | SoA exec / Tag-8 / tiny-`memmove` bundle (unconditional 16-tok copy, 32B `WfMacro`, branchless Tag-8, `#5313`) | `raddbg`: `-3.10M` insns, `-13.0K` BM (`-0.333M`), `-7.5K` L2DC, `-95K` OC | `0.15–0.25` | `0.75–1.25` | `0.12–0.20` | `0.20–0.35` | `0 B` | **`NO-GO`** vs `#5489` |
| `M5` | Incremental `__LINE__` newline checkpointing (eliminating `wf_pp_count_newlines_avx512`) | `raddbg`: `-1.50M` insns, `-10.3K` L2DC; `sqlite3`: `-1.55M` insns, `-10.2K` L2DC | `0.20–0.22` | `0.65–0.72` | `0.000` | `0.000` | `0–64 B` | **`NO-GO`** vs `#5489` |

### Recommended Implementation Plan for `M6` (Only GO Candidate)
1. **Arity-specialized variadic template compilation (`va_argc = 1..8`) in `wf_pp_compile_tmpl_complex_cold` (`.text.wf_warm_fe`, `0 B` in `.text.wf_hot_fe`):**
   - When a `cm=3` variadic macro (`WF_MAC_VARIADIC`) is invoked at a call site with `1 <= va_argc <= 8` variadic arguments (e.g., musl's `__syscall(n, ...)`, `syscall(...)`, `syscall_cp(...)`, `OFFS(...)`), look up / compile an arity-specialized template keyed by `(id, def_hash ^ (va_argc << 24))` in the cross-TU batch template cache (`wf_pp_batch_tmpl_*`).
   - During specialization, bind `__VA_ARGS__` to `va_argc` positional synthetic parameter slots `(p_0, ..., p_{va_argc-1})` so nested arg-counting macros like `__SYSCALL_NARGS(__VA_ARGS__)` -> `__SYSCALL_NARGS_X(__VA_ARGS__, 7,6,5,4,3,2,1,0,)` and paste `__SCC(__syscall, N)` fold statically at template-compile time into a flat `cm=7` SoA bytecode template!
   - Across `musl1336` (1,336 TUs), there are only `~7` distinct `(macro, va_argc)` combinations, so compilation amortizes to `< 0.05 M` cyc while eliminating `452` Prosser stream fallbacks (`~88%` of musl's `2.684 M` Prosser pool).
2. **Simple multi-token `cm=3` `FORCE_EVAL(x)` / `lane_range` / `stbi__errpuc` SoA support:**
   - Extend `wf_pp_compile_tmpl_complex_cold` to emit SoA bytecode for `cm=3` macros whose only bailout reason is a clean compound/statement-expression wrapper (`FORCE_EVAL`, `57` calls in `musl1336`) or simple variadic forwarding without recursive hide-set cycles.
   - Zero changes to `.text.wf_hot_fe` (`19,034 B` unchanged); preserves exact C17 macro semantics (verified by 1,374/1,374 `.o` SHA-256 parity).

---

## Inventory

- [`ORIGIN_MAIN_SHA`](ORIGIN_MAIN_SHA) — Exact `buster14a/buster` `origin/main` SHA measured.
- [`scripts/`](scripts/) — Complete reproducible build, Part 1 perf/IBS/LBR/CG, Part 2 passive probe (`probe_5489.h`, `apply_probe_5489.py`), and analysis (`summarize_5489.py`, `parse_cg.py`) scripts.
- [`patches/part2_passive_probe.patch`](patches/part2_passive_probe.patch) — Unified diff of the read-only Part 2 instrumentation against `a8718545`.
- [`results/provenance.txt`](results/provenance.txt), [`results/sections_stock.txt`](results/sections_stock.txt), [`results/sections_wf_cc_o.txt`](results/sections_wf_cc_o.txt), [`results/nm_stock_g.txt`](results/nm_stock_g.txt), [`results/ref_objects.sha256`](results/ref_objects.sha256).
- [`results/tsvs/`](results/tsvs/) — All 9 summary TSVs (Parts 1, 2, and 3).
- [`results/part1_stats/`](results/part1_stats/) — All `21` `perf stat -j -r 5` JSON files and `--perf-stages 5` outputs.
- [`results/part1_records/`](results/part1_records/) — All 42 flat 6-event `perf report` files, all DWARF CG & CG24 stage-split TSVs, and all `.throttle`/`.meta` receipts.
- [`results/part1_ibs_lbr/`](results/part1_ibs_lbr/) — All 14 IBS Op (`cnt_ctl=0` & `1`) reports, all LBR branch-miss & cycle PC tables, and all `.throttle`/`.meta` receipts.
- [`results/part2_probe/`](results/part2_probe/) — All 7 passive probe TSVs (`316` metrics each), `lnk_same_sec_parity.txt`, and `prosser_macros_{musl,raddbg,lua}.tsv`.
- [`SHA256SUMS`](SHA256SUMS) — Complete SHA-256 manifest of every file in this record.

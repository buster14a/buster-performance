# Wavefront #5483 Pre-Build Census V3.5-A: `LEX` Byte-Class, Restart, & Branchless 64 B AVX-512 Kernel Floor

- **Issue:** [buster14a/buster#5483](https://github.com/buster14a/buster/issues/5483) (Part of [#4961](https://github.com/buster14a/buster/issues/4961))
- **Baseline:** `buster14a/buster` clean `origin/main` at `7f1761797f1a376b64c110ab54564ecd5de44624` (zero production edits)
- **Host:** Ryzen 7 9700X (`benchpress`, Linux `6.18.50-2-lts`, CPU 2 pinned, `cpu10` offline, `performance` governor, pinned CI Clang `23.1.4`, `perf 7.2.9-1`)
- **Hygiene:** Every `perf stat` and `--perf-stages` pass ran with `<= 4` hardware PMCs at **`100.00%` running share**; all **44/44** `perf record` captures had **`PERF_RECORD_THROTTLE == 0`**; all Part 2 probe measurements passed **`1,374 / 1,374` exact `.o` SHA-256 parity** vs stock (`1,373/1,374` direct + `lnk/lnk.o` verified identical same-second via `cmp -s` because of `__TIME__`). See [summary_hygiene.tsv](summary_hygiene.tsv) and [provenance.txt](provenance.txt) for lock-hold settle telemetry (all Part 1 holds settled to `<= 0.03` busy CPUs; three Part 3 microbenchmark runs observed ~1.0 busy CPU from another session's offline `perf` on CPU 0 while our benchmarks executed pinned on isolated CPU 2 with `cpu10` offline).

---

## Executive Verdict: **NO-GO** for a Full `LEX` 64 B Branchless Rewrite

Both halves of the V3.5-A **GO Gate** fail decisively on the Ryzen 7 9700X:

| Gate Criterion | Required for GO | Measured on 9700X (`7f176179`) | Result |
|---|---:|---:|---|
| **1a. Removable `LEX` ceiling on `sqlite3.c`** | `>= 5.0 M` cyc | **`1.0–1.8 M` cyc** realistic (`<= 2.9 M` theoretical non-directive max; `0.60–1.33 M` from `#5264+#5236+#5242+#5221`) | **FAIL** |
| **1b. Removable `LEX` ceiling on `raddbg_main.c`** | `>= 8.0 M` cyc | **`1.5–3.5 M` cyc** realistic (`0.60–2.20 M` from `#5264+#5236+#5242+#5221`; directives are `9.14 M` of `25.60 M`) | **FAIL** |
| **2. Standalone 64 B AVX-512 kernel on `sqlite3.c`** | `<= 0.25 cyc/B` | **`0.4076 cyc/B`** best warp (`kA2_cand128`); **`0.5962`** bitmask (`kB2`); **`0.6128`** warm / **`0.6358`** cold emit (`kB1_stock`); **`0.6337–0.7099`** true-branchless (`kB5`/`kB6`). Only stripped comments+`#`-free `kB0_pure_active` hits **`0.1497 cyc/B`** | **FAIL** |

### Why `sqlite3.c` `LEX` runs at `~1.00 cyc/B` while `raddbg` runs at `~0.36 cyc/B`

1. **Denominator mismatch (`stage` vs `function`):**
   - The `~0.36 cyc/B` figure is **`wf_lex_tile_core` alone** over `raddbg`'s `33.46 MB` total lexed bytes across 929 entered files (`11.57 M / 33.46 MB = 0.346 cyc/B` cold `cycles:u`, `0.349` IBS0). Stage-to-stage (`WF_STG_LEX` total / actual lexed bytes), `raddbg` runs at **`0.765 cyc/B`** (`25.604 M / 33.462 MB`) vs `sqlite3.c`'s **`0.921 cyc/B`** (`9.587 M / 10.407 MB` across 217 entered files, or `1.008 cyc/B` per `sqlite3.c` root byte) — a **`1.20×` stage gap**, not `2.8×`.
2. **Over one-third of `WF_STG_LEX` is NOT byte-scanning — it is preprocessor directive handling** (single-stage owned inside `WF_STG_LEX`, excluding lazy `wf_pp_parse_macro_body_cold` which is owned by `WF_STG_PP`):
   - On `sqlite3.c` (`9.587 M` total `LEX`): `wf_lex_tile_core` + `wf_lex_tile` is only **`3.869 M` (`40.4%`)**; `wf_warp_inactive_if` is **`1.971 M` (`20.6%`)**; **directives/defines/`#ifdef`/`#if`/`#include` are `2.955 M` direct symbols (`~3.4 M` with minor helpers = `35.5%` of `LEX`!)**.
   - On `raddbg` (`25.604 M` total `LEX`): `wf_lex_tile_core` + `wf_lex_tile` is **`11.742 M` (`45.9%`)**; `wf_lex_hex_bytes` scans **`6.351 MB`** of asset hex tables in **`1.693 M` (`0.267 cyc/B`)**; `wf_warp_inactive_if` is `1.427 M` (`5.6%`); `wf_consume_special_rare` is `0.564 M` (`2.2%`); **directives are `9.140 M` direct symbols (`~10.1 M` with helpers = `39.6%` of `LEX`!)**.
   - On `musl` (1,336 units): directives are **`12.009 M` (`75.5%` of `LEX`)** while `wf_lex_tile_core` is only `2.639 M`.
3. **Byte-class & restart structure explains the remaining `1.76×` per-iteration gap inside `wf_lex_tile_core` (`62.1` vs `34.8` cyc/iter):**
   - `sqlite3.c` is **`66.81%` dead text** (`34.92%` skipped `#if` + `31.89%` `/* ... */` comments) and only **`20.54%` active C code** (`7.51%` ws/nl). Its `wf_lex_tile_core` loop hits `hi_mask != 0` on **`45.5%`** of 64 B chunks and restarts on **`37.8%`** (`23,310` restarts; avg **`125.3` active+ws bytes/restart**), driving **`FE_NOOP / BE_STAL = 2.07×`** (`29.33 M` vs `14.15 M`, `IPC 1.98`, `127.91 K` bmiss = `3.27 M` cyc at Zen 5's `25.6 cyc/bmiss` calibration or `1.92 M` at `15 cyc/bmiss`).
   - `raddbg` is **`67.56%` active code** (including `6.351 MB` raw hex tables) and only `15.58%` comments + skipped `#if`. Its `wf_lex_tile_core` hits `hi_mask != 0` on only **`15.1%`** of chunks and restarts on **`13.0%`** (`43,195` restarts; avg **`448.2` active+ws bytes/restart — `3.58×` longer runs**), yielding a balanced **`FE_NOOP / BE_STAL = 1.00×`** (`58.92 M` vs `58.66 M`, `IPC 2.63`).
4. **Budget left after scanning (reconciling `5.0 M` gate against `10.407 MB` actually visited):**
   - Even a hypothetical `0.25 cyc/B` scanner over `10.407 MB` costs `2.602 M` cyc. Adding `2.955–3.4 M` of per-directive work leaves a **`5.56–6.00 M` cyc floor** before token emission or restarts — capping removable cycles at **`3.59–4.03 M` (< `5.0 M`)**.
   - Worse, Part 3 proves **no full-C 64 B branchless kernel can approach `0.25 cyc/B` on `sqlite3.c`**: eliminating the block-comment branch (`kA3_brless64`, `kB5_brlessTM`, `kB6_brlessEM`) bloats retired instructions to **`1.60–2.13 ins/B` (`103–136` insns / 64 B chunk)** and runs **`+3.4%` to `+15.8%` SLOWER on `sqlite3.c`** (`+32%` to `+50%` slower on `raddbg`) than faithful `kB1_stock` (`0.6128 cyc/B` warm / `0.6358` cold, `5.825 M` cyc — matching real `wf_lex_tile_core + wf_warp_inactive_if = 5.797 M` to `0.5%`!).

---

## Part 1: Uninstrumented `LEX` Cycle, Cache, & Zero-Skid LBR/IBS Decomposition

### 1.1 Cold Uninstrumented `perf stat` vs Warm `--perf-stages` (All 7 Corpora, `100.00%` Running Share)

Full table in [summary_part1_stages.tsv](summary_part1_stages.tsv). Cold uninstrumented `-g` vs non-`-g` delta is `-0.98%` to `+1.25%` (`+0.26%` on `sqlite3`, `-0.34%` on `raddbg`).

| Corpus | Lexed B | Cold Total M cyc | Warm Uninstr M cyc | Warm `LEX` M cyc (`cyc/B`) | `LEX` IPC | `LEX` bmiss K | `LEX` L1D/L1I miss K | `LEX` OC miss M | `LEX` FE_NOOP / BE_STAL M |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 10,407,286 | 43.132 | 42.828 | **9.587** (`0.921`) | 1.98 | 127.91 | 112.08 / 60.83 | 1.053 | 29.33 / 14.15 (`2.07×`) |
| `shell` | 3,177,046 | 15.277 | 14.681 | **4.624** (`1.455`) | 2.13 | 60.93 | 64.43 / 45.32 | 0.749 | 17.28 / 4.94 (`3.50×`) |
| `lua` (33) | 3,129,795 | 39.885 | — | *(7.889 dir-syms)* | — | *(92.31)* | — | — | — |
| `musl` (1,336) | 6,177,751 | 111.812 | — | *(15.900 dir-syms)* | — | *(118.18)* | — | — | — |
| `radbin` | 7,513,885 | 41.641 | 41.809 | **9.420** (`1.254`) | 2.32 | 116.27 | 193.53 / 89.58 | 1.554 | 33.13 / 10.43 (`3.18×`) |
| `lnk` | 8,450,506 | 55.126 | 54.102 | **9.902** (`1.172`) | 2.32 | 120.61 | 205.05 / 96.54 | 1.649 | 34.60 / 11.69 (`2.96×`) |
| `raddbg` | 33,462,020 | 156.775 | 151.180 | **25.604** (`0.765`) | 2.63 | 219.10 | 551.50 / 148.93 | 2.673 | 58.92 / 58.66 (`1.00×`) |

### 1.2 Single-Stage-Owned `WF_STG_LEX` Function Breakdown (`cycles:u` M cyc, All 7 Corpora)

Every symbol is assigned to **one owning stage** (avoiding double-counting with V3.5-B `PP`: `wf_pp_parse_macro_body_cold` — `0.608 M` on `sqlite3`, `2.796 M` on `raddbg` — is triggered lazily via `wf_pp_materialize_macro_cold` during `WF_STG_PP` and is excluded from the `WF_STG_LEX` totals below). Full per-symbol `cycles`, `IBS0`, `bmiss`, `L1D`, `L1I` table in [summary_part1_lex_decomp.tsv](summary_part1_lex_decomp.tsv).

| `WF_STG_LEX` Category | `sqlite3` | `shell` | `lua` | `musl` | `radbin` | `lnk` | `raddbg` |
|---|---:|---:|---:|---:|---:|---:|---:|
| `wf_lex_tile_core` | **3.826** | 1.095 | 1.520 | 2.639 | 2.657 | 3.026 | **11.570** |
| `wf_lex_tile` (wrapper) | 0.043 | 0.047 | 0.136 | 0.470 | 0.054 | 0.088 | 0.172 |
| `wf_lex_hex_bytes` / raw | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 | 0.000 | **1.693** |
| `wf_warp_inactive_if` (`#5264`) | **1.971** | 0.933 | 1.424 | 0.704 | 0.637 | 1.069 | **1.427** |
| `wf_consume_special_rare` (`#5236`) | 0.013 | 0.032 | 0.024 | 0.067 | **0.396** | **0.435** | **0.564** |
| `wf_lex_char_warm` | 0.004 | 0.009 | 0.004 | 0.011 | 0.004 | 0.000 | 0.031 |
| **Directive dispatch** (`wf_handle_directive*`, `wf_warp_directive_line`, `tail_ws`) | 1.466 | 0.668 | 1.528 | 3.735 | 1.657 | 1.714 | 4.390 |
| **Directive `#ifdef`** (`wf_is_macro_defined_src`) | 0.164 | 0.113 | 0.347 | 0.514 | 0.200 | 0.265 | 0.486 |
| **Directive `#define`** (`wf_register_define*`, `wf_pp_define_full_cold`, `prefetch_burst`) | 0.820 | 0.339 | 0.897 | 5.255 | 1.049 | 1.053 | 3.214 |
| **Directive `#if` eval** (`wf_try_eval_if_flat`, `wf_pp_eval_if_cold`, `ifx`) | 0.457 | 0.287 | 1.053 | 0.537 | 0.504 | 0.452 | 0.596 |
| **Directive `#include`** (`wf_pp_handle_include*`, guards) | 0.047 | 0.125 | 0.957 | 1.968 | 0.204 | 0.309 | 0.455 |
| **Directive Subtotal (`WF_STG_LEX` owned)** | **2.955** | **1.532** | **4.782** | **12.009** | **3.614** | **3.793** | **9.140** |
| **Sum Direct `WF_STG_LEX` Symbols (`cycles:u` M)** | **8.812** | **3.650** | **7.889** | **15.900** | **7.362** | **8.412** | **24.598** |
| **Sum Direct `WF_STG_LEX` Symbols (`IBS0` M)** | **6.824** | **3.023** | **6.234** | **12.288** | **5.900** | **6.637** | **19.895** |
| **Sum Direct `WF_STG_LEX` Symbols (`bmiss` K)** | **114.94** | **50.64** | **92.31** | **118.18** | **85.88** | **100.18** | **196.42** |
| *(Excluded: `wf_pp_parse_macro_body_cold` — `WF_STG_PP` lazy)* | *0.608* | *0.241* | *0.942* | *0.994* | *1.817* | *1.540* | *2.796* |

### 1.3 PC-Exact Zero-Skid IBS Op (`cnt_ctl=0`) Decomposition Inside `wf_lex_tile_core` & `wf_warp_inactive_if`

Full tables (`cycles:u`, `IBS0`, `bmiss:u` across all 7 corpora) in [summary_part1_pc_exact.txt](summary_part1_pc_exact.txt).

| Sub-region inside `wf_lex_tile_core` | `sqlite3` IBS0 M (`%`) | `sqlite3` `cycles:u` M | `raddbg` IBS0 M (`%`) | `raddbg` `cycles:u` M |
|---|---:|---:|---:|---:|
| `load_lut_hi` (64 B load + `VPERMT2B` + `hi_mask`) | 0.556 (`17.6%`) | 0.504 | 2.904 (`24.8%`) | 2.333 |
| `op_merge_5242` (multi-char op merge) | 0.417 (`13.2%`) | 0.583 | **3.558** (`30.4%`) | 1.725 |
| `comp_store_5221` (`VPCOMPRESSB` + tile stores) | 0.535 (`16.9%`) | 1.131 | **2.470** (`21.1%`) | 5.217 *(skid)* |
| `inblk_cmt` (in-block `/* */` & `//` mask absorption) | **0.549** (`17.4%`) | 0.577 | 1.210 (`10.4%`) | 0.835 |
| `spec_disp_str_rw` (special dispatch + inline `"..."`/`'c'`) | **0.535** (`16.9%`) | 0.309 | 0.864 (`7.4%`) | 0.941 |
| `bc_warp_128B` (128 B block-comment warp) | **0.459** (`14.5%`) | 0.707 | 0.349 (`3.0%`) | 0.507 |
| `prologue` + `cold_tail` | 0.111 (`3.5%`) | 0.035 | 0.332 (`2.8%`) | 0.164 |
| **Total `wf_lex_tile_core`** | **3.161** | **3.845** | **11.687** | **11.721** |

- **Key IBS insight:** On `sqlite3`, **48.8% of `wf_lex_tile_core` (`1.543 M` IBS0)** is comment/special handling (`inblk_cmt + spec_disp_str_rw + bc_warp_128B`) while only `47.7%` (`1.508 M`) is active classification + op-merge + emission. On `raddbg`, **`76.4%` (`8.932 M` IBS0)** is the active vector pipeline (`load_lut_hi + op_merge + comp_store`), and `cycles:u` overstates `comp_store_5221` (`5.217 M` vs `2.470 M` IBS0) by `2.1×` due to classic Zen 5 PMC skid from `op_merge_5242` (`3.558 M` IBS0).

### 1.4 Zero-Skid Zen 5 LBR (`-j any,u`) Branch-Miss Attribution (`%` of `LEX` LBR Mispredicts)

Full 7-corpus table in [summary_part1_lbr_buckets.txt](summary_part1_lbr_buckets.txt) and per-branch TSVs in `raw/part1/<corpus>/lbr_lex.tsv`.

| Corpus | `LEX` Share of All LBR Mispred | `hi_mask!=0` (`L5216`) | `inCmt` (`L5233/44/48`) | `bcWarp` (`L5460`) | `spDisp` + `strCh` | `skip_if` (`#5264` total) | `//` `wf_warp_line` (`#5236`) | Directives (`dirDp+defRg+ifEvl+incl`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 18.9% | **15.3%** (`47.97%` rate) | 5.6% | **9.1%** | 7.9% | **23.2%** | **0.0%** | **29.7%** |
| `shell` | 31.4% | 6.3% | 3.0% | 4.4% | 7.4% | **32.1%** | 0.0% | **31.9%** |
| `lua` | 17.7% | 3.3% | 5.1% | 2.7% | 3.4% | 15.2% | 0.0% | **51.9%** |
| `musl` | 12.9% | 5.0% | 1.8% | 1.4% | 5.0% | 3.2% | 0.0% | **68.3%** |
| `radbin` | 22.6% | 10.7% | 6.5% | 3.2% | 5.7% | 8.6% | **6.4%** | **44.4%** |
| `lnk` | 16.7% | 11.7% | 7.6% | 1.8% | 4.8% | 15.2% | **6.7%** | **38.4%** |
| `raddbg` | 18.4% | **14.0%** (`47.99%` rate) | 7.2% | 2.5% | 5.2% | 7.6% | **6.2%** | **41.0%** |

---

## Part 2: Passive Read-Only Byte-Class & Restart Census (`1,374/1,374` Exact `.o` Parity)

Full 72-column census in [summary_part2_byteclass_restarts.tsv](summary_part2_byteclass_restarts.tsv); probe implementation in [patches/probe_lex_v35a.h](patches/probe_lex_v35a.h) & [patches/apply_probe_v35a.py](patches/apply_probe_v35a.py); parity receipt in [parity_1374_log.txt](parity_1374_log.txt). Byte accounting residual is **`0 B`** on `sqlite3` (`10,407,286 B`) and `shell` (`3,177,046 B`), `+10,767 B` (`0.03%–0.14%`) on RAD (`radbin`/`lnk`/`raddbg`), and `-33.7 KB` / `-40.2 KB` (`<1.1%` preamble-pool offset) on `lua`/`musl`.

### 2.1 Byte-Class Partition (`%` of Total Lexed Bytes)

| Corpus | Files | Total Lexed B | Active Code | `/* ... */` | `//` | WS / NL | Skipped `#if` | Str / Char | Directives | Raw Hex B |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 217 | 10,407,286 | **20.54%** | **31.89%** | 0.01% | 7.51% | **34.92%** | 0.43% | 4.69% | 0 |
| `shell` | 244 | 3,177,046 | 15.23% | **35.16%** | 0.04% | 6.14% | **31.85%** | 2.30% | 9.26% | 0 |
| `lua` (33) | 506 | 3,129,795 | 14.66% | **31.25%** | 0.03% | 5.40% | **28.80%** | 0.49% | 19.37% | 0 |
| `musl` (1,336) | 4,553 | 6,177,751 | 38.32% | 3.62% | 0.03% | 7.01% | 12.30% | 0.58% | **38.14%** | 0 |
| `radbin` | 631 | 7,513,885 | 32.67% | 9.03% | **15.30%** | 12.44% | 16.11% | 0.55% | 13.90% | 0 |
| `lnk` | 693 | 8,450,506 | 37.22% | 8.15% | **14.09%** | 12.68% | 14.45% | 0.79% | 12.63% | 0 |
| `raddbg` | 929 | 33,462,020 | **67.56%** | 5.03% | 4.63% | 9.27% | 5.92% | 0.78% | 6.80% | **6,351,423** |

### 2.2 `wf_lex_tile_core` Inner Restarts, Outer Exits, & `#5221` Token Occupancy

| Corpus | 64 B Iters | `hi_mask!=0` | Inner Restarts (`%`) | Avg Active+WS B / Restart | Top Inner Restart Reasons (`bc_warp` / `dir` / `str+chr` / `//` / `op_rw` / `div` / `splice`) | Outer Core Exits (`dir` / `eof` / `s4096` / `tFull` / `sh32`) | `#5221` `<=16` tok/chunk |
|---|---:|---:|---:|---:|---|---|---:|
| `sqlite3` | 61,617 | **45.5%** | **23,310** (`37.8%`) | **125.3 B** | `13,291` / `5,077` / `4,010` / `3` / `695` / `233` / `1` | `1,086` (`764` / `206` / `97` / `19` / **`0`**) | **77.7%** |
| `shell` | 17,654 | 59.7% | 9,576 (`54.2%`) | 70.9 B | `2,853` / `2,742` / `3,803` / `3` / `108` / `67` / `0` | `888` (`628` / `237` / `19` / `4` / `0`) | 78.6% |
| `lua` | 19,969 | 71.9% | 11,973 (`60.0%`) | 52.4 B | `5,326` / `5,214` / `1,318` / `2` / `68` / `45` / `0` | `2,548` (`2,045` / `497` / `5` / `0` / `1`) | 80.0% |
| `musl` | 68,434 | 48.2% | 31,944 (`46.7%`) | 87.7 B | `1,638` / `26,244` / `2,822` / `21` / `263` / `956` / `0` | `16,114` (`11,678` / `4,355` / `35` / `3` / `43`) | 57.1% |
| `radbin` | 64,191 | 29.1% | 16,081 (`25.1%`) | 210.8 B | `2,586` / `5,626` / `3,115` / `4,254` / `217` / `264` / `19` | `1,997` (`1,329` / `615` / `41` / `12` / `0`) | 93.1% |
| `lnk` | 78,155 | 26.6% | 17,932 (`22.9%`) | 235.1 B | `2,646` / `5,714` / `4,155` / `4,746` / `318` / `334` / `19` | `2,046` (`1,280` / `679` / `69` / `18` / `0`) | 93.1% |
| `raddbg` | 332,570 | **15.1%** | **43,195** (`13.0%`) | **448.2 B** | `6,958` / `8,983` / **`16,811`** / `8,999` / `768` / `657` / `19` | `3,587` (`2,112` / `905` / `507` / `62` / **`1`**) | **95.8%** |

---

## Part 3: Standalone 64 B AVX-512 Structural-Scanner Microbenchmark (`-O3 -march=znver5`, CPU 2)

Built with pinned CI Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`) in [scripts/v35a_lex_microbench.c](scripts/v35a_lex_microbench.c) (Part 3a) and [scripts/v35a_branchless_bench.c](scripts/v35a_branchless_bench.c) (Part 3b), verified against exact byte-by-byte oracles (`hash_lines = 12,548` on `sqlite3.c`, `51,034` on `raddbg_expanded_lexed.c`, `in_bc = 0`). All counters ran at **`100.00%` running share**. Full CSV/TSV in [summary_part3_microbench.tsv](summary_part3_microbench.tsv).

### 3.1 `sqlite3.c` (`9,507,037 B` Full) & `sqlite3_active` (`4,923,808 B` Comments+`#` Stripped)

| Workload | Mode | Kernel | `cyc/B` | `ins/B` | IPC | bmiss/pass | `GB/s` | `Mcyc/pass` | Finding |
|---|---|---|---:|---:|---:|---:|---:|---:|---|
| `sqlite3_full` | warm | `k0_read` (HW read floor) | `0.0322` | `0.055` | 1.70 | 1.8 | 172.13 | 0.306 | `15,631` L1Dm/MB (= 1/line) |
| `sqlite3_full` | warm | `kA1_warp64` (Part 3a warp) | `0.4094` | `1.005` | 2.46 | 62,871 | 13.60 | 3.892 | Fails `<=0.25` by `1.64×` |
| `sqlite3_full` | warm | `kA2_cand128` (`#5264` 128 B) | **`0.4076`** | `0.397` | 0.97 | 34,146 | 13.59 | 3.875 | Best warp; `-45.7%` bmiss vs `kA1` |
| `sqlite3_full` | warm / cold | `kA3_brless64` (branchless `bc`) | `0.5706` / `0.5810` | `1.602` | 2.81 | 63,289 / 67,321 | 9.63 / 9.43 | 5.424 / 5.524 | **`+40%` SLOWER** (`+1.2 ins/B`) |
| `sqlite3_full` | warm | `kB2_tokmask` (bitmask only) | **`0.5962`** | `1.311` | 2.20 | 67,878 | 9.29 | 5.668 | Only `-2.7%` vs `kB1_stock` |
| `sqlite3_full` | warm / cold | `kB1_stock` (faithful core emit) | **`0.6128`** / **`0.6358`** | `1.365` | 2.23 | 68,036 / 73,511 | 9.04 / 8.60 | **5.825** / 6.044 | Matches live `core+skip` (`5.80 M`)! |
| `sqlite3_full` | warm / cold | `kB5_brlessTM` (brless bitmask) | `0.6337` / `0.6546` | `1.785` | 2.82 | 58,789 / 68,489 | 8.66 / 8.35 | 6.024 / 6.223 | **`+3.4%` SLOWER** than `kB1_stock` |
| `sqlite3_full` | warm | `kB3_compact_vpermt` | `0.6591` | `1.619` | 2.46 | 71,008 | 8.42 | 6.266 | `+7.6%` slower than `kB1_stock` |
| `sqlite3_full` | warm | `kB4_compact_fp03` (`#5242` A) | `0.6632` | `1.657` | 2.50 | 70,989 | 8.35 | 6.305 | **SLOWER than `VPERMT2B`** |
| `sqlite3_full` | warm / cold | `kB6_brlessEM` (brless emit) | `0.7099` / `0.7187` | `2.125` | 2.99 | 59,833 / 62,612 | 7.71 / 7.60 | 6.749 / 6.832 | **`+15.8%` SLOWER** (`136` ins/64 B) |
| `sqlite3_active` | warm | **`kB0_pure_active`** (no cmts/`#`/emit) | **`0.1497`** | `0.609` | **4.07** | **1.8** | **36.47** | 0.737 | Pure AVX-512 arithmetic floor |
| `sqlite3_active` | warm | `kB2_tokmask` / `kB1_stock` | `0.2772` / `0.3581` | `1.37` / `1.69` | 4.9 / 4.7 | 6.5 K / 6.5 K | 19.83 / 15.29 | 1.365 / 1.763 | Even stripped, emit is `0.36 c/B` |
| `sqlite3_active` | warm | `kB3_vpermt` vs `kB4_fp03` | `0.3761` vs **`0.4054`** | `1.84` vs `1.91` | 4.9 vs 4.7 | 8.1 K vs 8.4 K | 14.67 vs 13.49 | 1.852 vs 1.996 | **`#5242` Part A `+7.8%` SLOWER!** |

### 3.2 `raddbg_expanded_lexed.c` (`33,451,255 B` Full) & `raddbg_active` (`27,080,683 B` Stripped)

| Workload | Mode | Kernel | `cyc/B` | `ins/B` | IPC | bmiss/pass | `GB/s` | `Mcyc/pass` |
|---|---|---|---:|---:|---:|---:|---:|---:|
| `raddbg_full` | warm | `k0_read` | `0.0387` | `0.055` | 1.41 | 2.3 | 144.46 | 1.293 |
| `raddbg_full` | warm | `kA2_cand128` (`#5264` 128 B) | **`0.1584`** | `0.282` | 1.78 | 15,305 | **34.72** | 5.298 |
| `raddbg_full` | warm | `kA1_warp64` / `kA3_brless64` | `0.3122` / `0.4844` | `0.925` / `1.552` | 2.96 / 3.20 | 122 K / 123 K | 17.68 / 11.32 | 10.44 / 16.20 |
| `raddbg_full` | warm / cold | `kB1_stock` (faithful emit) | **`0.4257`** / **`0.4362`** | `1.480` | 3.48 | 89,666 / 94,167 | 12.88 / 12.47 | 14.241 / 14.593 |
| `raddbg_full` | warm | `kB2_tokmask` (bitmask only) | `0.3783` | `1.362` | 3.60 | 90,916 | 14.49 | 12.654 |
| `raddbg_full` | warm / cold | `kB5_brlessTM` / `kB6_brlessEM` | `0.5624` / `0.6375` | `1.681` / `2.008` | 2.99 / 3.15 | 96.9 K / 98.9 K | 9.76 / 8.60 | 18.81 / 21.33 |
| `raddbg_active` | warm | `kB0_pure_active` | **`0.1496`** | `0.609` | **4.07** | **4.4** | **36.96** | 4.052 |
| `raddbg_active` | warm | `kB3_vpermt` vs `kB4_fp03` | `0.2982` vs **`0.3273`** | `1.63` vs `1.69` | 5.46 vs 5.17 | 17.7 K vs 17.8 K | 18.55 vs 16.89 | **`#5242` A `+9.8%` SLOWER!** |

---

## Explicit Combined Ceiling of `#5264` + `#5236` + `#5242` + `#5221`

| Issue | Target Mechanism | `sqlite3` Pool (`cyc` / `IBS0`) | `sqlite3` LBR bmiss removable | `sqlite3` Realistic Net Removable | `raddbg` Pool (`cyc` / `IBS0`) | `raddbg` LBR bmiss removable | `raddbg` Realistic Net Removable | Recommendation |
|---|---|---:|---:|---:|---:|---:|---:|---|
| **#5264** | `wf_warp_inactive_if` 128 B candidates-first hybrid | `1.971 M` / `1.473 M` | `~10–15 K` (`0.26–0.38 M` @25.6c) | **`0.50–0.72 M`** | `1.427 M` / `0.947 M` | `~2–4 K` (`0.05–0.10 M`) | **`0.00–0.20 M`** | **Keep narrow (`sqlite3`-only)** |
| **#5236** | Cross-64 B `//` inline + `wf_lex_tile` restart cut | `0.013 M` rare (`//` = `0.000 M`, 3 hits) + `0.043 M` wrapper | `0.0 K` | **`0.00–0.01 M`** | `0.564 M` rare (`//` = `~0.42 M`, `8,999` hits) + `0.172 M` wrapper | `~10–13 K` (`0.26–0.33 M`) | **`0.30–0.45 M`** (`radbin` `0.25–0.35`, `lnk` `0.28–0.38`) | **Small RAD-only win** |
| **#5242 Part A** | `FP03` op-merge replacing `VPERMT2B` | `0.583 M` / `0.417 M` | `0 K` | **`0.00 M` (REFUTED: `+7.8%` slower)** | `1.725 M` / `3.558 M` | `0 K` | **`0.00 M` (REFUTED: `+9.8%` slower)** | **CLOSE / REFUTED** |
| **#5242 Part B** | In-block `"..."`/`'c'` literal absorption | `0.309 M` / `0.535 M` (`3,237` restarts) | `~1.8–3.0 K` (`0.05–0.08 M`) | **`0.10–0.25 M`** | `0.941 M` / `0.864 M` (`13,860` restarts) | `~3–6 K` (`0.08–0.15 M`) | **`0.30–0.55 M`** | **Small `raddbg` win** |
| **#5221** | Compact `<=16` tok/chunk offsets (`LEX -> INTERN`) | `1.131 M` / `0.535 M` (`77.7% <=16`) | `0 K` (`kB3` added `+0.25 ins/B`) | **`0.00–0.35 M`** | `5.217 M` (skid) / `2.470 M` IBS0 (`95.8% <=16`) | `0 K` | **`0.00–1.00 M`** (only if `INTERN` consumes natively) | **Defer unless coupled to `INTERN`** |
| **NON-OVERLAPPING SUM** | **`#5264 + #5236 + #5242 + #5221`** | **`3.42 M` cyc (`2.54 M` IBS0)** | **`~12–18 K` (`0.31–0.46 M` @25.6c)** | **`0.60–1.33 M` cyc** (`6%–14%` of `LEX`) | **`8.15 M` cyc (`4.85 M` IBS0)** | **`~15–23 K` (`0.38–0.59 M` @25.6c)** | **`0.60–2.20 M` cyc** (`2%–9%` of `LEX`) | **NO-GO vs `5.0 M` / `8.0 M` gate** |

### Where `LEX` Ceiling Actually Lives Next
- If any further `LEX` work is pursued, it should **not** be a branchless 64 B scanner rewrite or `#5242` Part A. The largest untouched pool inside `WF_STG_LEX` is **directive handling (`2.96 M` direct / `~3.4 M` total on `sqlite3`, `9.14 M` / `~10.1 M` on `raddbg`, `12.01 M` on `musl`, `40.8–91.3 K` bmiss)** — specifically `wf_handle_directive` (`1.12–4.39 M`), `#define` registration (`0.82–5.26 M`), and `#if` flat eval (`0.46–1.05 M`). Even then, `LEX` alone cannot approach `#5483`'s 2.0–3.4 GB/s target without major reductions in `FUNC_BODY` (`20.39 M` on `sqlite3`, `55.12 M` on `raddbg`).

---

## Receipt Index

- `provenance.txt` — host, kernel, CPU, governor, clang, perf, `.text` SHA-256s, and hygiene notes
- `summary_part1_stages.tsv` — cold uninstrumented 3-pass 4-PMC `perf stat` + warm `--perf-stages` across all 7 corpora
- `summary_part1_lex_decomp.tsv` — single-stage-owned `WF_STG_LEX` symbol breakdown (`cycles:u`, `IBS0`, `bmiss`, `L1D`, `L1I`)
- `summary_part1_pc_exact.txt` — PC-exact `cycles:u`, `IBS0`, and `bmiss` inside `wf_lex_tile_core` and `wf_warp_inactive_if`
- `summary_part1_lbr_buckets.txt` — zero-skid Zen 5 LBR (`-j any,u`) mispredict breakdown across all 7 corpora
- `summary_part2_byteclass_restarts.tsv` — exact 72-column byte-class, restart, run-length, `#5221`, and `#5264` census
- `summary_part3_microbench.tsv` — Part 3a + Part 3b warm-loop and cold single-pass 4-PMC microbenchmark results
- `summary_hygiene.tsv` — `exclusive.sh` settle telemetry across all lock holds
- `ref_objects.sha256` & `parity_1374_log.txt` — `1,374/1,374` object parity verification
- `raw/part1/`, `raw/part2/`, `raw/part3/` — raw `perf stat` JSONs, `perf report`, LBR TSVs, IBS0/cycles annotations, probe TSVs, microbench logs
- `patches/` & `scripts/` — disposable read-only probe, standalone microbenchmarks (`v35a_lex_microbench.c`, `v35a_branchless_bench.c`), and analysis scripts
- `SHA256SUMS` — SHA-256 manifest of every file in this record

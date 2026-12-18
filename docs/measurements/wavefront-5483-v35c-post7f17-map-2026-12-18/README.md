# Wavefront Census V3.5-C — Post-`7f176179` `FUNC_BODY` Cold-Escape `IcMiss`, `FILE_SCOPE`, & `KERNEL` Ceiling Map

- **Issue:** [buster14a/buster#5483](https://github.com/buster14a/buster/issues/5483) (Part of `#4961`)
- **Commit measured:** `buster14a/buster@7f1761797f1a376b64c110ab54564ecd5de44624` (clean `git archive` export; **0 production edits**)
- **Host:** Ryzen 7 9700X (`benchpress`, Linux `6.18.50-2-lts`, `taskset -c 2`, `cpu10` offline, `performance` governor, Clang `23.1.4`, per-command `exclusive.sh`)
- **Measurement integrity:**
  - `.text` byte-identity between `buster-wf-cc` and `buster-wf-cc-g` (`-gline-tables-only`): **100% identical** (`1,413,101 B`, `sha256=a02c15d17d917501...`, see [`raw/code_identity.txt`](raw/code_identity.txt)).
  - Cold `perf stat -j` (`<= 4` HW PMCs/pass): **128/128** supported PMC lines at **`100.00%` running share** (0 multiplexed).
  - Warm `--perf-stages 5`: **`100.00%` `min_running`** on all 5 single-TU corpora ([`raw/w1_perf_stages_5tu.txt`](raw/w1_perf_stages_5tu.txt)).
  - `perf record` throttle gate: **48/48** Wave 2 captures + **13/13** Wave 3 kernel captures verified **`PERF_RECORD_THROTTLE=0`** ([`raw/w2/*/throttle_check.txt`](raw/w2/sqlite3/throttle_check.txt), [`raw/w3_kprof/kprof_throttle.tsv`](raw/w3_kprof/kprof_throttle.tsv)).
  - Read-only arena/THP/`wf_grow` probe (`buster-wf-cc-probe`): **8/8 `PASS`** `.o` SHA-256 identity vs stock on both `THP=on` and `THP=off` ([`raw/w3_probe/parity_sha256.tsv`](raw/w3_probe/parity_sha256.tsv)).

---

## Executive Summary & Decision Gate

1. **Cold vs Warm Reconciliation (`7f176179`):**
   - `sqlite3.c` (`9,507,037 B`): cold fresh-process = **`8.459 ms` (`1.124 GB/s`)**, **`46.043 M` total cycles** (`43.099 M` u + `2.944 M` k, IPC `2.28`, `637.3 K` branch misses = **`16.31 M` cyc @ 25.6 cyc/misp = 37.9% of user cycles**). Warm `--perf-stages` ref = `8.044 ms` / `42.778 M` cyc (`SUM_STAGES = 42.934 M`, `+0.37%`). The cold penalty is **`+3.265 M` total (`+2.944 M` kernel + `+0.321 M` cold user)**.
   - `raddbg_main.c` (`2,883,547` tokens): cold fresh-process = **`34.274 ms`**, **`182.321 M` total cycles** (`157.311 M` u + `25.010 M` k, IPC `3.07`, `1,215.0 K` branch misses = `31.10 M` cyc). Warm `--perf-stages` ref = `28.189 ms` / `152.381 M` cyc (`SUM_STAGES = 149.320 M`, `-2.01%`). The cold penalty is **`+29.94 M` total (`+25.010 M` kernel + `+4.930 M` cold user)** — explained directly by **10 `wf_grow_*_cold` overflows** (`10.97 MiB` = 6 THPs in `grow_slab`, `4.35 MiB` `memmove` copies) that warm `--perf-stages` skips after iteration 0!
2. **Part 1 (`FUNC_BODY` Post-18-PR Ceiling):**
   - **Code-size saturation:** `.text.wf_hot_be` (`10,371 B`, 4 fns) + `.text.wf_warm_be` (`26,214 B`, 40 fns) = **`36,585 B` (`35.7 KiB`) > Zen 5's `32 KiB` L1I**. Meanwhile `.text.unlikely.` (`102–141 KB` active across 81–110 cold C17 escape helpers) STILL drives **`43.6%` (`sqlite3`), `48.4%` (`raddbg`), `46.9%` (`lnk`), `48.9%` (`radbin`), `46.8%` (`musl1336`)** of `FUNC_BODY` IBS fetch latency (`26/40` L2 misses on `sqlite3`, `9/10` on `raddbg`, `38/51` on `musl1336`).
   - **Top post-`#5274`/`#5275` fetch-latency offenders:** `wf_lower_local_decl_loop_cold` (`9,182 B`, `.text.unlikely.`, **`#1` on `raddbg` `9.70%`, `lnk` `7.92%`, `radbin` `8.42%`**), `wf_eval_call_reg_warm` (`6,047 B`, `.text.wf_warm_be`, **`#2` on `raddbg` `6.11%` / `2.44 M` cyc**), and `wf_emit_call_full_cold` (`5,356 B`, `.text.unlikely.`, **`#1` on `sqlite3` `5.23%`, `#3` on `raddbg` `5.16%`**).
   - **`#5217` Path A (`expr_io[]`) FAILS the `>= 1.0 M` gate:** Actual `eng.expr_io[0..5]` memory instructions (`VA 0x5d9880..0x5d98af`, 94 insns across `wf_eval_expr` + 8 wrappers) cost only **`0.385 M` cyc on `sqlite3`** and **`0.678 M` cyc on `raddbg`** with **`0` L1D cache misses across all 6 corpora**! The 8 wrappers' real cost (`1.50 M` self `sqlite3`, `3.42 M` self `raddbg`, `13.75%` `sqlite3` FB fetch lat) is their **`7,552 B` L1I footprint** — inlining them would bloat `.text.wf_hot_be` by `+73%` and regress L1I.
   - **Why `sqlite3` `FUNC_BODY` has no easy `> 3 M` escape windfall:** `71.6%` of `FUNC_BODY` zero-skid LBR branch misses (`~260 K` of `363 K`, `~6.7 M` cyc @ 25.6 cyc/misp) sit inside the 4 `.text.wf_hot_be` functions, while `.text.unlikely.` is only `7.69%` (`1.54 M`) of `FUNC_BODY` cycles.
3. **Part 2 (`FILE_SCOPE` on `raddbg`, `lnk`, `radbin`, `sqlite3`):**
   - On `raddbg` (`16.28 M` warm / `18.75 M` cold DWARF incl `memmove` & `emit_inlines`), **`58%` (`~10.9 M`) is static initializers**: `wf_init_global_step_cold` (`4.16 M` self / `10.75 M` incl), `wf_init_flat_struct_array_avx512` (`3.10 M` self; `53.6%` = `1.66 M` in AVX-512 enum/bitfield loop `L14450–14613` incl `0.66 M` on `_mm512_reduce_or_epi64` at `L14574`; `21.8%` = `0.68 M` scalar `|` fallback), and **`#5371` 3–4 B flat-struct `memmove` = `1.081 M` cyc** (`0.771 M` at `wf_init_flat_2d_struct_array_cold:15447` + `0.310 M` at `wf_init_flat_struct_array_avx512:14779`).
   - Two major non-Zydis `FILE_SCOPE` pools also clear `1.0 M` on `raddbg`: **`wf_member_insert` (`1.735 M` self, `0.978 M` on `L846` alone from 512 KiB `eng->members` random hash-probe misses)** and **`wf_inl_store_body` `memmove` (`1.010 M` on `raddbg`, `0.362 M` `lnk`, `0.300 M` `radbin`)**.
4. **Part 3 (Post-`#5304` + `#5247` Cold `KERNEL` & THP Map):**
   - Post-`#5304` verified: `raddbg` is down to **23 smaps / 22 vmstat THPs** (`radbin`/`lnk` = 12 THPs).
   - **`#5279` quantified directly:**
     - `hot_slab` `do_huge_pmd_wp_page` read-before-write COW double-fault STILL costs **`0.928 M` k on `raddbg`**, `0.500 M` `lnk`, `0.466 M` `radbin`, `0.420 M` `musl1336`, `0.187 M` `sqlite3`, `0.158 M` `lua33`, `0.132 M` `shell`.
     - `xm` missing `MADV_NOHUGEPAGE` STILL wastes 1 full 2 MiB THP (`UNADVISED_WASTE`: `0.6%` fill on `musl1336`, `2.7%` on `lua33`).
     - `raddbg` STILL triggers **10 `wf_grow_*_cold` overflows** (`10.97 MiB` = 6 THPs in `grow_slab`, 6th THP at `8.4%` fill; `4.35 MiB` abandoned copies; true live anon RSS is `~33.7 MiB` = 17 THPs vs `46.0 MiB` = 23 THPs allocated!).
   - **`#5349` (`MEDIUM_UNIT` `stdio_med`):** `0.690 M` k (`50.1%` of `1.377 M` total, `82` minor faults) with `204,139 B` (`199 KiB`) free tail in `vfs_slab_2m` after compile — worth `~0.15–0.25 M` (`11–18%`) on small/medium TUs, `0.00 M` on headline corpora.
5. **Honest Projection vs `2.0 GB/s` (`<= 25.7 M` cyc on `sqlite3.c`):**
   - V3.5-C's admitted targets deliver **`-1.9 to -3.4 M` cyc on `sqlite3.c`** (`1.17–1.21 GB/s`) and **`-11.6 to -17.0 M` cyc on `raddbg`** (`31.1–32.1 ms`, `-6.4% to -9.3%` wall).
   - Combined with floor-bounded V3.5-A (`-2.7 to -3.9 M`) and V3.5-B (`-1.0 to -2.0 M`), `sqlite3.c` reaches **`36.7–40.4 M` cyc (`1.28–1.41 GB/s`)**, leaving an honest **`11.0–14.7 M` cyc residual gap** vs `2.0 GB/s` (`25.7 M`). Even at `#5483`'s full A/B gates (`-5.0 M` + `-3.0 M`) + C upper bound (`-3.4 M`), `sqlite3.c` reaches **`34.6 M` cyc (`1.49 GB/s`)** — still **`8.9 M` cyc short of `2.0 GB/s`**. Reaching `>= 2.0 GB/s` requires breaking the scalar `FUNC_BODY` branch-mispredict floor (`~9.3 M` cyc of mispredicts) alongside `LEX`, `PP`, and `INTERN`.

---

## Baseline Cold vs Warm Reconciliation (`buster@7f176179`)

Sources: [`raw/w1_stat/`](raw/w1_stat/), [`raw/w1_perf_stages_5tu.txt`](raw/w1_perf_stages_5tu.txt), [`out/part3_corpora_kernel_7f17.tsv`](out/part3_corpora_kernel_7f17.tsv).

| Corpus | `init_class` | Cold wall (ms) | Cold `cyc:u` (M) | Cold `cyc:k` (M) | Cold total (M) | Cold IPC | Cold bmiss (K) | `L1I ms` (K) | `minflt` | THPs (`smaps` / `vmstat`) | Warm `--perf-stages` ref / `FUNC_BODY` / `FILE_SCOPE` (M) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `sqlite3` | `large4m+large_single+direct_elf` | `8.459` (`1.124 GB/s`) | `43.099` | `2.944` | `46.043` | `2.28` | `637.3` | `269.5` | `287` | `6` / `5.0` | `42.778` / `20.444` (`20.006` cold) / `1.749` |
| `shell` | `large_single+direct_elf` | `3.258` | `15.218` | `1.973` | `17.191` | `2.34` | `210.2` | `134.9` | `169` | `5` / `4.4` | `14.704` / `5.966` / `0.670` |
| `raddbg` | `unity+direct_elf` | `34.274` | `157.311` | `25.010` | `182.321` | `3.07` | `1215.0` | `1038.0` | `1087` | `23` / `22.0` | `152.381` / `55.359` (`52.571` cold) / `16.284` (`18.75` cold DWARF) |
| `radbin` | `unity+direct_elf` | `9.152` | `41.779` | `7.865` | `49.644` | `2.87` | `424.1` | `369.7` | `294` | `12` / `12.0` | `42.067` / `12.044` (`11.581` cold) / `3.264` |
| `lnk` | `unity+direct_elf` | `11.689` | `55.085` | `8.492` | `63.577` | `2.69` | `614.9` | `528.0` | `303` | `12` / `12.0` | `54.511` / `21.540` (`20.315` cold) / `3.737` |
| `lua33` | `batch` | `7.849` | `39.202` | `3.771` | `42.973` | `2.41` | `518.9` | `380.7` | `457` | `8` / `8.0` | (batch) cold `FUNC_BODY = 8.593` |
| `musl1336` | `batch` | `25.123` | `111.777` | `26.264` | `138.041` | `2.70` | `1041.4` | `1346.6` | `672` | `14` / `14.0` | (batch) cold `FUNC_BODY = 21.103` |
| `stdio_med` | `medium` | `0.281` | `0.688` | `0.690` | `1.377` | `2.33` | `6.5` | `10.3` | `82` | `1` / `1.0` | `MEDIUM_UNIT` (`50.1%` kernel) |

---

## Part 1 — Post-18-PR `FUNC_BODY` Section Split, Top-25 Hot/Cold-Escape Ranking, & `#5217` `expr_io[]` Traffic

### 1.1 ELF Section Fetch-Latency & Cycle Split across 6 Corpora

Source: [`out/part1_section_fetch_summary.tsv`](out/part1_section_fetch_summary.tsv).

| Corpus | Section | Active Fns | Active Code (B) | `cyc:u` (M) | `% FB cyc` | IBS `IcMiss` (%) | IBS `OCMiss` (%) | IBS `L2Miss` | IBS `FetchLat` (%) | LBR `bmiss` (%) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | `.text.wf_hot_be` | `4` | `10,371` | `12.723` | `63.60%` | `17.61%` | `33.29%` | `3` | **`14.43%`** | **`71.57%`** |
| | `.text.wf_warm_be` | `39` | `25,927` | `5.641` | `28.20%` | `44.01%` | `44.65%` | `11` | **`40.53%`** | `22.25%` |
| | `.text.unlikely.` | `98` | `122,909` | `1.538` | `7.69%` | `36.91%` | `21.28%` | **`26`** | **`43.63%`** | `5.64%` |
| **`raddbg`** | `.text.wf_hot_be` | `4` | `10,371` | `21.723` | `41.32%` | `15.80%` | `24.10%` | `0` | **`12.68%`** | **`55.07%`** |
| | `.text.wf_warm_be` | `40` | `26,214` | `16.192` | `30.80%` | `37.08%` | `38.76%` | `1` | **`36.26%`** | `27.76%` |
| | `.text.unlikely.` | `110` | `140,802` | `13.771` | `26.20%` | `44.47%` | `35.38%` | **`9`** | **`48.35%`** | `16.16%` |
| **`lnk`** | `hot_be` / `warm_be` / `unlikely` | `4`/`40`/`110` | `10.4`/`26.2`/`138.1 KB` | `9.00`/`6.55`/`4.45` | `44.3`/`32.3`/`21.9%` | `15.3`/`39.8`/`42.1%` | `25.0`/`38.5`/`34.6%` | `0`/`0`/`4` | **`12.7` / `37.1` / `46.9%`** | `56.3`/`26.9`/`15.7%` |
| **`radbin`** | `hot_be` / `warm_be` / `unlikely` | `4`/`40`/`103` | `10.4`/`26.2`/`135.5 KB` | `5.00`/`3.75`/`2.67` | `43.2`/`32.4`/`23.1%` | `14.4`/`38.7`/`44.8%` | `25.1`/`38.3`/`34.9%` | `0`/`0`/`6` | **`12.5` / `36.7` / `48.9%`** | `55.8`/`28.0`/`15.1%` |
| **`lua33`** | `hot_be` / `warm_be` / `unlikely` | `4`/`40`/`81` | `10.4`/`26.2`/`102.3 KB` | `4.54`/`2.12`/`1.76` | `52.8`/`24.6`/`20.5%` | `18.8`/`39.7`/`38.3%` | `33.2`/`39.2`/`25.3%` | `2`/`9`/`11` | **`16.6` / `39.0` / `41.1%`** | `62.4`/`21.0`/`15.3%` |
| **`musl1336`** | `hot_be` / `warm_be` / `unlikely` | `4`/`39`/`110` | `10.4`/`25.9`/`136.9 KB` | `8.44`/`4.67`/`7.73` | `40.0`/`22.1`/`36.6%` | `23.3`/`32.4`/`41.7%` | `29.4`/`31.7`/`37.1%` | `1`/`11`/**`38`** | **`21.0` / `29.6` / `46.8%`** | `52.8`/`21.3`/`25.0%` |

### 1.2 Top-15 `FUNC_BODY` Cold/Warm Fetch-Latency Offenders (`sqlite3` vs `raddbg`; full Top-25 in `out/part1_*_fb_top25_*.tsv`)

Full Top-25 rankings by cycles, IBS fetch latency, and zero-skid LBR branch misses for all 6 corpora are stored in [`out/part1_sqlite3_fb_top25_by_cyc.tsv`](out/part1_sqlite3_fb_top25_by_cyc.tsv), [`out/part1_sqlite3_fb_top25_by_fetchlat.tsv`](out/part1_sqlite3_fb_top25_by_fetchlat.tsv), [`out/part1_sqlite3_fb_top25_by_bmiss.tsv`](out/part1_sqlite3_fb_top25_by_bmiss.tsv), and corresponding files for `raddbg`, `lnk`, `radbin`, `lua33`, `musl1336`, plus zero-skid LBR PC rankings in [`out/part1_sqlite3_lbr_bmiss_sites.tsv`](out/part1_sqlite3_lbr_bmiss_sites.tsv) and [`out/part1_raddbg_lbr_bmiss_sites.tsv`](out/part1_raddbg_lbr_bmiss_sites.tsv).

| Rank (by `raddbg` lat) | Symbol | Section | Size (B) | `raddbg` Lat% / Cyc (M) | `sqlite3` Lat% / Cyc (M) | `lnk` Lat% | `radbin` Lat% | `musl` Lat% / Cyc (M) |
|---:|---|---|---:|---:|---:|---:|---:|---:|
| 1 | `wf_lower_local_decl_loop_cold` | `.text.unlikely.` | `9,182` | **`9.70%`** / `1.10` | `3.51%` / `0.07` | **`7.92%`** | **`8.42%`** | `4.17%` / `0.34` |
| 2 | `wf_eval_call_reg_warm` (`#5274`) | `.text.wf_warm_be` | `6,047` | **`6.11%`** / `2.44` | `0.15%` / `0.00` | **`5.58%`** | **`5.60%`** | `0.40%` / `0.04` |
| 3 | `wf_emit_call_full_cold` | `.text.unlikely.` | `5,356` | **`5.16%`** / `1.22` | **`5.23%`** / `0.25` | `4.66%` | `4.35%` | `3.73%` / `0.25` |
| 4 | `wf_eval_expr` | `.text.wf_hot_be` | `4,328` | `5.15%` / `15.86` | `4.12%` / `7.37` | `4.07%` | `4.71%` | `8.08%` / `5.54` |
| 5 | `wf_lower_function_body_fast` | `.text.wf_hot_be` | `2,606` | `3.78%` / `3.56` | `3.66%` / `3.29` | `3.90%` | `3.21%` | `5.20%` / `1.68` |
| 6 | `wf_eval_call_multi_cold` | `.text.wf_warm_be` | `975` | `3.46%` / `0.64` | `1.91%` / `0.28` | `1.70%` | `2.38%` | `1.12%` / `0.15` |
| 7 | `wf_stmt_ctrl_warm` | `.text.wf_warm_be` | `1,709` | `3.07%` / `0.80` | `3.99%` / `0.33` | `2.93%` | `3.25%` | `2.34%` / `0.31` |
| 8 | `wf_infer_expr_type_cold` | `.text.unlikely.` | `7,347` | `2.72%` / `0.72` | `1.12%` / `0.02` | `3.27%` | `3.23%` | `2.07%` / `0.13` |
| 9 | `wf_expr_binop_io_cold` | `.text.wf_warm_be` | `1,550` | `2.56%` / `1.07` | `2.86%` / `0.29` | `2.67%` | `3.66%` | `2.46%` / `0.37` |
| 10 | `wf_stmt_local_decl_warm` | `.text.wf_warm_be` | `1,749` | `2.56%` / `2.09` | `2.40%` / `0.87` | `3.01%` | `3.53%` | `2.48%` / `0.48` |
| 11 | `wf_init_local_mem_cold` | `.text.unlikely.` | `9,398` | `2.27%` / `1.15` | `0.64%` / `0.01` | `1.62%` | `1.54%` | `2.35%` / `0.23` |
| 12 | `wf_expr_postfix_slow_io_cold` | `.text.wf_warm_be` | `2,108` | `2.03%` / `0.54` | `3.21%` / `0.42` | `2.08%` | `2.52%` | `1.42%` / `0.25` |
| 13 | `wf_parse_type_impl` | `.text.unlikely.` | `3,333` | `1.94%` / `0.98` | `2.26%` / `0.15` | `2.47%` | `2.01%` | `3.65%` / **`2.45`** |
| 14 | `wf_emit_binop_slow` | `.text.unlikely.` | `3,904` | `1.38%` / `0.25` | `2.46%` / `0.11` | `2.11%` | `2.18%` | `1.88%` / `0.20` |

### 1.3 `#5217` Path A: `wf_expr_*_io_cold` Wrappers & `eng.expr_io[0..5]` Memory Traffic

Exact VA range verified from disassembly: `eng.expr_io[0..5]` = `0x5d9880..0x5d98af` (`46` insns in `wf_eval_expr` + `48` insns across 8 wrappers = `94` insns; plus `84` `%rsp` stack-spill insns in `wf_eval_expr`). Source: [`out/part1_expr_io_5217.tsv`](out/part1_expr_io_5217.tsv).

| Corpus | All 8 Wrappers (`7,552 B`) Self Cyc (M) | Wrappers DWARF Incl (M) | Wrappers FB Fetch Lat% / IcMiss% | `expr_io[]` Insn Cyc (M) (`caller` + `wrappers`) | `expr_io[]` IBS DC Misses | `wf_eval_expr` `%rsp` Spill Cyc (M) (`84` insns) | `%rsp` IBS DC Misses |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `1.495` | `3.355` | **`13.75%`** / `15.12%` | **`0.385`** (`0.251` + `0.134`) | **`0`** | `0.683` | `1` |
| `raddbg` | `3.415` | `14.556` | **`9.43%`** / `9.73%` | **`0.678`** (`0.386` + `0.292`) | **`0`** | `1.361` | `6` |
| `lnk` | `1.411` | `4.068` | `10.62%` / `11.28%` | **`0.311`** (`0.188` + `0.122`) | **`0`** | `0.613` | `1` |
| `radbin` | `0.894` | `2.346` | `11.64%` / `12.18%` | **`0.162`** (`0.087` + `0.075`) | **`0`** | `0.332` | `0` |
| `lua33` | `0.590` | — | `13.48%` / `13.28%` | **`0.153`** (`0.093` + `0.060`) | **`0`** | `0.275` | `0` |
| `musl1336` | `1.491` | — | `9.32%` / `10.25%` | **`0.321`** (`0.168` + `0.153`) | **`0`** | `0.559` | `3` |

**Verdict on `#5217` Path A:** `expr_io[]` stays hot in L1D (`0` DC misses everywhere) and costs `< 0.7 M` cycles even on `raddbg` (`0.385 M` on `sqlite3`). Do **not** inline the `7,552 B` wrappers into `wf_eval_expr`.

---

## Part 2 — `FILE_SCOPE` Cycle Decomposition (`raddbg`, `lnk`, `radbin`, `sqlite3`)

Sources: [`out/part2_dwarf_fs_summary.tsv`](out/part2_dwarf_fs_summary.tsv), [`out/part2_raddbg_filescope_syms.tsv`](out/part2_raddbg_filescope_syms.tsv), [`out/part2_raddbg_flat_struct_ranges.tsv`](out/part2_raddbg_flat_struct_ranges.tsv), [`out/part2_raddbg_dwarf_mem_callers.tsv`](out/part2_raddbg_dwarf_mem_callers.tsv), [`out/part2_raddbg_filescope_lines.tsv`](out/part2_raddbg_filescope_lines.tsv), and `out/annotate_raddbg_*.txt`.

### 2.1 Bucket Summary (DWARF Call-Graph + Direct `memmove` Caller Attribution)

| `FILE_SCOPE` Bucket | `raddbg` (M cyc) | `lnk` (M cyc) | `radbin` (M cyc) | `sqlite3` (M cyc) | Key Symbols & Line Ranges |
|---|---:|---:|---:|---:|---|
| **1a. `#5234` 1D flat-struct AVX-512** | **`3.104`** self (`2.42` in-FS DWARF) | `0.00` | `0.00` | `0.00` | `wf_init_flat_struct_array_avx512` (`L14450–14613`: `1.66 M` incl `0.66 M` on `_mm512_reduce_or_epi64` at `L14574`; `L14615–14736` scalar `\|`: `0.68 M`; `L14184–14344` validate: `0.38 M`) |
| **1b. `#5234` 2D flat-struct & flat-int** | `0.24` | `0.00` | `0.00` | `0.00` | `wf_init_flat_int_array_avx512` (`0.20 M`), `wf_init_flat_2d_struct_array_cold` (`0.04 M` self) |
| **1c. Other global/nested initializers** | **`6.73`** (`6.38` + `0.35` mem) | `0.28` | `0.41` | `0.13` | `wf_init_global_step_cold` (`4.16 M` self / `10.75 M` incl; `L15688–15760` scalar burst + `L1124/1131` `wf_type_byte_size_fast` `0.30 M`), `wf_eval_global_scalar_cold` (`0.38 M`) |
| **2. `#5371` 3–4 B flat-struct `memmove`** | **`1.081`** (`0.771` 2D + `0.310` 1D) | `0.00` | `0.00` | `0.00` | Variable-length `memcpy(dp, &r0, stride)` -> `call memmove` at `L15447` (`0.771 M`) and `L14779` (`0.310 M`) |
| **3. Struct / Enum / Typedef parsing** | **`3.36`** (`3.26` + `0.09` `memcmp`) | `1.53` | `1.26` | `0.34` | **`wf_member_insert` (`1.735 M` `raddbg` [`0.978 M` on `L846` 512 KiB hash probe], `0.35 M` `lnk`, `0.23 M` `radbin`, `0.15 M` `sqlite3`)**, `wf_eval_const_expr_cold` (`0.99 M`), `wf_parse_struct_body_cold` (`0.89 M`), `wf_skip_attr_cold` (`0.48 M` + `0.09 M` `memcmp`), `wf_lower_typedef_cold` (`0.29 M`), `wf_parse_enum_body_cold` (`0.12 M`) |
| **4. Function proto & inline deferral** | **`5.13`** (`4.05` + `1.08` mem) | `3.04` | `2.12` | `1.37` | `wf_lower_tile` (`1.41 M` `raddbg`, `0.96 M` `lnk`, `0.82 M` `radbin`, `0.68 M` `sqlite3`), **`wf_inl_store_body` `memmove` (`1.01 M` `raddbg`, `0.36 M` `lnk`, `0.30 M` `radbin`)**, `wf_emit_referenced_inlines_cold` (`0.80 M` `raddbg`, `0.43 M` `lnk`), `wf_parse_fn_params_cold` (`0.58 M` `raddbg`, `0.45 M` `lnk`, `0.42 M` `sqlite3`) |
| **Warm `--perf-stages` `FILE_SCOPE` ref** | **`16.284`** (`89.13 M` insns) | **`3.737`** | **`3.264`** | **`1.749`** | Cold DWARF includes `memmove` + `wf_emit_referenced_inlines_cold` self + `wf_grow_*` |

---

## Part 3 — Post-`#5304` + `#5247` Cold `KERNEL` (`cycles:k`) & Arena THP Footprint Map

Sources: [`out/part3_corpora_kernel_7f17.tsv`](out/part3_corpora_kernel_7f17.tsv), [`out/part3_clear_page_callers_7f17.tsv`](out/part3_clear_page_callers_7f17.tsv), [`out/part3_thps_7f17.tsv`](out/part3_thps_7f17.tsv), [`out/part3_grows_7f17.tsv`](out/part3_grows_7f17.tsv), [`out/part3_medium_unit_meta_7f17.tsv`](out/part3_medium_unit_meta_7f17.tsv).

### 3.1 Kernel Cycle Decomposition (`THP=on`) & THP-Off Delta across All 8 Workloads

| Corpus | `cyc:k` on (M) | `clear_page` (M / %) | `clear_page` THP anon (M) | **`#5279` `do_huge_pmd_wp_page` (M)** | `VFS` (M / %) | `filemap` fault (M) | `mmap/munmap` (M) | `anon_on` / `anon_off` (MiB) | `THPs` (`smaps`) | `wf_grow` cnt | `cyc:k` THP=off (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `2.944` | `0.585` (`19.9%`) | `0.331` | **`0.187`** | `0.558` (`18.9%`) | `0.491` | `0.180` | `12.48` / `7.57` | `6` | `0` | `5.405` |
| `shell` | `1.973` | `0.318` (`16.1%`) | `0.142` | **`0.132`** | `0.364` (`18.5%`) | `0.101` | `0.203` | `10.47` / `5.71` | `5` | `0` | `4.289` |
| `raddbg` | `25.010` | **`7.523`** (`30.1%`) | `5.795` | **`0.928`** | `5.370` (`21.5%`) | `3.754` | `0.673` | `47.55` / `37.86` | **`23`** | **`10`** | `35.687` |
| `radbin` | `7.865` | `1.889` (`24.0%`) | `1.313` | **`0.466`** | `2.284` (`29.0%`) | `0.293` | `0.374` | `24.93` / `18.28` | `12` | `0` | `15.256` |
| `lnk` | `8.492` | `2.049` (`24.1%`) | `1.433` | **`0.500`** | `2.562` (`30.2%`) | `0.341` | `0.281` | `24.91` / `19.71` | `12` | `0` | `16.985` |
| `lua33` | `3.771` | `0.797` (`21.1%`) | `0.546` | **`0.158`** | `0.703` (`18.6%`) | `0.070` | `0.311` | `17.60` / `7.62` | `8` | `0` | `6.050` |
| `musl1336` | `26.264` | `3.083` (`11.7%`) | `2.495` | **`0.420`** | **`9.783`** (`37.3%`) | `0.000` | `0.202` | `30.47` / `22.59` | `14` | `0` | `30.655` |
| `stdio_med` | `0.690` | `0.127` (`18.4%`) | `0.085` | `0.000` | `0.072` (`10.5%`) | `0.001` | `0.102` | `2.57` / `1.27` | `1` | `0` | `1.344` |

### 3.2 Exact Accounting of `raddbg`'s 23 THPs & 10 `wf_grow_*_cold` Overflows

- **23 THPs (`46.0 MiB` AnonHugePages):** `hot_slab` (3 THPs: `100%, 100%, 93.2%`), `work_slab` (1 THP: `78.1%`), `dense_slab` (3 THPs: `78.1%, 78.9%, 62.7%`), `slab/data_sec` (1 THP: `87.9%`), `slab/raw_byte_buf` (1 THP: `60.5%`), `slab/inl_data` (5 THPs post-`#5304`: `100%, 100%, 100%, 49.8%` for `inl_tok_d` + `96.7%` at `+16 MiB` for `inl_tok_k`), `src_arena` (3 THPs: `100%, 100%, 70.7%`), **`grow_slab` (6 THPs: `78.5%, 80.7%, 70.3%, 31.8%, 65.4%, 8.4%` — 6th THP has only `43/512` nonzero 4K pages!)**.
- **10 `wf_grow_*_cold` overflows (0 on all other 7 corpora):** `macro_tables`, `ident_tables`, `lazy_toks`, `str_pool` (4× over-grown: `393 KB -> 1.57 MB` vs peak `464 KB`!), `pp_toks`, `data_relocs`, `structs`, `fn_sigs`, `relocs` (4× over-grown: `24.6 K -> 98.3 K` vs peak `34.6 K`!), `struct_fields`. Total allocated in `grow_slab` = **`10.97 MiB`**, total copied via `memmove` = **`4.35 MiB`** (`~0.77 M` user `memmove` cycles + abandoned pre-grow pages). Subtracting the `4.15 MiB` abandoned copies from `anon_off = 37.86 MiB` leaves a true live anonymous working set of **`~33.7 MiB` (`17` THPs)** — meaning right-sizing `raddbg` (without bloating `radbin`/`lnk`'s 12 THPs!) can cleanly reclaim **3–4 THPs (`~0.9–1.2 M` k `clear_page_erms`) + `0.77 M` cold user `memmove`**.
- **Wasted `UNADVISED` & low-fill THPs on batch corpora:** `xm` lacks `MADV_NOHUGEPAGE`, wasting 1 full 2 MiB THP on `musl1336` (`3/512` nonzero 4K = **`0.6%` fill**) and `lua33` (`14/512` = **`2.7%` fill**). `lua33` also has 3 low-fill THPs in `pre_pool` (`15.0%`) and `hdr_pool` (`21.5%`, `15.8%`).

---

## Unified Post-`7f176179` Remaining `>= 1.0 M`-Cycle Target Ledger

**Strict Falsifiable Entry Rule (per `#5483` reviews #4 & #5):** A target enters the build ledger only with (1) a named mechanism tied to `7f176179` code/data, (2) a strictly bounded **removable** cycle share (not raw symbol total) of `>= 1.0 M` cycles on at least one corpus (`sqlite3`, `raddbg`, or `musl1336`), (3) single owning stage (zero double-counting), (4) LBR/IBS mispredicts removed priced at `25.6 cyc/misp`, and (5) explicit `.text.wf_hot_be` / `.text.wf_warm_be` byte budget.

### Admitted Targets (`>= 1.0 M` Removable)

| ID | Owning Stage | Target & Concrete Mechanism | Removable `sqlite3` (M) | Removable `raddbg` (M) | Removable `musl1336` (M) | LBR/IBS Mispredicts Removed | Hot/Warm Code Byte Budget |
|---|---|---|---:|---:|---:|---|---|
| **C1** | `KERNEL` (+ cold `grow` u) | **`#5279` + `raddbg` `grow_slab` + `xm NOHUGEPAGE`:** (a) write-before-read `hot_slab` (`do_huge_pmd_wp_page`: `-0.93 M` raddbg, `-0.19 M` sqlite3, `-0.42 M` musl, `-0.50 M` lnk, `-0.47 M` radbin); (b) eliminate `raddbg`'s 10 `wf_grow` overflows (`-3..4` THPs = `-0.9..1.2 M` k + `-0.77 M` cold u `memmove`, using 1.5–2× growth / size-gated unity sizing so `radbin`/`lnk` stay at 12 THPs); (c) `MADV_NOHUGEPAGE` on `xm` (`-0.25..0.35 M` k on `musl`/`lua33`). | `0.19` | **`2.6–2.9`** (`1.8–2.1` k + `0.77` u) | `0.7–0.8` | `< 1 K` | `0 B` (`hot_be` / `warm_be`) |
| **C2** | `FILE_SCOPE` | **`#5371` 3–4 B flat-struct `memcpy` -> fixed-width stores:** replace variable `stride` `memcpy` -> `call memmove` at `c_wavefront_lower.c:14779` (`0.310 M`) and `L15447` (`0.771 M`) using 4 B / 2+1 B stores with `+8 B` `data_sec` tail pad. | `0.00` | **`1.0–1.1`** | `0.00` | `2–4 K` (`~0.08 M`) | `0 B` (`.text`/`.text.unlikely.`) |
| **C3** | `FILE_SCOPE` | **`#5234` Static Initializer Expansion:** eliminate per-row `_mm512_reduce_or_epi64` (`0.66 M` at `L14574`) & scalar gathers in `wf_init_flat_struct_array_avx512` (`3.10 M` self), accelerate `\|` bitmask fallback (`0.68 M`), and handle nested/pointer Zydis tables in `wf_init_global_step_cold` (`4.16 M` self / `10.75 M` incl). | `0.05` | **`2.5–3.8`** | `0.05` | `3–6 K` (`~0.1 M`) | `0 B` |
| **C4** | `FILE_SCOPE` | **Lazy `wf_member_insert` + `wf_inl_store_body` copy reduction:** populate 512 KiB `eng->members` lazily per `struct_id` on first lookup (`1.74 M` self on `raddbg`, `0.98 M` on `L846`; `0.35 M` `lnk`) + fuse/reduce `wf_inl_store_body` `memmove` (`1.01 M` `raddbg`, `0.36 M` `lnk`). | `0.10` | **`1.5–2.2`** | `0.15` | `2–4 K` | `0 B` |
| **C5** | `FUNC_BODY` | **Post-`#5274`/`#5275` L1I & Cold-Escape Diet:** shrink `.text.wf_hot_be + .text.wf_warm_be` from `36.6 KB` -> `<= 28 KB` (outline cold arms of `6.0 KB` `wf_eval_call_reg_warm` -> `< 1.8 KB` and warm `io`/stmt helpers) + split fast arms out of `wf_lower_local_decl_loop_cold` (`9.2 KB`, `#1` fetch lat on `raddbg`/`lnk`/`radbin`) and `wf_emit_call_full_cold` (`5.4 KB`, `#1` on `sqlite3`). | **`0.6–1.1`** | **`2.5–4.0`** | **`1.0–1.5`** | `5–15 K` `sqlite3` (`0.1–0.4 M`); `30–60 K` `raddbg` (`0.8–1.5 M`) | **`0 B` `hot_be`; `-6..-10 KB` `warm_be`** (net `<= 28 KB`) |
| **C6** | `FUNC_BODY` | **Hot-Loop Branch-Mispredict Reduction (`wf_eval_expr` + `wf_lower_function_body_fast` + `wf_eval_direct_call_hot`):** target the `71.6%` (`~260 K`, `~6.7 M` cyc) of `sqlite3` `FUNC_BODY` LBR mispredicts (`L18164`, `L9836`, `L9841`, `L10024`, `L9864`, `L7441`) via pre-classified stmt/atom dispatch tags & branchless operand lowering. | **`1.0–2.0`** | **`1.5–3.0`** | `0.6–1.2` | **`40–75 K` `sqlite3` (`1.0–1.9 M`); `60–115 K` `raddbg` (`1.5–2.9 M`)** | `<= +512 B` in `.text.wf_hot_be` (`<= 11 KB` cap) |
| **C7** | `KERNEL` | **Batch VFS Reduction (`musl1336` `9.78 M` k = `37.3%`):** reduce `openat`/dentry/dir-probe syscall count across 1,336 TUs (and 1,004 `raddbg` headers, `5.37 M` k). | `0.00` | `0.5–1.0` | **`1.0–2.0`** | `0` | `0 B` |
| **SUM** | **V3.5-C Admitted (`C1–C6`, excl. batch-only C7 on single-TU)** | | **`1.9–3.4 M`** | **`11.6–17.0 M`** (`12.1–18.0 M` w/ C7) | **`3.5–5.7 M`** | `45–90 K` `sqlite3`; `95–185 K` `raddbg` | **`hot+warm <= 28.5 KB`** |

### Rejected / Below-Threshold Candidates (Falsified by Measurements)

| ID | Candidate | Measured Cost on `7f176179` | Why Rejected from `>= 1.0 M` Ledger |
|---|---|---|---|
| **R1** | `#5217` Path A (`expr_io[]` memory traffic in 8 `wf_expr_*_io_cold` wrappers) | `0.385 M` `sqlite3` / `0.678 M` `raddbg`, **`0` L1D misses** across all 6 corpora | `< 1.0 M` everywhere; inlining `7,552 B` of wrappers into `wf_eval_expr` bloats `.text.wf_hot_be` by `+73%` and regresses L1I. Address wrapper footprint via **C5** instead. |
| **R2** | `#5349` `MEDIUM_UNIT` `vfs_slab` `204 KiB` tail reuse for `eng->slab` | `0.690 M` k on `stdio_med` (`0.15–0.25 M` removable = `11–18%` of `stdio_med`) | `0.00 M` on all 7 headline corpora (none use `MEDIUM_UNIT`). Good small-TU polish item, not a `>= 1.0 M` ledger entry. |
| **R3** | `wf_skip_attr_cold` + `memcmp` | `0.58 M` `raddbg`, `0.49 M` `lnk`, `0.52 M` `radbin`, `0.10 M` `sqlite3` | `< 1.0 M` total (`~0.3–0.4 M` removable). |

---

## Combined `sqlite3` GB/s & `raddbg` ms Projection (Cold Fresh-Process)

Note: `V3.5-A` and `V3.5-B` have not yet posted final receipts on `#5483`; both `#5483` Comment #5's recorded-floor bounds and `#5483`'s issue gate numbers are shown side-by-side.

| Scenario | `sqlite3.c` Savings (M) | `sqlite3.c` Cold Total (M) | `sqlite3.c` Wall / GB/s | Gap vs `2.0 GB/s` (`25.7 M`) | `raddbg` Savings (M) | `raddbg` Cold Total (M) | `raddbg` Wall (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`7f176179` Cold Baseline** | `0.0` | `46.04` (`43.10u + 2.94k`) | `8.46 ms` / **`1.124 GB/s`** | `20.34 M` | `0.0` | `182.32` (`157.31u + 25.01k`) | **`34.27 ms`** |
| **V3.5-C Admitted (`C1–C6`) Alone** | `1.9–3.4` | `42.6–44.1` | `7.83–8.11 ms` / **`1.17–1.21 GB/s`** | `16.9–18.4 M` | **`11.6–17.0`** | `165.3–170.7` | **`31.1–32.1 ms`** (`-6.4%..-9.3%`) |
| **V3.5-C + Realistic Floor-Bounded A (`2.7–3.9 M`) & B (`1.0–2.0 M`)** | `5.6–9.3` | `36.7–40.4` | `6.75–7.43 ms` / **`1.28–1.41 GB/s`** | **`11.0–14.7 M`** | `18.6–31.0` | `151.3–163.7` | **`28.4–30.8 ms`** (`-10%..-17%`) |
| **V3.5-C Upper (`3.4 M`) + Full Issue Gates A (`5.0 M`) + B (`3.0 M`)** | `11.4` | `34.6` | `6.36 ms` / **`1.49 GB/s`** | **`8.9 M`** | `37.0` | `145.3` | **`27.3 ms`** (`-20.3%`) |

---

## Artifact Layout

- [`provenance.txt`](provenance.txt) — host, kernel, Clang, binary SHA-256s, counter running-share & throttle audit, host-load disclosure.
- [`SHA256SUMS`](SHA256SUMS) — SHA-256 manifest of all files in this measurement record.
- [`raw/code_identity.txt`](raw/code_identity.txt) — `.init`/`.plt`/`.text`/`.fini` byte-identity verification (`buster-wf-cc` vs `buster-wf-cc-g`).
- [`raw/w1_perf_stages_5tu.txt`](raw/w1_perf_stages_5tu.txt), [`raw/w1_stat/`](raw/w1_stat/) — warm `--perf-stages 5` + cold 100.00%-running-share `perf stat -j`, `parrun` wall medians, and `/proc/vmstat` THP deltas across all 8 workloads.
- [`raw/w2/`](raw/w2/) — per-corpus `throttle_check.txt` (`48/48` `THROTTLE=0`) and pre-run `load.txt`.
- [`raw/w3_kprof/`](raw/w3_kprof/), [`raw/w3_probe/`](raw/w3_probe/) — `kprof_throttle.tsv` (`13/13` `THROTTLE=0`), `THP=off` `perf stat -j` & walls, `cycles:k` top symbols & folded callchains, `parity_sha256.tsv` (`8/8` `PASS`), and per-corpus arena `meta`/`grows`/`thps`/`smaps`.
- [`out/`](out/) — all extracted Part 1 (`part1_*`), Part 2 (`part2_*`, `annotate_*`), and Part 3 (`part3_*`) TSVs and zero-skid LBR mispredict tables.
- [`scripts/`](scripts/) — exact build, capture, probe, and Python analysis scripts.

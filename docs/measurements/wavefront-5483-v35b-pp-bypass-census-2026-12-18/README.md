# Wavefront `#5483` Census V3.5-B: Macro-Free Span PP Zero-Copy Bypass & `LEX→INTERN→PP` Round-Trip Census

**Issue:** [buster14a/buster#5483](https://github.com/buster14a/buster/issues/5483) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)) — measurement-only pre-build census **V3.5-B** (also empirically tests [#5222](https://github.com/buster14a/buster/issues/5222) unconsumed PP-window reuse and [#5371](https://github.com/buster14a/buster/issues/5371) `shift=15` unity `T1M` control).  
**Baseline:** clean `buster14a/buster` `origin/main` commit `7f1761797f1a376b64c110ab54564ecd5de44624` (**ZERO production edits** to `buster14a/buster`).  
**Host & Hygiene:** `benchpress` (AMD Ryzen 7 9700X, kernel `6.18.50-2-lts`, Clang `23.1.4`, `perf 7.2.9-1`), CPU 2 pinned (`taskset -c 2`), SMT sibling `cpu10` offline (`0`), `performance` governor, per-command `exclusive.sh`, `<= 4` PMCs/pass, **`54/54` `perf stat -j` JSON files (`216/216` events) at `100.00%` running share**, **`60/60` `perf record` captures with `PERF_RECORD_THROTTLE=0`**, **`1,374/1,374` exact `.o` SHA-256 parity** vs stock across all 7 canonical corpora (`sqlite3`, `shell`, `Lua 33`, `musl 1,336`, `radbin`, `lnk`, `raddbg`) for Part 1 and all 3 Part 3 counterfactuals.

---

## Executive Verdict: **UNCONDITIONAL `NO-GO`** (V3.5-B and `#5222`)

| Criterion | Required GO Gate | Measured Ceiling / Result | Outcome |
| :--- | :--- | :--- | :--- |
| `sqlite3.c` `PP` cycle savings | `>= 3.0 M` cyc | Hard `(a)+(b)` ceiling **`0.541 M`** cyc (`0.280 M` zero-skid IBS Op); entire `wf_pp_expand_raw_to_tile` is `1.632 M` | **FAIL (`5.5×` short)** |
| `raddbg` `PP` cycle savings | `>= 10.0 M` cyc | Hard `(a)+(b)` ceiling **`1.482 M`** cyc (`1.029 M` zero-skid IBS Op); entire `wf_pp_expand_raw_to_tile` is `4.103 M` | **FAIL (`6.7×` short)** |
| Full-tile (`49,152`-tok) zero-copy bypass (`p1_inplace`) | Win without `#5319` OC regression | **Regresses 3/3 pads:** `sqlite3` **`+0.60%`** (`+0.113 M` PP, `+50 K` OC_MISS, `+49.2 K` L1D); `raddbg` **`+0.62%`** (`+0.251 M` PP, `+30.5 K` L1D) | **FAIL (net slower)** |
| `#5222` unconsumed 64-tok window reuse (`p2_5222`) | Net cycle / wall win | **Regresses 3/3 pads:** `sqlite3` **`+0.67%`** (`+0.207 M` PP, `+9.27 K` bmiss); `raddbg` **`+0.33%`** (`+0.542 M` PP, `+27.05 K` bmiss) | **FAIL (net slower)** |
| Combined (`p3_combined`) | Net cycle / wall win | **Regresses 3/3 pads:** `sqlite3` **`+0.78%`** (`+0.277 M` PP); `raddbg` **`+0.41%`** (`+0.393 M` PP) | **FAIL (net slower)** |

**Why V3.5-B fails structurally on Zen 5:**
1. **Zero full-tile macro-free coverage:** Strictly macro-free full (`49,152`-token) tiles are **`0.00%`** on all 6 non-trivial corpora (`sqlite3` `0/14`, `shell` `0/5`, `lua` `0/36`, `radbin` `0/20`, `lnk` `0/23`, `raddbg` `0/68` PP-bearing tiles — `5` tiles have `0` PP rounds because they are pure `pp_spill` drains). Even allowing Tag 2/3 single-token macros in place (`inplace_tag23`), only `raddbg` (`16.98%`, `11` Zydis static-table tiles) and tiny `musl` files (`13.62%`) yield full-tile coverage; `sqlite3` remains `0.00%`.
2. **Literal copying is nearly free on Zen 5:** Although `81.9%` (`sqlite3`) / `60.0%` (`raddbg`) of raw input tokens are literal copies and stock speculatively writes `2.39×` / `3.55×` as many 64-token SIMD lanes (`4.26 M` wasted lanes on `raddbg`), the ENTIRE 5×64 B speculative AVX-512 copy (`0x4b0508..0x4b0552`) + `wf_pp_detach_tail_cold` costs only **`0.099 M` cyc (`1.99%` of `PP`, `0.113 M` IBS Op)** on `sqlite3` and **`0.474 M` cyc (`2.13%` of `PP`, `0.434 M` IBS Op)** on `raddbg`. Stock's branchless 64-token copy takes ~3–4 pipelined AVX-512 cycles in L1/L2 write buffers; replacing it with `#5222`'s conditional window-reuse logic adds `+9.27 K` / `+27.05 K` branch misses (`~19 cyc/bmiss`) and `+0.53 M` / `+1.69 M` instructions, regressing both `PP` cycles and cold wall.
3. **Token-stream round-trip `L2DC` (`0x0864`) is tiny relative to hash tables:** `alt_* -> tile->*` scanning/copying inside `wf_pp_expand_raw_to_tile` causes only **`2.17 K` `L2DC`** (`sqlite3`) and **`7.12 K` `L2DC`** (`raddbg`), versus **`28.99 K`** (`13.4×`) and **`121.88 K`** (`17.1×`) in unavoidable `INTERN` hash tables (`T1S`/`T1M`/`T1L`/`L2`).
4. **Where `PP`'s `4.99 M` / `22.26 M` cycles actually live:** **`70.3%` (`3.506 M`) on `sqlite3` and `84.6%` (`18.825 M`) on `raddbg`** are inside Bucket `(d)`: lazy first-use macro body parsing (`wf_pp_parse_macro_body_cold`, proven via DWARF CG to be called from `wf_pp_get_macro` inside `wf_pp_exec_mac_soa`), template compilation (`wf_pp_compile_tmpl_complex_cold` + `wf_pp_compile_tmpl_cold`), SoA macro execution & arg collection (`wf_pp_exec_mac_soa`, `wf_pp_collect_args_soa`, `wf_pp_exec_tmpl_slow_cold`, `wf_pp_expand_stream_cold`), and Tag 7/8 bursts/patching.

---

## Part 1 — Passive Macro-Free Granularity, Literal-Copy & `#5222` Census (`1,374/1,374` `.o` Parity)

Full tables: [`results/tsvs/summary_part1_granularity_and_5222.tsv`](results/tsvs/summary_part1_granularity_and_5222.tsv), [`results/tsvs/summary_part1_run_lengths.tsv`](results/tsvs/summary_part1_run_lengths.tsv), and raw per-corpus dumps in [`results/part1_probe/`](results/part1_probe/).  
Parity receipt: `1,373/1,374` matched [`results/ref_objects.sha256`](results/ref_objects.sha256) directly; `lnk.o` expands `__TIME__` (`dyn=4`) and verified byte-identical back-to-back within the same wall second (`t0=t1=1797628070`, SHA-256 `69db0da3fbcb3c440dab2899496cffba6e8dcbaad40c3087e2d316ad1ce29e1b`, [`results/part1_probe/lnk_same_sec_parity.txt`](results/part1_probe/lnk_same_sec_parity.txt)).

### 1A. Macro-Free Token Share by Granularity (`zero_mac` / `inplace_tag23` %) & Tile Coverage

| Corpus | Raw Toks | Out Toks | `64`-tok % (zmac / inp) | `256`-tok % (zmac / inp) | `1,024`-tok % (zmac / inp) | `4,096`-tok % (zmac / inp) | Round % (zmac / inp) | `49,152`-tok Tile % (zmac / inp) | Tiles (zmac / inp / total) | Max Run (zmac / inp) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 671,574 | 715,104 | 18.62 / 38.10 | 6.37 / 11.46 | 4.34 / 6.50 | 2.76 / 4.73 | 2.48 / 4.45 | **0.00 / 0.00** | 0 / 0 / 14 | 5,139 / 5,139 |
| `shell` | 163,711 | 202,276 | 39.88 / 62.63 | 16.26 / 39.31 | 5.63 / 16.04 | 4.37 / 8.80 | 4.37 / 5.80 | **0.00 / 0.00** | 0 / 0 / 5 | 2,976 / 3,719 |
| `lua` (33) | 150,368 | 554,920 | 14.36 / 17.67 | 4.73 / 6.28 | 3.75 / 4.96 | 3.75 / 4.96 | 3.74 / 4.95 | **0.00 / 0.00** | 0 / 0 / 36 | 454 / 520 |
| `musl` (1,336) | 771,613 | 2,283,497 | 61.31 / 75.80 | 48.82 / 64.49 | 44.89 / 59.26 | 43.99 / 58.29 | 43.46 / 57.76 | **13.43 / 13.62** | 244 / 286 / 1,531 | 26,730 / 26,730 |
| `radbin` | 564,772 | 1,026,425 | 20.01 / 28.31 | 8.07 / 13.67 | 4.60 / 7.96 | 4.10 / 7.28 | 4.10 / 7.14 | **0.00 / 0.00** | 0 / 0 / 20 | 3,844 / 3,844 |
| `lnk` | 717,153 | 1,177,746 | 19.50 / 28.64 | 6.40 / 12.24 | 3.67 / 7.56 | 3.35 / 6.77 | 3.31 / 6.61 | **0.00 / 0.00** | 0 / 0 / 23 | 3,844 / 3,844 |
| `raddbg` | 2,880,213 | 4,750,515 | 11.38 / 34.36 | 4.64 / 26.52 | 2.53 / 23.60 | 1.57 / 22.34 | 1.29 / 20.30 | **0.00 / 16.98** | 5* / 16 / 73 | 10,805 / 48,170 |

*\*On `raddbg`, all `5` `tiles_zmac` have `0` PP rounds (`tile_rounds_hist r0=5`, pure `pp_spill` drains, `0` raw tokens); the `11` non-spill `inplace_tag23` tiles (`489,001` raw toks / `584,592` round toks) are Zydis static lookup tables.*  
*Why `fill==0` zero-copy pointer-swap saves ~0%: inter-tile `rem_lower` carry-over (`25,837` toks `sqlite3`, `654,904` `raddbg`) + mid-tile `#define`/`#include` round breaks (`864` rounds on `sqlite3`, `2,599` on `raddbg`) leave only `2/864` (`sqlite3`) and `4/2,599` (`raddbg`) rounds with `tile->fill == 0` — pure swap saves literally **4 tokens** (`0.0001%–0.0006%`).*

### 1B. Literal-Copy Share, `#5222` Over-Copying, and Deferred-Macro Double-Copy

| Corpus | Lit Committed (`%` raw / `%` raw out) | Fast 64-tok Wins (`clean` / `tag23` / `hard_exit`) | Spec 64-tok Slots (`×raw` / `×lit`) | `#5222` Wasted Suffix / 64-Lanes | `#5222` Re-enter Same Win % | `#5222` Recopied Toks | Deferred Detach Double-Copy Toks | Inter-Tile Carry (`rem_lower`) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 550,225 (81.9% / 79.8%) | 20,590 (2,973 / 2,823 / 14,794) | 1,317,760 (1.96× / 2.39×) | 696,129 / 713,801 | 96.24% | 589,566 | 53,372 (4 calls) | 25,837 |
| `shell` | 149,306 (91.2% / 75.0%) | 5,367 (1,691 / 668 / 3,008) | 343,488 (2.10× / 2.30×) | 140,836 / 156,632 | 96.74% | 128,204 | 0 (0 calls) | 3,274 |
| `lua` | 100,925 (67.1% / 39.2%) | 5,898 (674 / 156 / 5,068) | 377,472 (2.51× / 3.74×) | 245,249 / 257,063 | 98.15% | 217,314 | 20,399 | 0 |
| `musl` | 471,802 (61.1% / 68.6%) | 22,090 (11,604 / 3,485 / 7,001) | 1,413,760 (1.83× / 3.00×) | 242,623 / 377,209 | 98.86% | 216,760 | 116,944 | 33,271 |
| `radbin` | 470,387 (83.3% / 50.0%) | 21,737 (2,983 / 1,065 / 17,689) | 1,391,168 (2.46× / 2.96×) | 805,994 / 849,542 | 98.22% | 727,603 | 85,085 | 74,571 |
| `lnk` | 610,705 (85.2% / 54.2%) | 25,864 (3,744 / 1,505 / 20,615) | 1,655,296 (2.31× / 2.71×) | 928,996 / 968,999 | 97.97% | 829,650 | 728 | 50,962 |
| `raddbg` | 1,727,320 (60.0% / 46.4%) | 95,894 (7,822 / 11,120 / 76,952) | 6,137,216 (2.13× / 3.55×) | 4,178,144 / 4,259,054 | 98.19% | 3,817,154 | 483,234 (12 calls) | 654,904 |

---

## Part 2 — Uninstrumented `PP` & `INTERN` Hardware Profile (`100.00%` Running, `0` Throttles)

Full tables: [`results/tsvs/summary_part2_stats_and_hot_symbols.tsv`](results/tsvs/summary_part2_stats_and_hot_symbols.tsv), [`results/tsvs/summary_part2_pp_5bucket_and_l2dc.tsv`](results/tsvs/summary_part2_pp_5bucket_and_l2dc.tsv), raw JSONs/stages in [`results/part2_stats/`](results/part2_stats/), and `perf report` / `perf annotate` / DWARF CG / LBR / IBS Op receipts in [`results/part2_records/`](results/part2_records/).

### 2A. Authoritative Stage Baselines (`--perf-stages 5` on `buster-wf-stock`)

| Corpus | `LEX` Cyc / BM / L1D | `INTERN` Cyc / BM / L1D | `PP` Cyc / Insns / BM / L1D / OC_MISS / FE / BE | `STRUCT` Cyc |
| :--- | :--- | :--- | :--- | ---: |
| `sqlite3` | 9.557 M / 127.3 K / 112.3 K | 3.615 M / 32.9 K / 153.3 K | **4.990 M** / 10.163 M / **65.82 K** / 157.34 K / 0.671 M / 16.64 M / 6.96 M | 0.303 M |
| `shell` | 4.630 M / 60.9 K / 65.0 K | 1.221 M / 12.4 K / 36.2 K | **1.467 M** / 3.474 M / **18.72 K** / 41.82 K / 0.245 M / 5.29 M / 1.68 M | 0.087 M |
| `radbin` | 9.447 M / 116.8 K / 191.3 K | 5.656 M / 62.5 K / 234.4 K | **9.777 M** / 30.834 M / **95.40 K** / 237.75 K / 1.318 M / 27.86 M / 13.50 M | 0.434 M |
| `lnk` | 9.864 M / 120.2 K / 204.2 K | 6.276 M / 67.9 K / 299.2 K | **10.038 M** / 29.988 M / **107.45 K** / 260.76 K / 1.343 M / 29.69 M / 13.27 M | 0.498 M |
| `raddbg` | 25.905 M / 218.8 K / 551.7 K | 20.594 M / 143.1 K / 921.3 K | **22.263 M** / 71.882 M / **193.85 K** / 801.62 K / 2.480 M / 55.58 M / 40.83 M | 2.005 M |

### 2B. Exact 5-Bucket `(a)–(e)` `PP` Decomposition (`perf record` + PC-exact `perf annotate` + Zero-Skid IBS Op & LBR + DWARF CG)

| Bucket (Stage Owner) | `sqlite3` Cyc (`%` PP) | `sqlite3` IBS Op | `sqlite3` BM / L1D / L2DC | `raddbg` Cyc (`%` PP) | `raddbg` IBS Op | `raddbg` BM / L1D / L2DC |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| **(a) Scan chunks / `vpcmpeqb` + `m_left` check** (`WF_STG_PP`) | **0.442 M** (8.85%) | 0.167 M | 5.53 K / 20.15 K / 1.71 K | **1.008 M** (4.53%) | 0.596 M | 9.71 K / 50.37 K / 4.56 K |
| **(b) Literal 64-tok copy (incl. all `#5222`) + detach** (`WF_STG_PP`) | **0.099 M** (1.99%) | 0.113 M | 1.59 K / 7.86 K / 0.46 K | **0.474 M** (2.13%) | 0.434 M | 3.24 K / 43.58 K / 2.56 K |
| **Combined `(a)+(b)` V3.5-B Hard Ceiling** (`WF_STG_PP`) | **0.541 M** (10.84%) | **0.280 M** | **7.12 K** / 28.01 K / **2.17 K** | **1.482 M** (6.66%) | **1.029 M** | **12.95 K** / 93.96 K / **7.12 K** |
| **(c) Fast Tag 2/3 + Tag 1/4/5/6 flat dispatch** (`WF_STG_PP`) | 0.943 M (18.89%) | 0.443 M | 17.13 K / 46.84 K / 3.15 K | 1.956 M (8.79%) | 1.179 M | 13.91 K / 125.54 K / 5.27 K |
| **(d) Tag 7/8, `xlist`, SoA exec/args, lazy parse + tmpl** (`WF_STG_PP`) | **3.506 M** (70.27%) | — | **41.57 K** / 82.49 K / 10.36 K | **18.825 M** (84.56%) | — | **166.99 K** / 582.13 K / 50.77 K |
| **Total `WF_STG_PP`** (`--perf-stages 5`) | **4.990 M** (100.0%) | — | **65.82 K** / 157.34 K / 15.68 K | **22.263 M** (100.0%) | — | **193.85 K** / 801.62 K / 63.17 K |
| **(e) Directives, `#if` eval, `#include`, inactive warp** (`WF_STG_LEX`) | 3.744 M (75.0% of PP) | — | 53.87 K / 25.45 K / 17.97 K | 7.860 M (35.3% of PP) | — | 80.55 K / 94.02 K / 35.11 K |

*Key zero-skid LBR branch-miss sites inside `wf_pp_expand_raw_to_tile` (`results/part2_records/lbr_ibs_*/lbr_bmiss_by_pc.tsv`):* `switch(tag)` indirect jump `0x4b065b` (`207/363 = 57.0%` mispred on `sqlite3`, `50/323 = 15.5%` on `raddbg`), `(tag-2)<=1` `0x4b0599` (`157/415 = 37.8%` `sqlite3`), `while (m_left != 0u)` `0x4b0556` (`63/85 = 74.1%` `sqlite3`, `43/93 = 46.2%` `raddbg`), and `tag > 7` `0x4b0647` (`20/35 = 57.1%` `sqlite3`, `42/89 = 47.2%` `raddbg`).  
*DWARF CG (`cg_*_inclusive.txt`):* Confirms `wf_pp_parse_macro_body_cold` (`0.600 M` `sqlite3`, `2.625 M` `raddbg`) is invoked lazily via inlined `wf_pp_get_macro -> wf_pp_exec_mac_soa -> wf_pp_phase2_slow_stop_cold -> wf_pp_expand_raw_to_tile` (`~85%` of its samples occur during `WF_STG_PP`, not `#define` parsing).  
*Op-Cache (`report_ocmiss.txt`):* `wf_pp_*` accounts for `13.90%` (`751.4 K`) of `OC_MISS` on `sqlite3` and `15.00%` (`2,596.8 K`) on `raddbg`; `wf_pp_expand_raw_to_tile` itself is only `2.39%` (`129.2 K`) / `1.44%` (`249.3 K`), whereas `wf_pp_compile_tmpl_complex_cold` (`1.95%` / `2.49%`) and `wf_pp_parse_macro_body_cold` (`1.89%` / `1.93%`) dominate `PP` Op-Cache pressure.

### 2C. `L1D` & `L2DC` (`0x0864`) Attribution: Token-Stream Round-Trips vs Hash Tables + `#5371` `shift=15` Control

| Subsystem | `sqlite3` Cyc / L1D / `L2DC` | `raddbg` Cyc / L1D / `L2DC` | `raddbg_shift15` (`2 MiB` `T1M`) Cyc / L1D / `L2DC` |
| :--- | ---: | ---: | ---: |
| `INTERN` hash tables (`T1S`+`T1M`+`T1L`+`L2`+miss) | 2.911 M / 93.98 K / **28.99 K** | 18.062 M / 479.47 K / **121.88 K** | 17.482 M / 650.33 K / 191.70 K (`batch_t1_2w` **-1.244 M** cyc) |
| `INTERN` token-stream scan (`block_scan`+`tile`) | 0.566 M / 26.64 K / **0.92 K** | 1.855 M / 111.89 K / **5.25 K** | 2.086 M / 114.71 K / 4.87 K |
| `PP` `alt_* -> tile->*` scan + 64-tok copy `(a)+(b)` | 0.541 M / 28.01 K / **2.17 K** | 1.482 M / 93.96 K / **7.12 K** | *(entire `raw_expand` unchanged: 4.110 M vs 4.103 M)* |
| `PP` `mac_fast_id` lookups + tag dispatch (`raw_expand`) | 1.092 M / 55.94 K / 3.90 K | 2.621 M / 145.14 K / 6.79 K | *(included in 4.110 M above)* |
| `LEX` (`tile_core` + `tile` + `hex_bytes`) | 3.472 M / 73.67 K / 12.19 K | 13.032 M / 342.48 K / 55.69 K | 13.575 M / 343.69 K / 53.42 K |
| **Total process (`3×4` `perf stat -j`, `100.00%`)** | **43.184 M** / 790.43 K / 133.41 K | **157.196 M** / 4,254.40 K / 618.06 K | **155.677 M** (**-1.519 M** cyc, `BE_STAL` **-19.54 M** slots) |

*Inside `wf_intern_batch_t1_2w`, **`87.1%`** of `raddbg` `L2DC` misses sit directly in the `t1_sets` probe loop (`c_wavefront_intern.c:3042..3060`). Under disposable `BUSTER_WF_T1_UNITY_SHIFT=15u` ([`patches/part2_shift15_control.patch`](patches/part2_shift15_control.patch)), `raddbg` saves **`-1.519 M` user cycles** (`-19.54 M` `BE_STAL` slots) and `radbin` saves **`-0.720 M` user cycles** (`42.096 M -> 41.376 M`) even though a `2 MiB` `T1M` exceeds the `1 MiB` L2, proving `INTERN` is hash-collision/probe bound, not token-stream round-trip bound.*

---

## Part 3 — Full-Tile Zero-Copy Bypass & `#5222` Counterfactuals (`1,374/1,374` `.o` Parity, Zero Sub-Tiling)

Honoring `#5319` and `#5101`, **zero sub-tiling** was introduced (`49,152`-token full tiles preserved). Three disposable arms were patched cleanly ([`patches/part3_*.patch`](patches/)), verified at **`1,374/1,374` exact `.o` SHA-256 parity** vs stock ([`results/part3_cf/*_parity.txt`](results/part3_cf/)), profiled with `--perf-stages 5` + `3×4`-PMC `perf stat` (`100.00%` running share), and benchmarked with 3-placement (`WF_PAD_BYTES={0,1040,2096}`) paired `#5266` after-itself cold wall (`wf_bench --cpu 2 --pair`, `17` reps `sqlite3`, `11` reps `raddbg`/`musl`):

- **`p1_inplace`:** `use_raw = false` (lex/intern directly into `tile->kind/data`, zero-copy macro-free + Tag 2/3 in-place bypass in `wf_pp_expand_tile`, plus smart `detach_pos * 2 < count` prefix-copy + pointer swap to avoid `2×` detach copies and eliminate `raddbg`'s `483 K` deferred double-copy).
- **`p2_5222`:** Stock `use_raw = true` + `#5222` unconsumed 64-token window reuse (`m_left` preserved across dispatches when `in_i < win_end`) + minimal literal-run copy (unconditional 32-tok + rare `>32` tail to avoid `#5101`'s 50/50 `n<=16` branch).
- **`p3_combined`:** `p1_inplace + p2_5222`.

Full table: [`results/tsvs/summary_part3_counterfactuals.tsv`](results/tsvs/summary_part3_counterfactuals.tsv).

| Arm | Corpus | 3-Pad Cold Wall Median (Range across `p0/p1040/p2096`) | `PP` Cyc (`Δ` vs Stock) | `PP` Insns | `PP` BM (`Δ`) | `PP` L1D (`Δ`) | `PP` OC_MISS (`Δ`) | `PP` FE / BE | Total `L2DC` (`Δ`) | Parity |
| :--- | :--- | :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :--- |
| `stock` | `sqlite3` | baseline (`8.382–8.406 ms`) | 4.976 M | 10.163 M | 64.70 K | 158.04 K | 0.668 M | 16.54 / 7.18 M | 133.41 K | ref |
| `p1_inplace` | `sqlite3` | **`+0.60%`** (`+0.40%` / `+0.77%` / `+0.60%`, 3/3 lose) | 5.089 M (`+0.113 M`) | 10.264 M | 66.33 K (`+1.63 K`) | 207.24 K (`+49.2 K`) | 0.718 M (`+50 K`) | 16.57 / 7.62 M | 134.46 K (`+1.05 K`) | 1,374/1,374 |
| `p2_5222` | `sqlite3` | **`+0.67%`** (`+4.62%*` / `+0.67%` / `+0.50%`, 3/3 lose) | 5.183 M (`+0.207 M`) | 10.690 M | 73.97 K (`+9.27 K`) | 156.13 K (`-1.9 K`) | 0.618 M (`-50 K`) | 17.77 / 6.23 M | 132.10 K (`-1.31 K`) | 1,374/1,374 |
| `p3_combined` | `sqlite3` | **`+0.78%`** (`+0.78%` / `+1.71%` / `+0.76%`, 3/3 lose) | 5.253 M (`+0.277 M`) | 10.751 M | 75.05 K (`+10.35 K`) | 206.62 K (`+48.6 K`) | 0.677 M (`+9 K`) | 17.67 / 6.76 M | 133.66 K (`+0.25 K`) | 1,374/1,374 |
| `stock` | `raddbg` | baseline (`33.946–34.039 ms`) | 22.201 M | 71.882 M | 192.34 K | 802.71 K | 2.511 M | 55.04 / 39.91 M | 618.06 K | ref |
| `p1_inplace` | `raddbg` | **`+0.62%`** (`+0.72%` / `+0.43%` / `+0.62%`, 3/3 lose) | 22.452 M (`+0.251 M`) | 71.418 M | 195.49 K (`+3.15 K`) | 833.22 K (`+30.5 K`) | 2.528 M (`+17 K`) | 55.61 / 41.10 M | 625.34 K (`+7.28 K`) | 1,374/1,374 |
| `p2_5222` | `raddbg` | **`+0.33%`** (`+1.70%*` / `+0.19%` / `+0.33%`, 3/3 lose) | 22.743 M (`+0.542 M`) | 73.571 M | 219.39 K (`+27.05 K`) | 798.96 K (`-3.8 K`) | 2.422 M (`-89 K`) | 60.15 / 36.02 M | 618.37 K (`+0.31 K`) | 1,374/1,374 |
| `p3_combined` | `raddbg` | **`+0.41%`** (`+0.41%` / `+0.55%` / `+0.14%`, 3/3 lose) | 22.594 M (`+0.393 M`) | 72.095 M | 221.23 K (`+28.89 K`) | 834.42 K (`+31.7 K`) | 2.473 M (`-38 K`) | 59.85 / 36.13 M | 619.18 K (`+1.12 K`) | 1,374/1,374 |
| `p1_inplace` | `musl` | `-0.22%` (`-0.22%` / `-0.44%` / `+0.64%`, crosses 0) | — | — | — | — | — | — | — | 1,374/1,374 |
| `p2_5222` | `musl` | `+0.20%` (`+0.69%` / `+0.20%` / `-0.08%`, crosses 0) | — | — | — | — | — | — | — | 1,374/1,374 |
| `p3_combined` | `musl` | `-0.13%` (`-0.58%` / `-0.13%` / `+0.60%`, crosses 0) | — | — | — | — | — | — | — | 1,374/1,374 |

*\*Code-placement sensitivity check ([`results/part3_cf/nm_*.txt`](results/part3_cf/)): on `p2_5222` `p0`, `wf_pp_expand_raw_to_tile` grows from `0x9f4` to `0xa52` B, pushing `wf_pp_expand_tile` from `0x4b0d80` to `0x4b0e00` and shifting downstream hot functions by `+0x80` B, producing a `+4.62%` (`sqlite3`) / `+1.70%` (`raddbg`) outlier at `p0`. The 3-placement median (`+0.67%` / `+0.33%`) isolates the true microarchitectural regression (`+0.207 M` / `+0.542 M` `PP` cycles).*

---

## Actionable Pivot for `#5483`

Do **not** invest engineering time in macro-free PP zero-copy bypasses (`V3.5-B`) or `#5222` unconsumed-window carry-over — both are ceiling-blocked (`0.54 M` / `1.48 M` cyc) and empirically regress Zen 5 cold wall across 3/3 code placements. Instead, direct `#5483` PP/INTERN optimization toward the measured hotspots:

1. **Bucket `(d)` Macro Body Parsing, Template Compilation & SoA Expansion (`3.51 M` `sqlite3` / `18.83 M` `raddbg` = `70%–85%` of `WF_STG_PP`):**
   - `wf_pp_parse_macro_body_cold` (`0.60 M` `sqlite3` / `2.63 M` `raddbg`) + `wf_pp_compile_tmpl_complex_cold` (`0.44 M` / `2.09 M`) + `wf_pp_compile_tmpl_cold` (`0.24 M` / `0.41 M`) together consume **`1.28 M` (`sqlite3`) / `5.13 M` (`raddbg`)** cycles and are the #1/#2 `PP` Op-Cache miss sources (`3.84%` / `4.42%` of total process `OC_MISS`).
   - `wf_pp_exec_mac_soa` + `wf_pp_collect_args_soa` + `wf_pp_exec_tmpl_slow_cold` + `wf_pp_expand_stream_cold` + `wf_pp_tag7_burst_cold` + `wf_pp_tag8_patch_fast` consume **`1.08 M` (`sqlite3`) / `7.20 M` (`raddbg`)**.
2. **`#5371` `BUSTER_WF_T1_UNITY_SHIFT=15u` (`2 MiB` unity `T1M`):** Confirmed **`-1.519 M` user cycles** (`-19.54 M` `BE_STAL`) on `raddbg` and **`-0.720 M`** on `radbin` on clean `7f176179`.
3. **Bucket `(e)` Directives & Inactive-`#if` Warp (under `WF_STG_LEX`, `3.74 M` `sqlite3` / `7.86 M` `raddbg`):** `wf_warp_inactive_if` (`2.12 M` `sqlite3`, `1.59 M` `raddbg`) and `wf_handle_directive` (`0.90 M` / `2.56 M`) dwarf all of `alt_* -> tile->*` copying.

---

## Inventory

- [`ORIGIN_MAIN_SHA`](ORIGIN_MAIN_SHA) & [`results/provenance.txt`](results/provenance.txt) — host, kernel, toolchain, CPU 2 / `cpu10=0` / `performance` governor receipt
- [`results/tsvs/`](results/tsvs/) — all 5 consolidated TSVs (`summary_part1_granularity_and_5222.tsv`, `summary_part1_run_lengths.tsv`, `summary_part2_stats_and_hot_symbols.tsv`, `summary_part2_pp_5bucket_and_l2dc.tsv`, `summary_part3_counterfactuals.tsv`)
- [`results/part1_probe/`](results/part1_probe/) — 7 corpus probe dumps, `probe_objects.sha256` (1,374 units), `lnk_same_sec_parity.txt`
- [`results/part2_stats/`](results/part2_stats/) — `--perf-stages 5` outputs + `54/54` `perf stat -j` JSONs (`100.00%` running share)
- [`results/part2_records/`](results/part2_records/) — `report_*.txt`, `*.throttle` (`60/60 == 0`), `*.meta`, key `ann_*.txt`, DWARF `cg_*_inclusive.txt`, and zero-skid `lbr_ibs_*` captures
- [`results/part3_cf/`](results/part3_cf/) — `1,374/1,374` parity receipts, `--perf-stages` / `perf stat` JSONs, `nm` page-offset tables, and all 27 3-placement paired `wf_bench` logs
- [`scripts/`](scripts/) & [`patches/`](patches/) — reproducible probe injector, benchmark runners, and clean unified diffs for `shift=15` and `p1`/`p2`/`p3`
- [`SHA256SUMS`](SHA256SUMS) — SHA-256 manifest of every file in this record

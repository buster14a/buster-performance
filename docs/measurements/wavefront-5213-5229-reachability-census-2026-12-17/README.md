# Wavefront `#5213` & `#5229` Pre-Build Reachability & Pre-Lex Skip Census (Ryzen 7 9700X)

Measurement-only pre-build census for:
- **[buster14a/buster#5213](https://github.com/buster14a/buster/issues/5213)** — *Pre-lex AVX-512 skip of unreferenced `static` / `static inline` bodies (0C, standard `.o` contract)*
- **[buster14a/buster#5229](https://github.com/buster14a/buster/issues/5229)** — *Lower only link-reachable functions for closed executables from `main`*

Measured on **stock `main` commit `e994f0063e567c44ce8ab0da8df041ca8ed90134`** (`Merge pull request #5354`) on `benchpress` (AMD Ryzen 7 9700X, pinned to CPU 2 with SMT sibling `cpu10/online=0` untouched, exclusive lock held per individual command via `~/buster-fast-bench/exclusive.sh`, `100.00%` `perf` running share on every hardware measurement, zero production changes to `buster14a/buster`).

---

## Executive Verdicts

| Issue | Decision Gate | Measured Result (9700X, CPU 2) | Verdict |
|---|---|---|---|
| **#5213** (Pre-lex AVX-512 skip of unreferenced `static` / `static inline`, 0C `.o`) | Directive-free unreferenced `static`/`static inline` bodies consume **`>= 5.0%`** of total cold compile cycles on **`>= 2` corpora** net of pre-lex brace-warp cost | **`0 / 7` corpora pass** — even at **zero warp cost** (`buster-wf-stock` on pre-stripped sources), gross warm/cold-user ceiling is `4.93%` / `3.79%` on `radbin`, `3.35%` / `3.89%` on `lnk`, `1.90%` / `1.60%` on `raddbg`, `~1.98%` on `musl1336` batch, and `0.00%` on `sqlite3`, `shell`, `lua33`. Net of measured 9700X pure AVX-512 brace+`#` warp (`Mode 0`, `0.265–1.901 cyc/B`), net savings drop to **`3.61%` (`radbin`), `1.96%` (`lnk`), `0.46%` (`raddbg`), `0.50%` (`musl1336`)**. Adding macro-sound bloom screening (`Mode 1`, `1.35–2.93 cyc/B`) — required because **`94.7%–99.3%`** of referenced deferred RAD bodies see `pp_macro_gen` mutate before use — yields a **`-5.7%` to `-10.5%` net regression**. | **NO-GO** |
| **#5229** (Closed-executable reachability from `main`) | Unreachable functions consume **`>= 15.0%`** of `FUNC_BODY + ENCODE` cycles **AND** **`>= 8.0%`** of total compile cycles on closed executables | **`0 / 6` closed executables pass** — stock `e994f006` unreachable `FB+ENC` / cold-total shares are: `sqlite3+shell` default **`0.04%` / `0.02%`**, `sqlite3+shell` (`-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) **`1.50%` / `0.68%`**, `lua33` **`0.40%` / `0.08%`**, `radbin` **`14.39%` / `4.05%`**, `lnk` **`8.33%` / `3.09%`**, `raddbg` **`2.87%` / `0.97%`**. Independent `clang -O0 -ffunction-sections -fdata-sections -Wl,--gc-sections` cross-check matches `sqlite3+shell` (`6/6`), `sqlite3+shell_nolib` (`110/110`), and `lua33` (`10/10`) identically, and reveals that **~90% of RAD's dead `FB+ENC` is a Wavefront C17 §6.2.2 ¶4–5 bug** (not inheriting `static` from prior `static` prototypes). Once fixed under the standard `.o` contract, true closed-executable dead `.text` is **`<= 1.33%` (`<= 0.7%` cold)** on every executable. | **NO-GO** |

### Bonus Standard-`.o` Correctness + Performance Finding (Zero New Flags)
Our Clang `--gc-sections` cross-check exposed a **C17 §6.2.2 ¶4–5 linkage inheritance bug** in Wavefront `e994f006`: when a function has a prior `static` / `static inline` prototype (`sha256.h`, `sha1.h`, `md5.h`, `bitscan.h`, `memfun.h`, `zydis.c`) and its later definition omits `static`, Wavefront emits it as `STB_GLOBAL` instead of inheriting `STB_LOCAL`, defeating `#5209` lazy static deferral and eagerly lowering `177 KB` (`88.6 K` tokens) of unrolled dead crypto/SIMD subtrees on `radbin` and `lnk`. Recording 1 bit on prior `static` prototypes recovers **`~2.0 M` cyc (`~3.8%` cold) on `radbin`**, **`~1.8 M` cyc (`~2.7%` cold) on `lnk`**, and **`~1.5 M` cyc (`~0.8%` cold) on `raddbg`** under the standard `.o` contract with zero `#5229` link-reachability machinery.

---

## 1. Probe Bit-Identity Verification & Stock Baselines (`e994f006`)

### 1.1 100% SHA-256 `.o` Parity (`raw/probe_parity.txt`, `raw/strip_parity.txt`)
Every instrumented probe run produced **100.0% SHA-256 byte-identical `.o` outputs** vs unmodified stock `buster-wf-cc-stock-fixed` at `e994f006` (using fixed `time()` stamp `1797513126` via `tools/fixed.c` for deterministic `__TIME__` on RAD builds):

| Probe / Verification | Objects Verified | Result |
|---|---:|---|
| `buster-wf-probe-fixed` (single-TU: `sqlite3`, `shell`, `sqlite3_nolib`, `shell_nolib`, `radbin`, `lnk`, `raddbg`) | 7 / 7 | **100% SHA-256 identical** |
| `buster-wf-probe-fixed` (`lua33` pooled batch + `--no-preamble-pool --no-hdr-replay` full) | 66 / 66 | **100% SHA-256 identical** |
| `buster-wf-probe-fixed` (`musl1336` pooled batch + `--no-preamble-pool --no-hdr-replay` full) | 2,672 / 2,672 | **100% SHA-256 identical** |
| `buster-wf-strip-fixed` counterfactual skip (`radbin` 5,024/5,024, `lnk` 4,896/4,896, `raddbg` 4,970/4,970 — both `unemit` & `strict`) | 6 / 6 | **100% SHA-256 identical** |
| `buster-wf-stock` on pre-stripped `musl_never_ref` (20 never-referenced header bodies) | 1,336 / 1,336 | **100% SHA-256 identical** |

### 1.2 Stock 9700X Baselines (`raw/cold_stock_wf_bench.txt`, `raw/perf_stages_stock.txt`, `raw/perf_stages_batch_stock.txt`, `raw/perf_stat_stock_musl1336.txt`)
All runs pinned to CPU 2 (`cpu10/online=0`, `running=100.00%`):

| Corpus | Cold Wall (ms) | Cold `cyc_u` (M) | Cold `cyc_k` (M) | **Cold Total (M)** | Warm `FE` (`LEX+INT+PP+STR+FS`, M) | Warm `FB` (M) | Warm `ENC` (M) | Warm `SUM` (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 34.497 | 162.41 | 24.30 | **186.71** | 88.106 | 58.091 | 4.736 | 152.252 |
| `radbin` | 9.631 | 44.25 | 8.55 | **52.80** | 28.659 | 13.818 | 1.036 | 43.626 |
| `lnk` | 12.125 | 57.09 | 9.18 | **66.27** | 30.943 | 22.977 | 1.617 | 55.733 |
| `sqlite3` | 8.521 | 43.46 | 3.12 | **46.58** | 20.695 | 20.563 | 1.597 | 43.145 |
| `shell` | 3.150 | 15.01 | 1.95 | **16.96** | 7.990 | 5.947 | 0.511 | 14.605 |
| `sqlite3_nolib` | 8.395 | 42.65 | 3.07 | **45.72** | 20.189 | 20.373 | 1.589 | 42.440 |
| `shell_nolib` | 3.140 | 15.05 | 1.96 | **17.01** | 7.944 | 5.883 | 0.505 | 14.481 |
| `lua33` (pooled) | 7.876 | 39.39 | 4.08 | **43.47** | 12.237 | 7.906 | 0.473 | 20.828 |
| `musl1336` (pooled) | 25.317 | 113.84 | 27.59 | **141.43** | 24.888 | 20.013 | 1.915 | 48.774 |

*(Note: `lua33 --no-preamble-pool` warm `FE=18.024M, SUM=26.649M`; `musl1336 --no-preamble-pool` warm `FE=111.388M, SUM=135.977M` — batch preamble pooling already removes 78% of musl's front-end cycles.)*

---

## 2. Part A — `#5213` Census (Unreferenced `static` / `static inline`, 0C Standard `.o`)

### 2.1 Classification, Directive/Brace Blockers & Token/Byte Shares (`raw/summary_5213.tsv`, `raw/census_5213_summary.txt`)

| Corpus | Static Defs (All) | Unref Static (Plain / Inl) | Blocked: Active Dir / Line `#` / Macro-Brace | **Skippable (Dir-Free + Balanced)** | Skippable Bytes (% Lexed) | Raw Toks % | Idents % | Exp Toks % | Strict-Sound (`no #`, `no active mac`) Bytes % | Ref Deferred w/ `mac_gen` Changed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 7,352 | 5,022 (958 / 4,064) | 40 / 0 / 12 | **4,970** (4,055 hdr / 915 `.c`) | 1,216,279 B (**4.51%**) | 7.73% | 7.18% | 7.33% | 793,456 B (2.94%) | **2,200 / 2,324 (94.7%)** |
| `radbin` | 5,685 | 5,070 (1,000 / 4,070) | 46 / 0 / 0 | **5,024** (4,068 hdr / 956 `.c`) | 984,660 B (**23.70%**) | 33.73% | 27.78% | 23.84% | 734,869 B (17.68%) | **611 / 615 (99.3%)** |
| `lnk` | 6,590 | 4,946 (883 / 4,063) | 43 / 0 / 7 | **4,896** (4,042 hdr / 854 `.c`) | 956,139 B (**20.25%**) | 25.70% | 21.22% | 19.45% | 684,677 B (14.50%) | **1,582 / 1,644 (96.2%)** |
| `sqlite3` | 2,334 | 6 (0 / 6) | 3 / 0 / 0 | **3** (3 hdr / 0 `.c`) | 51 B (**0.00%**) | 0.00% | 0.00% | 0.00% | 51 B (0.00%) | 0 / 1 (0.0%) |
| `shell` | 502 | 6 (0 / 6) | 3 / 0 / 0 | **3** (3 hdr / 0 `.c`) | 51 B (**0.00%**) | 0.01% | 0.01% | 0.01% | 51 B (0.00%) | 0 / 0 (—) |
| `lua33` (batch) | 749 | 0 (0 / 0) | 0 / 0 / 0 | **0** | 0 B (**0.00%**) | 0.00% | 0.00% | 0.00% | 0 B (0.00%) | 0 / 19 (0.0%) |
| `musl1336` (batch) | 6,960 | 6,119 (3 / 6,116) | 2 / 442 / 579 | **5,096** (5,095 hdr / 1 `.c`) | 645,641 B (**11.52%**) | 23.18% | 19.70% | 7.90% | 571,322 B (10.19%) | 0 / 441 (0.0%) |
| `musl1336` (full) | 16,837 | 15,537 (1 / 15,536) | 2 / 701 / 4,401 | **10,433** (10,432 hdr / 1 `.c`) | 1,135,068 B (**14.88%**) | 35.41% | 29.19% | 7.09% | 1,003,647 B (13.16%) | 0 / 902 (0.0%) |

Key structural findings:
1. **Where RAD's ~4,060 unreferenced header bodies come from:** Clang's AVX-512 intrinsic headers (`avx512vlintrin.h`: 918 fns / 154 KB; `avx512fintrin.h`: 836 fns / 129 KB; `avx512vlbwintrin.h`: 380 fns / 62 KB; `avx512bwintrin.h`: 239 fns / 38 KB; `avx512vldqintrin.h`: 133 fns / 22 KB) — tiny 1-line `static __inline__` wrappers.
2. **Macro-environment mutation blocks naive raw-span deferral:** On RAD unity builds, **94.7%–99.3%** of *referenced* deferred `static` / `static inline` bodies see `pp_macro_gen` mutate between definition and first use. Deferring raw source bytes without proving zero active macro references at definition time (`STRICT_SOUND`) would silently miscompile unless full macro snapshots were captured per body.
3. **Preamble-pool collision on `musl1336`:** Of `musl1336`'s 66 unique header `static inline` functions (`1,451 KB` across 1,336 TUs), **46 functions (`1,257 KB` of unreferenced instances — `__syscall0..6`, `__alt_socketcall`, `a_cas_p`, `__wake`, etc.) are referenced in some TUs and unreferenced in others**, while only 20 (`1,612 B` of unique source) are never referenced in any TU.
4. **Stock `wf_inl_store_body` is tiny:** Pure `wf_inl_store_body` copy TSC on skippable bodies is only `0.692 M` TSC (`~0.92 M` core cyc) on `raddbg`, `0.358 M` TSC on `radbin`, `0.423 M` TSC on `lnk`, and `0.285 M` TSC on `musl1336`.

### 2.2 9700X AVX-512 Brace-Warp Throughput (`raw/summary_warp_9700x.tsv`, `tools/warp_bench.c`)
Measured on dumped real corpus function bodies with `perf stat -j -r 5 -e cycles:u,instructions:u,branches:u,branch-misses:u` (`pcnt-running=100.00%` on all 22 runs):

| Corpus | Filter | Bodies | Bytes | Mode 0 (Pure Brace+`#` Warp) GB/s | Mode 0 `cyc/B` | Mode 0 IPC | Mode 1 (Brace+`#`+Bloom) GB/s | Mode 1 `cyc/B` | Exact Match |
|---|---|---:|---:|---:|---:|---:|---:|---:|---|
| `raddbg` | `all` | 7,150 | 5,627,139 | 12.28 | **0.463** | 2.77 | 1.93 | **2.929** | 7,150 / 7,150 |
| `raddbg` | `unemit` | 4,970 | 1,216,279 | 19.54 | **0.289** | 4.76 | 2.38 | **2.344** | 4,970 / 4,970 |
| `raddbg` | `hdr` | 4,262 | 762,566 | 21.31 | **0.265** | 5.56 | 4.14 | **1.345** | 4,262 / 4,262 |
| `radbin` | `all` | 5,545 | 2,188,210 | 18.23 | **0.309** | 4.57 | 2.25 | **2.495** | 5,545 / 5,545 |
| `radbin` | `unemit` | 5,024 | 984,660 | 18.71 | **0.301** | 4.90 | 2.65 | **2.099** | 5,024 / 5,024 |
| `lnk` | `all` | 6,436 | 2,812,670 | 17.68 | **0.320** | 4.11 | 1.94 | **2.883** | 6,436 / 6,436 |
| `lnk` | `unemit` | 4,896 | 956,139 | 19.24 | **0.292** | 4.98 | 2.63 | **2.132** | 4,896 / 4,896 |
| `sqlite3` | `all` | 1,871 | 2,213,556 | 16.87 | **0.336** | 3.48 | 2.23 | **2.505** | 1,871 / 1,871 |
| `lua33_batch` | `all` | 746 | 288,167 | 7.99 | **0.696** | 2.79 | 3.01 | **1.893** | 746 / 746 |
| `musl1336_batch` | `all` | 6,354 | 1,073,081 | 2.94 | **1.901** | 2.71 | 2.04 | **2.741** | 5,900 / 6,354 (454 `#` aborts) |
| `musl1336_batch` | `unemit` | 5,527 | 783,003 | 2.49 | **2.231** | 2.72 | 1.84 | **3.004** | 5,085 / 5,527 (442 `#` aborts) |

### 2.3 Counterfactual Zero-Warp-Cost Ceiling vs Net After Warp (`raw/summary_5213_counterfactual.tsv`)
Measured with **unmodified stock `buster-wf-stock` (`--perf-stages 5`) and `buster-wf-cc-stock` (`wf_bench --cpu 2 --reps 9 --perf-reps 5`)** on pre-stripped copies of `radbin`, `lnk`, and `raddbg` (zero lexer overhead, zero warp overhead), plus the exact per-stage breakdown:

| Corpus (`mode`) | Stock Cold (M) | `ΔLEX` (M) | `ΔINTERN` (M) | `ΔPP` (M) | `ΔSTR+FS` (M) | **Gross Warm `SUM` Saved (% Cold)** | Gross Cold `cyc_u` Saved | Mode 0 Warp (All Cand.) | **Net Mode 0 (% Cold)** | Oracle-Only Mode 0 (% Cold) | **Net Mode 1 Bloom (% Cold)** | Gate (`>=5%`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `radbin` (`unemit`) | 52.80 | -0.536 | -1.008 | -0.882 | -0.061 | **2.601 M (4.93%)** | 2.00 M (3.79%) | -0.694 M | **1.907 M (3.61%)** | 4.37% | **-3.00 M (-5.69%)** | **FAIL** |
| `radbin` (`strict`) | 52.80 | -0.365 | -0.694 | -0.370 | -0.105 | **1.583 M (3.00%)** | 1.54 M (2.92%) | -0.694 M | **0.889 M (1.68%)** | 2.58% | **-4.02 M (-7.62%)** | **FAIL** |
| `lnk` (`unemit`) | 66.27 | -0.416 | -0.963 | -0.750 | -0.098 | **2.222 M (3.35%)** | 2.58 M (3.89%) | -0.926 M | **1.296 M (1.96%)** | 2.93% | **-6.13 M (-9.25%)** | **FAIL** |
| `lnk` (`strict`) | 66.27 | -0.241 | -0.652 | -0.338 | -0.129 | **1.404 M (2.12%)** | 1.36 M (2.05%) | -0.926 M | **0.478 M (0.72%)** | 1.82% | **-6.95 M (-10.48%)** | **FAIL** |
| `raddbg` (`unemit`) | 186.71 | -0.589 | -1.331 | -1.194 | -0.202 | **3.546 M (1.90%)** | 2.98 M (1.60%) | -2.689 M | **0.857 M (0.46%)** | 1.71% | **-13.48 M (-7.22%)** | **FAIL** |
| `raddbg` (`strict`) | 186.71 | -0.267 | -0.904 | -0.560 | -0.153 | **2.001 M (1.07%)** | 2.84 M (1.52%) | -2.689 M | **-0.688 M (-0.37%)** | 0.95% | **-15.02 M (-8.05%)** | **FAIL** |
| `musl1336` (batch est.) | 141.43 | -0.524 | -1.110 | -0.738 | -0.423 | **2.796 M (1.98%)** | — | -2.086 M | **0.710 M (0.50%)** | 0.96% | **-0.21 M (-0.15%)** | **FAIL** |
| `sqlite3` / `shell` / `lua33` | 46.6 / 17.0 / 43.5 | 0.00 | 0.00 | 0.00 | 0.00 | **0.000 M (0.00%)** | 0.00 M | — | **0.00%** | 0.00% | **0.00%** | **FAIL** |

**Why raw-token share (`23.7%–33.7%` on `radbin`) shrinks to `< 4.9%` gross cycles:**
1. Wavefront's AVX-512 lexer already scans clean `static inline` bodies at `~0.5 cyc/B` (`radbin` `LEX` only drops `0.536 M` for `985 KB` removed — most of `LEX`'s `9.28 M` is `#include`/`#if`/directive control flow).
2. `INTERN` spends most of its cycles on cold L2/T1L misses and long declarations, whereas `static inline` bodies repeat hot L1/T1S identifiers (`radbin` `INTERN` drops `1.01 M` out of `5.75 M`).
3. `PP` spends most of its cycles on `#include` path resolution, `#if` evaluation, and macro-heavy live code (`skippable` bodies account for only `14.96%` of macro expansions on `radbin` -> `PP` drops `0.88 M` out of `9.89 M`).
4. `FILE_SCOPE` already skips deferred bodies via 1-instruction `rbrace_b0_mask` bitscan (`ΔFILE_SCOPE <= 0.07 M`).

---

## 3. Part B — `#5229` Census (Closed-Executable Reachability from `main`)

### 3.1 Exact Reachability Graph vs Clang `--gc-sections` Cross-Check (`raw/summary_5229.tsv`, `raw/reach_5229_summary.txt`, `raw/clang_gc_oracle.txt`)
Both **Model 1** (exact symbol + `.rela.data` ownership GC, matching `-ffunction-sections -fdata-sections --gc-sections`) and **Model 2** (conservative all-file-scope-`.rela.data`-roots) give virtually identical results (identical on 5 of 6 executables; `3` tiny statics difference on `raddbg`):

| Closed Executable | Stock Lowered Fns (Already Unemit Statics) | Model 1 Unreach Fns (Ext / Stat) | Unreach Body Toks % | Unreach `.text` % | **Unreach `FB+ENC` %** | Stock `FB+ENC` / Cold (M) | **Unreach Saved (M / % Cold)** | **Clang `--gc-sections` Oracle** (Removed Fns / `.text` %) | Gate (`>=15% FB+ENC` & `>=8% Cold`) |
|---|---:|---:|---:|---:|---:|---:|---:|---|---|
| `sqlite3+shell` (default) | 3,148 (12) | 6 (6 / 0) | 0.04% | 0.05% | **0.04%** | 28.62 / 63.54 | 0.012 M (**0.02%**) | **6 / 3,147 (0.19%), `0.04%` `.text`** *(exact 6/6)* | **FAIL** |
| `sqlite3+shell` (`nolib`*) | 3,090 (12) | 110 (96 / 14) | 1.23% | 1.31% | **1.50%** | 28.35 / 62.73 | 0.424 M (**0.68%**) | **110 / 3,089 (3.56%), `1.33%` `.text`** *(exact 96 ext + 14 stat)* | **FAIL** |
| `lua33` | 1,088 (0) | 10 (10 / 0) | 0.62% | 0.53% | **0.40%** | 8.38 / 43.47 | 0.034 M (**0.08%**) | **10 / 1,088 (0.92%), `0.50%` `.text`** *(exact 10/10)* | **FAIL** |
| `radbin` | 662 (5,070) | 57 (26 / 31) | 24.06% | 16.40% | **14.39%** | 14.85 / 52.80 | 2.137 M (**4.05%**) | **7 / 542 (1.29%), `0.90%` `.text`** *(2 ext + 5 loc)* | **FAIL** |
| `lnk` | 1,720 (4,946) | 80 (32 / 48) | 14.94% | 9.67% | **8.33%** | 24.59 / 66.27 | 2.048 M (**3.09%**) | **26 / 1,550 (1.68%), `1.09%` `.text`** *(7 ext + 19 loc)* | **FAIL** |
| `raddbg` | 2,515 (5,022) | 157 (119 / 38) | 3.25% | 2.40% | **2.87%** | 62.83 / 186.71 | 1.803 M (**0.97%**) | **69 / 2,385 (2.89%), `0.39%` `.text`** *(46 ext + 23 loc)* | **FAIL** |

\*`nolib` = `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION` (removes `sqlite3Apis`, the 277-pointer loadable-extension dispatch table that keeps 99.81% of `sqlite3.c` live in default CLI builds).

### 3.2 Why RAD Differs Between Wavefront `e994f006` and Clang `--gc-sections`
On `radbin`, `31` unreachable `static` functions account for **`185,118 B` (`14.57%`)** of `.text` and **`12.14%`** of `FUNC_BODY` (`sha256_process`: 66.3 KB / 38,315 toks; `sha1_process`: 50.3 KB / 26,011 toks; `md5_process_bmi2` + `md5_process`: 37.4 KB / 17,916 toks; `sha256_process_shani` + `sha1_process_shani`: 23.3 KB). They were lowered by stock Wavefront solely because their callers (`sha256_update`/`finish`, `sha1_update`/`finish`, `md5_update`/`finish` in `third_party/martins_hash/*.h`, plus `MemFindNot_*` in `memfun.h`, `bitscan_*` in `bitscan.h`, and `ZydisFormatter*` in `zydis.c`) declare `static inline` / `static` on their **prototype** and omit `static` on their **definition**. Per **ISO C17 §6.2.2 ¶4–5**, those definitions inherit internal linkage (`STB_LOCAL`), which Clang enforces (omitting them at compile time) and Wavefront `e994f006` misses.

---

## 4. Contents & Reproducibility

- `provenance.txt`: Host hardware/OS/kernel, pinned `HEAD` SHA (`e994f0063e567c44ce8ab0da8df041ca8ed90134`), pinned Clang 23.1.4 SHA-256, built binary hashes, and SHA-256 hashes of omitted large raw probe dumps (`p5213/*.tsv`, `p5213/*_bodies.bin`).
- `SHA256SUMS`: Integrity manifest of all committed files in this directory.
- `tools/`: All C analyzers & microbenchmarks (`warp_bench.c`, `analyze_5213.c`, `reach_5229.c`, `c_wavefront_census_probe.h`, `c_wavefront_strip_probe.h`, `fixed.c`), patchers (`apply_probe.py`, `apply_strip.py`), and shell harnesses (`common.sh`, `workloads.sh`, `run_stock_baselines.sh`, `run_ref_objs.sh`, `run_clang_gc_oracle.sh`).
- `patches/`: Exact disposable probe diffs (`probe_census.patch`, `probe_strip.patch`) against `e994f006`.
- `raw/`: Machine-readable summary TSVs (`summary_5213.tsv`, `summary_warp_9700x.tsv`, `summary_5213_counterfactual.tsv`, `summary_5229.tsv`), full text logs, Clang `--gc-sections` logs, skip-span TSVs, and `ref_sha256/` stock `.o` manifests.

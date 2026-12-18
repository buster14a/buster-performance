# Wavefront `#5484` Census V4-A: ZMM-Resident Raw-ASCII `u64` Local Table (`vpcmpeqq`) + Direct-Payload `T1S`/`T1M`

- **Issue:** [buster14a/buster#5484](https://github.com/buster14a/buster/issues/5484) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)), measurement-only pre-build census **V4-A**
- **Baseline:** Clean `buster14a/buster` `origin/main` @ `7f1761797f1a376b64c110ab54564ecd5de44624` (ZERO production edits; exported via `git archive` into disposable workdir on `benchpress`)
- **Host & Hygiene:** AMD Ryzen 7 9700X (`benchpress`, `Linux 6.18.50-2-lts`, `clang 23.1.4`), pinned to CPU 2 (`taskset -c 2`), sibling `cpu10` offline (`0`), `performance` governor, per-command `exclusive.sh`, strictly `<= 4` hardware PMCs per `perf stat` pass (`100.00%` running share across every JSON in Part 2 and Part 3), `PERF_RECORD_THROTTLE=0` across all 21 `perf record` captures, verified 4/4 `AX` sections byte-identical between stock and `-gline-tables-only` (`.text` `1,413,101` B SHA-256 `a02c15d17d917501de5d24e2e1de6ff73f11f3ecc43e14b6a18bf19ec7d044e3`), verified `1,374/1,374` exact `.o` SHA-256 parity across all 7 corpora (including same-second `lnk.o` match).

## Executive Verdict: **NO-GO** (Fails Both GO Gate Criteria)

| GO Gate Criterion | Threshold | Measured Result | Status |
|---|---|---|---|
| **Gate 1 (Capture Share):** ZMM local table (`<= 16` or `<= 32` slots) captures `>= 50%` of `FUNC_BODY` identifier references | `>= 50.0%` | **All `FUNC_BODY` idents (`IDENT+KW`):** `ZMM-16` = `18.16%–44.26%`, `ZMM-32` = `20.13%–45.01%` (**all 7 corpora `< 50%`**; `raddbg = 20.13%`, `sqlite3 = 41.99%`). **Narrow `binds[]`-only (`LocRefs+GFET`):** passes C-style (`69.2%–78.2%`) but **fails all 3 RAD corpora** (`radbin 42.22%`, `lnk 46.65%`, `raddbg 38.07%`) because `26.6%` of RAD local refs are `> 8 B` and `45.5%` of `binds[]` refs are globals/functions/enums/typedefs. | **FAIL** |
| **Gate 2 (Exposed Cycles + Replay):** Collapsing `T1 + binds[] + is_macro_bits + WfUndo` exposes `>= 3.0 M` cyc on `sqlite3.c` / `>= 12.0 M` on `raddbg`, confirmed by 9700X trace replay | `>= 3.0 M` (`sqlite3`) / `>= 12.0 M` (`raddbg`) | **Part 2 silicon ceiling:** `binds[]` (skid-incl.) + `WfUndo` + `is_macro_bits` = **`1.237 M`** (`sqlite3`, `2.85%`) / **`3.339 M`** (`raddbg`, `2.12%`). Adding **100% of TU-wide `T1S`** gives only **`2.877 M`** (`sqlite3`, `< 3.0 M`) / **`6.583 M`** (`raddbg`, `< 12.0 M`). `T1M` (`10.86 M` on `raddbg`) is `99.0%` non-local and **hurt** by direct-payload layout (`2-way -> 1-way` or `4 MiB -> 8 MiB`). **Part 3 9700X trace replay:** EVERY V4-A arm (including branchless parallel CMOV steelman `v4_zmm32_bl`) is **NET SLOWER** than stock: **`+0.97 M` to `+2.14 M` cyc** on `sqlite3_all`, **`+5.57 M` to `+8.64 M` cyc** on `raddbg_all` (`+0.70 M` / `+4.62 M` even on pre-filtered `--val-only`). | **FAIL** |

---

## Part 1 — Passive 7-Corpus `FUNC_BODY` Identifier Census (`1,374/1,374` Exact `.o` Parity)

Exact 100.00% partition of every post-PP identifier-shaped token (`WF_TOK_IDENT + WF_TOK_KW_*`) inside `FUNC_BODY` (`LocAll + KW + Member + GFET + Residual == 100.00%`), plus pre-PP active macro expansions inside `FUNC_BODY`:

| Corpus | Funcs (`Def`) | `FB` Idents | LocAll | LocRef (`<=8B` / `9–16` / `17–24` / `>24`) | KW (`Top-8` / `Top-16`) | Member (`.`/`->`) | GFET (`<=8` / `9–24` / `>24`) | Resid. | Pre-PP Macros (`% pre-PP`) | `ZMM-16` / All | `ZMM-32` / All | `ZMM-32` / Binds |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 2,544 (1) | 178,326 | 49.12% | 44.26% (`42.19` / `2.05` / `0.03` / `0.00`) | 20.57% (`84.4%` / `97.7%`) | 17.65% | 11.95% (`31.6` / `64.0` / `4.4%`) | 0.72% | 25,939 (`12.70%`) | **38.86%** | **41.99%** | 74.71% |
| `shell` | 546 (0) | 44,902 | 50.47% | 45.91% (`45.01` / `0.87` / `0.02` / `0.00`) | 21.65% (`78.6%` / `96.3%`) | 12.53% | 14.61% (`24.9` / `73.9` / `1.1%`) | 0.73% | 3,436 (`7.11%`) | **44.26%** | **45.01%** | 74.38% |
| `lua` | 1,088 (19) | 49,315 | 43.45% | 38.41% (`38.12` / `0.28` / `0.00` / `0.00`) | 20.53% (`77.7%` / `96.2%`) | 18.17% | 16.66% (`41.7` / `58.3` / `0.0%`) | 1.19% | 5,330 (`9.75%`) | **38.12%** | **38.12%** | 69.23% |
| `musl` | 2,934 (912) | 98,439 | 50.21% | 44.85% (`44.22` / `0.63` / `0.00` / `0.00`) | 27.74% (`66.0%` / `86.4%`) | 8.08% | 11.70% (`59.8` / `40.0` / `0.3%`) | 2.27% | 7,390 (`6.98%`) | **42.87%** | **44.22%** | 78.20% |
| `radbin` | 610 (604) | 100,096 | 42.07% | 35.54% (`25.80` / `7.32` / `1.93` / `0.50`) | 17.87% (`82.3%` / `94.5%`) | 13.67% | 25.57% (`37.6` / `54.2` / `8.2%`) | 0.81% | 8,981 (`8.23%`) | **22.67%** | **25.80%** | **42.22%** |
| `lnk` | 1,670 (1,646) | 156,979 | 44.40% | 37.79% (`28.40` / `7.89` / `1.25` / `0.24`) | 16.00% (`80.1%` / `94.6%`) | 15.60% | 23.10% (`36.8` / `52.6` / `10.6%`) | 0.91% | 12,503 (`7.38%`) | **26.32%** | **28.40%** | **46.65%** |
| `raddbg` | 2,465 (2,349) | 457,406 | 32.83% | 27.62% (`20.28` / `5.83` / `1.24` / `0.26`) | 12.13% (`80.3%` / `95.0%`) | **29.29%** | 25.27% (`47.5` / `45.6` / `6.9%`) | 0.48% | 24,893 (`5.16%`) | **18.16%** | **20.13%** | **38.07%** |

### Active `<= 8 B` Local+Param Count CDF (Per-Function Peak Unique; `raddbg` Also Stacked)

| Corpus | Weighting | `<= 8` (`1 ZMM`) | `<= 16` (`2 ZMM`) | `<= 24` (`3 ZMM`) | `<= 32` (`4 ZMM`) | `> 32` | Max Unique / Stacked |
|---|---|---:|---:|---:|---:|---:|---:|
| `sqlite3` | Functions | 86.01% | 96.66% | 99.14% | 99.72% | 0.28% | `49 / 49` |
| `sqlite3` | `FUNC_BODY` Tokens | 42.78% | 69.56% | 83.01% | 93.58% | 6.42% | `49 / 49` |
| `sqlite3` | Dynamic Local Refs | 39.26% | 66.63% | 81.57% | 92.52% | 7.48% | `49 / 49` |
| `musl` | Functions / `FB` Toks / LocRefs | 91.00% / 56.72% / 51.14% | 98.84% / 85.68% / 83.04% | 99.73% / 95.35% / 94.46% | 100.00% / 100.00% / 100.00% | 0.00% | `32 / 32` |
| `radbin` | Functions / `FB` Toks / LocRefs | 87.38% / 33.65% / 29.91% | 95.57% / 45.55% / 44.17% | 98.69% / 74.93% / 71.68% | 99.84% / 89.82% / 89.31% | 0.16% / 10.18% / 10.69% | `33 / 33` |
| `raddbg` | Functions | 88.60% | 97.73% | 99.43% | 99.80% | 0.20% | `36 / 61` |
| `raddbg` | `FUNC_BODY` Tokens | 28.04% | 60.78% | 76.10% | 79.42% | **20.58%** | `36 / 61` |
| `raddbg` | Dynamic Local Refs (Unique) | 31.94% | 65.87% | 83.48% | 88.72% | 11.28% | `36 / 61` |
| `raddbg` | Dynamic Local Refs (Stacked) | 31.35% | 59.04% | 75.43% | 85.45% | **14.55%** | `36 / 61` |

### C17 Soundness & `WfUndo` Counts

- **Macro shadowing:** 100% function-like (`WF_MAC_FUNC`), **0 object-like** across all 7 corpora: `sqlite3` `2 decls / 4 refs`, `shell` `0/0`, `lua` `2/4`, `musl` `0/0`, `radbin` `56/343`, `lnk` `98/383`, **`raddbg` `207 decls / 1,093 refs`**.
- **Inner-block shadowing:** `0` on `sqlite3`/`shell`/`lua`; `9 decls (39 refs)` on `musl`; `154 (450 refs)` on `radbin`; `149 (414 refs)` on `lnk`; **`1,655 decls (1,627 <= 8 B) across 102 funcs (3,983 refs)` on `raddbg`** (RAD `DeferLoop`/`EachIndex`/`Temp` nested scopes). This inflates `raddbg` peak active `<= 8 B` stacked slots from `36` to **`61`**, forcing a C17 soundness check against spilled `<= 8 B` locals before accepting an outer ZMM hit.
- **`WfUndo` pushes/pops on `binds[]` (100% balanced `push == pop` on every corpus):** `sqlite3` `14,874` push/pop + `4,822` lazy struct/proto unwind entries; `raddbg` `29,269` push/pop + `17,847` lazy unwind entries; `musl` `11,321` push/pop + `22,689` lazy unwind entries.

---

## Part 2 — 9700X Cycle, L1D & L2DC Attribution (`-gline-tables-only`, `.text`-Identical)

All 14 `perf stat` JSONs achieved `100.00%` running share (`<= 4` PMCs/pass); all 21 `perf record` captures had `PERF_RECORD_THROTTLE=0` and sample-estimated totals within `<= 1.5%` of `perf stat`. Attribution uses full DWARF inline chains (`llvm-symbolizer --inlines --output-style=JSON`), reporting both strict `eng->binds[id]` load lines and skid-inclusive counts (capturing inlined `wf_bind_is_fast`/`wf_bind_sym_kind` helpers from `c_wavefront_base.h`).

### Cycles (`cycles:u`)

| Corpus | Total Cyc | IPC | `T1S` (`t1s_4w`+miss) | `T1M` (`t1_2w`+miss) | `T1L/L2` | `is_macro_bits` (int+pp) | `binds[]` `FB` (strict / **skid**) | `WfUndo` | **`binds+Undo+mac` (skid)** | **All 4 Steps TU-Wide (skid)** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 43.34 M | 2.267 | 1.640 M (3.78%) | 1.167 M (2.69%) | 0.115 M | 0.055 M (0.13%) | 0.324 M / **0.773 M** | 0.409 M | **1.237 M (2.85%)** | 4.044 M (9.33%) |
| `shell` | 15.45 M | 2.304 | 0.469 M (3.04%) | 0.233 M (1.51%) | 0.030 M | 0.012 M (0.08%) | 0.051 M / **0.197 M** | 0.103 M | **0.312 M (2.02%)** | 1.014 M (6.57%) |
| `lua` | 39.43 M | 2.395 | 0.699 M (1.77%) | 0.293 M (0.74%) | 0.055 M | 0.263 M (0.67%) | 0.139 M / **0.337 M** | 0.218 M | **0.818 M (2.07%)** | 1.810 M (4.59%) |
| `musl` | 112.72 M | 2.673 | 2.188 M (1.94%) | 1.045 M (0.93%) | 0.325 M | 0.996 M (0.88%) | 0.217 M / **0.562 M** | 0.641 M | **2.199 M (1.95%)** | 5.432 M (4.82%) |
| `radbin` | 41.82 M | 2.861 | 1.522 M (3.64%) | 1.930 M (4.61%) | 0.641 M | 0.120 M (0.29%) | 0.180 M / **0.461 M** | 0.228 M | **0.809 M (1.93%)** | 4.261 M (10.19%) |
| `lnk` | 55.20 M | 2.685 | 1.764 M (3.19%) | 2.516 M (4.56%) | 0.612 M | 0.087 M (0.16%) | 0.353 M / **0.992 M** | 0.319 M | **1.398 M (2.53%)** | 5.677 M (10.28%) |
| `raddbg` | 157.78 M | 3.054 | 3.244 M (2.06%) | **10.864 M (6.89%)** | 2.671 M | 0.191 M (0.12%) | 0.716 M / **2.158 M** | 0.990 M | **3.339 M (2.12%)** | 17.447 M (11.06%) |

### L1D & L2DC Misses (`sqlite3`, `raddbg`, `musl`)

| Corpus | Event | Total | `T1S` | `T1M` | `T1L/L2` | `is_macro_bits` | `binds[]` `FB` (skid) | `WfUndo` |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | L1D miss | 789,859 | 50,328 (6.4%) | 37,954 (4.8%) | 10,032 | 3,846 | 7,524 (1.0%) | 7,858 (1.0%) |
| `sqlite3` | L2DC miss | 130,167 | 10,399 (8.0%) | 14,442 (11.1%) | 2,543 | 293 | 815 (0.6%) | 750 (0.6%) |
| `raddbg` | L1D miss | 4,266,676 | 95,083 (2.2%) | 146,836 (3.4%) | 233,895 | 10,431 | 26,479 (0.6%) | 5,215 (0.1%) |
| `raddbg` | L2DC miss | 611,050 | 18,229 (3.0%) | **65,057 (10.6%)** | **32,450 (5.3%)** | 786 | 3,614 (0.6%) | 1,729 (0.3%) |
| `musl` | L1D miss | 7,903,609 | 56,707 (0.7%) | 25,685 (0.3%) | 9,674 | 25,685 | 8,339 (0.1%) | 8,006 (0.1%) |
| `musl` | L2DC miss | 1,021,622 | 20,825 (2.0%) | 10,119 (1.0%) | 3,068 | 8,421 | 2,154 (0.2%) | 2,220 (0.2%) |

### Direct-Payload `T1S`/`T1M` Footprint & Hit-Rate Simulation (Exact Stock VAES + Move-to-Front)

Packing an 8-byte `WfBind` into each 64 B cache line halves set associativity (`T1S`: `4-way -> 2-way`; `T1M`: `2-way -> 1-way`, since `24 B key + 8 B bind + 8 B meta = 40 B > 32 B`). Even with locals kept out of `T1S`/`T1M`, overflow probe rates jump **3x–20x** at equal RAM, or require **2x** RAM (pushing unity `T1M` to `8 MiB` = `8x` Zen 5's `1 MiB` L2):

- **`sqlite3` `T1S`:** stock `4-way 256 KiB` = **`99.83%` home hit** (`0.17%` probe); direct `2-way 256 KiB` = `97.35%` (`2.65%` probe, **15.6x**); direct `2-way 512 KiB` (`2x`) = `99.46%` (`0.54%`, **3.2x**).
- **`raddbg` `T1S`:** stock `4-way 512 KiB` = **`99.84%` home hit** (`0.16%` probe); direct `2-way 512 KiB` = `96.80%` (`3.20%`, **20.0x**); direct `2-way 1 MiB` (`2x`) = `97.93%` (`2.07%`, **12.9x**).
- **`sqlite3` `T1M`:** stock `2-way 1 MiB` = **`99.63%` home hit** (`0.37%` probe); direct `1-way 1 MiB` = `97.01%` (`2.99%`, **8.1x**); direct `1-way 2 MiB` (`2x`) = `98.53%` (`1.47%`, **4.0x**).
- **`raddbg` `T1M`:** stock `2-way 4 MiB` = **`99.87%` home hit** (`0.13%` probe); direct `1-way 4 MiB` = `99.36%` (`0.64%`, **4.9x**); direct `1-way 8 MiB` (`2x`) = `99.68%` (`0.32%`, **2.5x**).

---

## Part 3 — Standalone 9700X Trace-Replay Microbenchmark (`-O3 -march=znver5`, CPU 2)

Replays the exact `FUNC_BODY` lookup + scope push/pop traces of `sqlite3.c` (`178,326` all / `108,892` value lookups, `14,874` pushes) and `raddbg_main.c` (`457,406` all / `265,722` value lookups, `29,269` pushes), subtracting exact `load_only` baseline (`perf stat -j -r 5`, `100.00%` running share across all 72 JSONs, 100% bit-exact checksum parity `VERIFY_OK=1` across all 8 arms).

| Suite | Arm | Net M cyc/compile | `cyc/lookup` | Var | IPC | `bmiss/1k` | `L1D miss/1k` | `L2DC miss/1k` | Delta vs `stock_4step` |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3_all` | `stock_4step` | **4.435** | **24.87** | 0.07% | 1.849 | 609.0 | 903.7 | 8.51 | `0.000 M` |
| `sqlite3_all` | `stock_baked` | 4.599 | 25.79 | 0.25% | 1.737 | 618.8 | 888.2 | 6.43 | `+0.164 M` |
| `sqlite3_all` | `stock_binds` (`binds+Undo` only) | 2.875 | 16.12 | 0.21% | 1.104 | 460.9 | 757.4 | 2.28 | `-1.560 M` |
| `sqlite3_all` | `v4_zmm16` (branch-to-skip) | 6.573 | 36.86 | 0.11% | 1.825 | 808.8 | 826.1 | 8.33 | **`+2.138 M`** |
| `sqlite3_all` | `v4_zmm32` (branch-to-skip) | 6.556 | 36.76 | 0.11% | 1.736 | 671.7 | 828.7 | 11.13 | **`+2.120 M`** |
| `sqlite3_all` | `v4_zmm32_bl` (CMOV steelman) | 5.401 | 30.29 | 0.04% | 2.482 | 677.0 | 834.7 | 8.48 | **`+0.966 M`** |
| `sqlite3_all` | `v4_zmm32_kw` (+Top-16 KW ZMM) | 7.233 | 40.56 | 0.07% | 1.629 | 817.6 | 817.3 | 11.48 | **`+2.798 M`** |
| `sqlite3_val` | `stock_4step` (pre-filtered) | **2.234** | **20.51** | 0.18% | 1.999 | 426.8 | 980.7 | 9.27 | `0.000 M` |
| `sqlite3_val` | `stock_binds` (`binds+Undo` only) | 0.732 | 6.72 | 0.47% | 2.388 | 138.3 | 808.8 | 6.45 | `-1.502 M` |
| `sqlite3_val` | `v4_zmm32` (branch-to-skip) | 3.050 | 28.01 | 0.08% | 1.920 | 543.1 | 834.4 | 8.69 | **`+0.816 M`** |
| `sqlite3_val` | `v4_zmm32_bl` (CMOV steelman) | 2.934 | 26.94 | 0.16% | 2.664 | 493.8 | 880.8 | 11.94 | **`+0.700 M`** |
| `raddbg_all` | `stock_4step` | **12.731** | **27.83** | 0.04% | 1.736 | 591.5 | 1001.8 | 80.91 | `0.000 M` |
| `raddbg_all` | `stock_baked` | 13.135 | 28.72 | 0.13% | 1.665 | 592.8 | 951.3 | 73.71 | `+0.404 M` |
| `raddbg_all` | `stock_binds` (`binds+Undo` only) | 4.929 | 10.78 | 0.23% | 1.591 | 267.0 | 747.5 | 0.00 | `-7.802 M` |
| `raddbg_all` | `v4_zmm16` (branch-to-skip) | 21.373 | 46.73 | 0.11% | 2.228 | 965.9 | 889.6 | 61.96 | **`+8.642 M`** |
| `raddbg_all` | `v4_zmm32` (branch-to-skip) | 19.941 | 43.60 | 0.08% | 2.126 | 842.4 | 890.4 | 63.53 | **`+7.210 M`** |
| `raddbg_all` | `v4_zmm32_bl` (CMOV steelman) | 18.304 | 40.02 | 0.05% | 2.275 | 848.9 | 890.5 | 63.64 | **`+5.573 M`** |
| `raddbg_all` | `v4_zmm32_kw` (+Top-16 KW ZMM) | 20.853 | 45.59 | 0.14% | 2.117 | 907.9 | 889.3 | 62.60 | **`+8.122 M`** |
| `raddbg_val` | `stock_4step` (pre-filtered) | **8.297** | **31.22** | 0.07% | 1.424 | 657.1 | 1145.2 | 127.78 | `0.000 M` |
| `raddbg_val` | `stock_binds` (`binds+Undo` only) | 1.969 | 7.41 | 0.12% | 2.069 | 168.3 | 802.3 | 4.43 | `-6.328 M` |
| `raddbg_val` | `v4_zmm32` (branch-to-skip) | 14.674 | 55.22 | 0.18% | 1.720 | 1152.3 | 950.8 | 78.52 | **`+6.377 M`** |
| `raddbg_val` | `v4_zmm32_bl` (CMOV steelman) | 12.915 | 48.60 | 0.11% | 2.025 | 1078.0 | 970.2 | 86.12 | **`+4.618 M`** |

### Why V4-A Loses on Zen 5 Silicon (Three Root Causes)

1. **Unpredictable Local-vs-Non-Local & Overflow Branch Entropy (`+67` to `+495 bmiss/1k`):** Every branch-to-skip-T1 lookup (`hit_mask != 0`) flips unpredictably between locals, keywords, struct members, and globals/functions (`~14–16` cyc/mispredict on Zen 5). Even when the `<= 8 B` path is made 100% branchless via parallel CMOV (`v4_zmm32_bl`), `> 8 B` locals (`26.6%` of `raddbg` local refs) and spilled `<= 8 B` locals (`14.55%` of `raddbg` stacked local refs) still force overflow checks + `2-way`/`1-way` T1 linear-probe exit branches.
2. **Direct-Payload Associativity Collapse:** Adding an 8-byte `WfBind` into a 64 B cache line forces `T1S` from 4-way to 2-way (**13x–20x** more overflow probes on `raddbg`) and `T1M` from 2-way to 1-way (**2.5x–8.1x** more probes or **2x** RAM -> `8 MiB` `T1M`, `8x` Zen 5's `1 MiB` L2).
3. **Stock's 4-Step Indirection Is Already Cheap in Real `buster-wf-cc`:** Single-TU builds bake `WF_TOK_MACRO_IDENT` into T1 (`is_macro_bits` is `0.12%–0.13%`), `eng->binds[id]` is an L1D-hot dense array (`0.6%–1.0%` of L1D misses, `0.32–0.77 M` cyc on `sqlite3`, `0.72–2.16 M` cyc on `raddbg`), and `WfUndo` is only `0.41 M` / `0.99 M` cyc. The real identifier bottleneck on `raddbg` is **`T1M` (`10.86 M` cyc, `65.1 K` L2DC misses) + `T1L/L2` (`2.67 M` cyc, `32.5 K` L2DC misses) = `13.54 M` cyc (`16.0%` of all L2DC misses)** — driven by `9–24 B` / `> 24 B` non-local symbols and `.`/`->` member names (`29.3%` of `raddbg` `FUNC_BODY` identifiers), which V4-A makes worse rather than better.

## Directory Contents

- `provenance.txt`, `code_section_identity.txt`, `ref_objects.sha256`, `probe_objects.sha256`, `lnk_same_sec_parity.txt`
- `v4a_probe.patch`, `scripts/{common.sh,apply_v4a_probe.py,run_part2_perf.sh,analyze_part2.py,run_part3_micro.sh}`, `micro/v4a_microbench.c`
- `part1_census/*.tsv`, `part1_summary.tsv`, `part1_cdf_summary.tsv`, `part1_t1_sim_summary.tsv`
- `part2_attribution.tsv`, `part2_perf/{corpus}/{stat1,stat2}.{json,meta}`, `report_{cycles,l1d,l2dc}.txt`, `rec_{cycles,l1d,l2dc}.{throttle,meta,err}`, `ip_hist_{cycles,l1d,l2dc}.tsv`, `stages.{txt,meta,err}`
- `part3_micro/part3_summary.tsv`, `verify_*.txt`, `{sqlite3,raddbg}_{all,val}/*_{stat1,stat2}.json`, `*.out`, `*.meta`, `*.err`
- `SHA256SUMS`

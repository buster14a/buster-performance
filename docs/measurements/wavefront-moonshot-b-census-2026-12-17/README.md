# Moonshot B (8-Core Single-File Wavefront) Pre-Build Census on the Ryzen 7 9700X

[Compiler revision `bbaa943b`](https://github.com/buster14a/buster/tree/bbaa943bf05dca3a8f22c621fcd3e82b39dbc44d) · Issues: [#5306](https://github.com/buster14a/buster/issues/5306) · [#5265](https://github.com/buster14a/buster/issues/5265) · [#5231](https://github.com/buster14a/buster/issues/5231) · [#5218](https://github.com/buster14a/buster/issues/5218) · [#5226](https://github.com/buster14a/buster/issues/5226) · [#5299](https://github.com/buster14a/buster/issues/5299)

**Measured** on `benchpress` are stock warm/cold baselines, instrumented single-thread job & call-site tick traces, snapshot mutation counts, Phase-1 directives-only cold/warm timings and barrier counts, reversed/permuted `ident_id` ELF SHA-256 parity across 4,122 objects, and frozen-snapshot T1M miss replays. **Modeled** are the 8/16-worker deferred schedules (`scripts/schedule_1a.c`) and the unified Moonshot B 8-core Amdahl ceilings (`amdahl_moonshot_b.c`). Zero production changes were made to `buster`.

## Host, Toolchain & Methodology

- **Host:** `benchpress` — AMD Ryzen 7 9700X (8 physical cores, max boost `5582.3 MHz`, invariant TSC `3.800 GHz`), Linux `6.18.50-2-lts`. Every build, verification, and timed run held `~/buster-fast-bench/exclusive.sh` per run (`EXCLUSIVE_OWNER=agy-moonshot-b`) and ran pinned to CPU 2 (`taskset -c 2`) with SMT sibling CPU 10 offline (`cpu10/online=0`).
- **Compiler & flags:** Pinned CI Clang (`efdd1dbd089b99bf...`) at `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`. Parity builds link `scripts/fixed.c` (`-Wl,--wrap=time`) so `lnk.c`'s `__TIME__` matches `baseline/ref_*.sha256` bit-for-bit; cold timing binaries omit `fixed.c`.
- **Perf verification:** Every `perf` measurement reported `running=100.00%` (zero multiplexing). Because `wf_bench.c` truncates its internal `perf stat` sub-command at `pargv[256]`, `musl1336` (1,336 files) uses direct `perf stat -r 5` alongside `wf_bench --perf-reps 0` for wall time.
- **Object parity:** 100% SHA-256 byte-identical `.o` verified against stock `bbaa943b` (`baseline/ref_*.sha256`, 1,374 objects) on every instrumented probe.

---

## Stock Baselines (`bbaa943b`)

Receipts: [`baseline/perf_stages_stock.txt`](baseline/perf_stages_stock.txt), [`baseline/cold_stock_wf_bench.txt`](baseline/cold_stock_wf_bench.txt), [`baseline/perf_stat_stock_musl1336.txt`](baseline/perf_stat_stock_musl1336.txt).

| Corpus | Warm ms | Warm SUM cyc (M) | `LEX` | `INTERN` | `PP` | `STRUCT` | `FILE_SCOPE` | `FUNC_BODY` | `ENCODE` | `ELF_WRITE` | Cold ms | Cold `cyc_u` (M) | Cold `cyc_k` (M) | Cold flt |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 8.200 | 43.554 | 9.846 | 3.739 | 5.055 | 0.324 | 1.822 | 20.881 | 1.595 | 0.210 | 8.570 | 43.72 | 3.20 | 348 |
| `raddbg` | 29.115 | 153.415 | 25.732 | 20.492 | 22.293 | 2.126 | 16.920 | 59.751 | 4.805 | 1.296 | 34.573 | 161.22 | 24.92 | 1,384 |
| `radbin` | 8.052 | 43.570 | 9.211 | 5.687 | 9.859 | 0.454 | 3.250 | 13.969 | 1.033 | 0.107 | 9.745 | 43.81 | 8.59 | 386 |
| `lnk` | 10.392 | 55.802 | 9.904 | 6.392 | 10.172 | 0.518 | 3.866 | 23.138 | 1.617 | 0.191 | 12.221 | 56.77 | 9.38 | 405 |
| `lua33` | — | — | — | — | — | — | — | — | — | — | 7.850 | 39.35 | 4.31 | 429 |
| `musl1336` | — | — | — | — | — | — | — | — | — | — | 25.440 (`26.22` perf) | 114.10 | 29.42 | 651 |

---

## Sub-Census 1A — `#5306` Call-Site Callee-Hint Release & Snapshot Audit

Receipts: [`patches/probe_1a.patch`](patches/probe_1a.patch), [`scripts/schedule_1a.c`](scripts/schedule_1a.c), [`sub1a/parity.txt`](sub1a/parity.txt) (18/18 MATCH), [`sub1a/unity_1a.tsv`](sub1a/unity_1a.tsv), [`sub1a/edges_1a.tsv`](sub1a/edges_1a.tsv), [`sub1a/schedule_1a.txt`](sub1a/schedule_1a.txt), [`sub1a/audit_summary.txt`](sub1a/audit_summary.txt).

### 1. Idealized Deferred-Phase Schedule Replay (5-run median TSC ticks, longest-body-first)

| Corpus | Jobs (Roots) | Sum TSC (M) | Chain Job-End (bound) | Chain Call-Site (bound) | Prefix 8W | Job-End 8W | **Call-Site 8W** | Oracle 8W | Call-Site 16W | Dup Hints (Edge / Raw) | Peak Provisional 8W CS (Jobs / Toks) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | 2,324 (133, 5.2%) | 43.116 | 22.59% (4.43×) | **16.63% (6.01×)** | 2.146× | 3.624× | **4.528×** (`4.564×` multi) | 7.979× | 5.345× | 79.6% / 92.9% | **1,529** (1,525 done, 830,062 toks) |
| `radbin` | 615 (68, 14.2%) | 9.730 | 17.94% (5.57×) | **13.96% (7.16×)** | 2.627× | 4.965× | **6.029×** (`6.024×` multi) | 7.939× | 6.774× | 63.5% / 91.4% | **372** (368 done, 132,977 toks) |
| `lnk` | 1,644 (109, 9.9%) | 16.263 | 7.50% (13.33×) | **7.04% (14.20×)** | 3.023× | 7.905× | **7.790×** (`7.721×` multi) | 7.975× | 10.735× | 73.3% / 86.3% | **1,617** (1,609 done, 521,814 toks) |

- Prefix (`2.146× / 2.627× / 3.023×`) and Job-End (`3.624× / 4.965× / 7.905×`) reproduce GPT-6's `wavefront-5299-review-2026-12-17` receipt (`2.147× / 2.622× / 3.013×` and `3.622× / 4.986× / 7.830×`).
- On `raddbg`, the heaviest call-site chain remains bound at `16.63%` (`6.01×`) because `def_id=7217` (3.784M ticks, 8.78% of all deferred work) does not reference `def_id=7182` (2.995M ticks) until **98.8%** into its body (`3.738M / 3.784M`), and `7182` does not reference `4357` (0.284M) until **99.0%** (`2.966M / 2.995M`).
- On `lnk`, Call-Site 8W (`7.790×`) is slightly slower than Job-End 8W (`7.905×`) due to a classic Graham LPT list-scheduling anomaly once work is already near the `7.975×` oracle ceiling.

### 2. Full-Compile E2E Amdahl (Deferred-Only Parallelism, 8W)

Cross-check: `raddbg` deferred sum `43.116M TSC / 3.800 GHz = 11.346 ms` = `38.97%` of warm wall (`29.115 ms`), matching `--perf-stages` `FUNC_BODY` (`59.751M / 153.415M = 38.95%`) to `0.02%`. Same holds for `radbin` (`31.80%` vs `32.06%`) and `lnk` (`41.18%` vs `41.46%`).

| Corpus | Basis | Deferred % | Non-Deferred % | Prefix 8W | Job-End 8W | **Call-Site 8W** | Oracle 8W | Call-Site vs Job-End |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | Warm `FUNC_BODY` | 38.95% | **61.05%** | 1.263× | 1.393× | **1.436×** | 1.517× | **+3.08%** |
| `raddbg` | Warm `FUNC_BODY+ENCODE` | 42.08% | **57.92%** | 1.290× | 1.438× | **1.488×** | 1.582× | **+3.45%** |
| `raddbg` | Cold `FUNC_BODY` | 32.10% | **67.90%** | 1.207× | 1.303× | **1.334×** | 1.390× | **+2.36%** |
| `raddbg` | Cold `FUNC_BODY+ENCODE` | 34.68% | **65.32%** | 1.227× | 1.335× | **1.370×** | 1.435× | **+2.62%** |
| `radbin` | Warm `FUNC_BODY` | 32.06% | **67.94%** | 1.248× | 1.344× | **1.365×** | 1.389× | +1.56% |
| `radbin` | Cold `FUNC_BODY` | 26.66% | **73.34%** | 1.198× | 1.270× | **1.286×** | 1.304× | +1.22% |
| `lnk` | Warm `FUNC_BODY` | 41.46% | **58.54%** | 1.384× | 1.568× | **1.566×** | 1.569× | -0.12% |
| `lnk` | Cold `FUNC_BODY` | 34.98% | **65.02%** | 1.306× | 1.440× | **1.439×** | 1.441× | -0.09% |

### 3. Read-Only Declaration Snapshot Mutation Audit (`sub1a/audit_summary.txt`)

Deferred lowering is **not** read-only against `WfEngine` declarations — **11 shared tables** mutate during deferred jobs, including **destructive in-place `eng->binds[]` undo swaps** during lazy struct & lazy prototype materialization:

| Mutated `WfEngine` Table | `raddbg` (2,324 jobs) | `radbin` (615 jobs) | `lnk` (1,644 jobs) | Concurrency Hazard |
|---|---:|---:|---:|---|
| `syms[]` + `ident_sym[]` | `+2,653` new, `2,324` in-place defs (2,324 jobs) | `+789` new, `615` defs (615 jobs) | `+1,663` new, `1,644` defs (1,644 jobs) | Appends + in-place symbol state writes on every job |
| **Lazy `structs[]` + `struct_fields[]`** | **826 mat** (`+208` structs, `+5,201` fields, **661 `binds[]` undo swaps**, 232 jobs) | **321 mat** (`+87`, `+1,697`, **283 swaps**, 49 jobs) | **523 mat** (`+112`, `+2,810`, **454 swaps**, 156 jobs) | **Destructive temporary `eng->binds[]` clobber + restore** |
| **Lazy `protos` + `params_lazy` + `fn_sigs[]`** | **238 proto mat** (**238 `binds[]` undo swaps**, 115 jobs), `129` `params_lazy`, `+155` `fn_sigs`, `+50` `fn_ovf` | **92 mat** (**92 swaps**, 45 jobs), `114` `params_lazy`, `+82` `fn_sigs`, `+41` `fn_ovf` | **183 mat** (**183 swaps**, 101 jobs), `192` `params_lazy`, `+125` `fn_sigs`, `+41` `fn_ovf` | **Destructive `eng->binds[]` clobber + signature appends** |
| `binds[]` permanent changes | `276` chg (`238` pmat, `20` plazy, `18` enum, 139 jobs) | `123` chg (66 jobs) | `224` chg (135 jobs) | Concurrent readers see mutated bindings |
| `member_l1` cache | `9,049` puts (838 jobs) | `2,146` puts (131 jobs) | `3,976` puts (424 jobs) | Shared open-addressed cache writes |
| `ident_ty_extra[]` | `7,881` writes (`1,247` chg, 400 jobs) | `1,906` (`292` chg, 102 jobs) | `2,775` (`439` chg, 226 jobs) | Concurrent readers see torn/overwritten type extras |
| `arr_info[]` dedup | `460` lookups (`+159` new, 82 jobs) | `138` (`+62`, 30 jobs) | `362` (`+96`, 59 jobs) | Shared array-type table appends |
| `rodata` / `data` / `bss` / `drel` | `+94,153` / `+17,520` / `+33,104` B, `+529` drel (442 / 49 jobs) | `+27,278` / `+9,233` / `+32,848` B, `+182` drel | `+31,842` / `+2,208` / `+33,033` B, `+36` drel | Shared section buffers (string literals + local statics) |
| **Unmutated tables** | `str_pool (+0)`, `ident (+0)`, `i64 (+0)`, `f64 (+0)`, `vec (+0)`, `tdata/tbss (+0)`, `asm_off (0)` | Same (all `+0`) | Same (all `+0`) | Safe read-only across deferred workers |

---

## Sub-Census 1B — `#5265` Directives-Only Serial Pre-Pass Timing & Floor

Receipts: [`patches/probe_1b.patch`](patches/probe_1b.patch), [`scripts/validate_1b_edges.c`](scripts/validate_1b_edges.c), [`sub1b/edge_validation.txt`](sub1b/edge_validation.txt), [`sub1b/trace_parity.txt`](sub1b/trace_parity.txt), [`sub1b/corpus_stats.txt`](sub1b/corpus_stats.txt), [`sub1b/warm_dir1b.txt`](sub1b/warm_dir1b.txt), [`sub1b/cold_dir1b_part1.txt`](sub1b/cold_dir1b_part1.txt), [`sub1b/cold_dir1b_part2.txt`](sub1b/cold_dir1b_part2.txt).

- **Validation:** **24/24** edge cases pass against `clang -std=c17 -E` (`#5293` 8/8, `#5308`/`#5312` 8/8, `#5303` 5/5 incl. `_Pragma` barrier counts, `#5317` 3/3 incl. `__COUNTER__` barrier counts). **0-line trace diff** against stock `buster-wf-cc` on all 4 unity/single-file corpora (`sqlite3` 10,419 events, `raddbg` 13,950, `radbin` 9,249, `lnk` 9,712; 4/4 stock `.o` SHA-256 MATCH).
- **Barriers across all 6 corpora:** `__COUNTER__` in `#if` = **0**, bare `_Pragma` = **0**, macro `_Pragma` = **2** (RAD corpora), unbalanced-brace macros = **4–8** (unity) / **436** (`musl1336`), spliced directive keywords = **0**, digraph directives = **0**. Log footprint on `raddbg`: 12,910 ranges (207 KB) + 29,227 events (585 KB) = 791 KB.

| Corpus | Total Scanned MB (`fast128%`) | Warm Phase-1 ms (`cyc_u`+`cyc_k` M) | Warm % Stock Cyc | Warm Scan GB/s (`c/B`) | Cold Phase-1 ms (`cyc_u`+`cyc_k` M, flt) | Cold % Stock Cyc (`%` Wall) | Hard 8-Core Cold Wall Cap (`T0_8x`) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 10.00 (31.9%) | 2.338 (`12.21 + 0.75`) | **29.75%** | 4.28 (`1.22`) | **2.798** (`12.69 + 2.51`, 263) | **32.40%** (`32.65%`) | **2.44×** |
| `raddbg` | 31.18 (79.7%) | 5.691 (`31.32 + 0.17`) | **20.53%** | **5.48 (`1.00`)** | **8.737** (`33.42 + 11.85`, 775) | **24.32%** (`25.27%`) | **2.89×** |
| `radbin` | 6.46 (52.8%) | 2.426 (`13.39 + 0.05`) | **30.85%** | 2.66 (`2.07`) | **3.633** (`14.69 + 5.62`, 269) | **38.76%** (`37.28%`) | **2.22×** |
| `lnk` | 7.37 (57.1%) | 2.557 (`14.05 + 0.12`) | **25.38%** | 2.88 (`1.91`) | **3.921** (`15.73 + 6.09`, 285) | **32.99%** (`32.08%`) | **2.46×** |
| `lua33` (33 TUs) | 13.20 (13.8%) | 10.188 (`55.67 + 0.81`) | — | 1.30 (`4.22`) | **10.678** (`57.12 + 2.19`, 92) | **136.0% of full stock** (`7.850 ms`) | **Regresses (do not use in batch)** |
| `musl1336` (1,336 TUs) | 54.33 (74.4%) | 85.769 (`469.85 + 5.29`) | — | 0.63 (`8.65`) | **87.902** (`484.27 + 9.16`, 112) | **345.5% of full stock** (`25.440 ms`) | **Regresses (do not use in batch)** |

- **Batch/multi-TU warning:** Without stock's preamble/header token replay, Phase-1 re-executes 42.7K `#define` / 60.6K branches on `lua33` and 969.7K `#define` / 917.4K branches on `musl1336`, making Phase-1 alone 1.36×–3.46× slower than a full stock compile. `#5265` must stay strictly single-TU / unity-only.

---

## Sub-Census 1C — `#5231` Reversed-ID Bit-Identity & Frozen-Snapshot T1M Replay

Receipts: [`patches/probe_1c_perm.patch`](patches/probe_1c_perm.patch), [`patches/probe_1c_replay.patch`](patches/probe_1c_replay.patch), [`sub1c/perm_bit_identity.txt`](sub1c/perm_bit_identity.txt), [`sub1c/replay_1c.txt`](sub1c/replay_1c.txt), [`sub1c/replay_parity.txt`](sub1c/replay_parity.txt).

### 1. `ident_id` Permutation Bit-Identity Experiment (All 7 Corpora × 3 Modes = 4,122 `.o` Checks)

| Mode | Allocation Rule Past `BASE=1024` | `sqlite3` | `shell` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` | Total SHA-256 Match |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `rev` | Descending `130047, 130046, …` | 1/1 (16,194 IDs) | 1/1 (7,539) | 1/1 (67,124 IDs `62924..130047`) | 1/1 (30,969) | 1/1 (33,286) | 33/33 (6,743) | 1,336/1,336 (14,314) | **1,374 / 1,374 (100%)** |
| `stride` | Coprime `1024 + (seq*7919) % 129024` | 1/1 | 1/1 | 1/1 | 1/1 | 1/1 | 33/33 | 1,336/1,336 | **1,374 / 1,374 (100%)** |
| `bucket` | Reversed intra-block `T1M→T1S` & indices | 1/1 (`1,138` revs) | 1/1 (`754`) | 1/1 (`3,732` revs) | 1/1 (`1,724`) | 1/1 (`1,776`) | 33/33 (`1,014`) | 1,336/1,336 (`11,727`) | **1,374 / 1,374 (100%)** |

- **4,122 / 4,122 `.o` files are SHA-256 byte-identical to stock `main`.** Zero ELF sections (`.text`, `.rodata`, `.data`, `.rela.*`, `.symtab`, `.strtab`) leak `ident_id` numeric order. The only monotonicity assumption in the codebase is the batch preamble-replay check `c_wavefront_pp.c:3671` (`else if (id <= prev_id_cnt)`).

### 2. Frozen-Snapshot T1M Miss Replay (4/4 `.o` SHA-256 MATCH, Zero `t1_grow`)

Interleaved PP allocations account for **33.7%–45.3%** of all T1M entries (`raddbg`: 27,417 `wf_intern_tile` vs 17,583 PP = 15,285 `#define` + 1,635 `##` paste across 10,639 calls + 663 other PP).

| Corpus | Ring (`tiles`) | `d` | T1M Lookups | Home Hits (%) | `dyn` + `reprobe` (Non-Swappable) | Unresolved Lanes (%) | Distinct Tile Names | Dedup Replay Bytes | Raw Replay Bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `raddbg` | outer (74) | 0 | 635,414 | 504,955 (79.5%) | 678 + 4,520 | 125,261 (19.7%) | 27,971 | 1,071,264 | 2,221,777 |
| `raddbg` | outer (74) | 1 | 635,414 | 480,360 (75.6%) | 416 + 4,989 | 149,649 (23.6%) | 28,924 | 1,186,641 | 2,654,433 |
| `raddbg` | outer (74) | 4 | 635,414 | 391,919 (61.7%) | 413 + 5,918 | 237,164 (37.3%) | 29,693 | 1,550,577 | 4,206,974 |
| `raddbg` | outer (74) | **8** | 635,414 | **270,756 (42.6%)** | 265 + 6,920 | **357,473 (56.3%)** | **30,841** | **2,053,283** | **6,259,675** |
| `raddbg` | subtile (2,593) | 0 | 635,414 | 572,428 (90.1%) | 693 + 4,239 | 58,054 (9.1%) | 27,417 | 791,631 | 1,114,438 |
| `raddbg` | subtile (2,593) | 4 | 635,414 | 482,062 (75.9%) | 688 + 8,921 | 143,743 (22.6%) | 29,757 | 1,177,776 | 2,576,771 |
| `raddbg` | subtile (2,593) | 8 | 635,414 | 394,823 (62.1%) | 676 + 7,863 | 232,052 (36.5%) | 30,833 | 1,551,077 | 4,148,518 |
| `sqlite3` | outer (16) | 0 / 4 / **8** | 55,014 | 58.4% / 42.5% / **23.8%** | 520 / 363 / 263 | 40.6% / 56.9% / **75.8%** | 5,830 / 7,633 / **10,163** | 198K / 270K / **360K** | 380K / 539K / **727K** |
| `radbin` | outer (21) | 0 / 4 / **8** | 68,129 | 52.7% / 40.1% / **22.2%** | 197 / 252 / 144 | 47.0% / 59.5% / **77.6%** | 13,179 / 14,553 / **17,776** | 398K / 458K / **573K** | 602K / 764K / **990K** |
| `lnk` | outer (24) | 0 / 4 / **8** | 90,129 | 54.9% / 33.3% / **18.6%** | 339 / 206 / 103 | 44.7% / 66.4% / **81.3%** | 14,953 / 18,819 / **22,444** | 464K / 618K / **745K** | 749K / 1.12M / **1.36M** |

---

## Unified Moonshot B 8-Core Amdahl Ceiling (`#5265` + `#5226`/`#5306` + `#5231`)

Computed by [`amdahl_moonshot_b.c`](amdahl_moonshot_b.c) -> [`amdahl_moonshot_b.txt`](amdahl_moonshot_b.txt):
- **`T0_inf` / `T0_8x`**: Hard physical ceiling with ONLY Phase-1 serial (`100%` of remaining stock cycles scaled `∞` / `8×`).
- **`T1_opt`**: Optimistic Moonshot B — Phase-1 + `FILE_SCOPE` + `ELF_WRITE` serial, full Phase-1 FE overlap credit, FE remainder `8×`, `FUNC_BODY+ENCODE` at `#5306` Call-Site 8W (`sqlite3`: eager `8×`), `0` sync / T1M-replay cost, cold extra `cyc_k` scaled `8×`.
- **`T2_real`**: Realistic Moonshot B — Phase-1 replaces `READ + 0.5*PP` (Phase-2 still lexes/interns/expands active text across 8 cores), serial `FILE_SCOPE + ELF_WRITE`, `#5306` Call-Site 8W, serial downstream cold `cyc_k`, plus `#5231` T1M serial replay (`60 cyc/distinct_name + 6 cyc/slot_fixup` at outer `d=8`).

| Corpus | Mode | Stock Cyc (M) | Phase-1 Cyc (M) | `FILE_SCOPE+ELF` (M) | `#5231` Replay (M) | `T0_inf` | `T0_8x` | **`T1_opt` (8W)** | **`T2_real` (8W)** | Projected Wall (`T1..T2`) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | warm | 43.55 | 12.96 | 2.03 | 0.86 | 3.36× | 2.60× | **2.33×** | **2.10×** | 3.51–3.90 ms |
| `sqlite3` | cold | 46.92 | 15.20 | 2.03 | 0.86 | 3.09× | 2.45× | **2.24×** | **1.97×** | 3.83–4.35 ms |
| `raddbg` | warm | 153.42 | 31.49 | 18.22 | 4.00 | 4.87× | 3.28× | **2.23×** | **2.03×** | 13.07–14.31 ms |
| `raddbg` | cold | 186.14 | 45.27 | 18.22 | 4.00 | 4.11× | 2.96× | **2.19×** | **1.69×** | 15.79–20.44 ms |
| `radbin` | warm | 43.57 | 13.44 | 3.36 | 1.38 | 3.24× | 2.53× | **2.10×** | **1.88×** | 3.84–4.29 ms |
| `radbin` | cold | 52.40 | 20.31 | 3.36 | 1.38 | 2.58× | 2.15× | **1.88×** | **1.57×** | 5.18–6.19 ms |
| `lnk` | warm | 55.80 | 14.17 | 4.06 | 1.79 | 3.94× | 2.88× | **2.42×** | **2.15×** | 4.29–4.83 ms |
| `lnk` | cold | 66.15 | 21.82 | 4.06 | 1.79 | 3.03× | 2.42× | **2.13×** | **1.75×** | 5.73–6.99 ms |

---

## Pre-Build Strategic Verdict

1. **`#5265` (Serial Directives-Only Pre-Pass) hard-caps 8-core single-file speedup below `3×` cold (`2.15×–2.96×` theoretical `T0_8x`, `1.57×–2.24×` realistic `T2_real..T1_opt`)** — even at `5.48 GB/s` (`1.00 cyc/B`) on `raddbg`, file opens/reads, page faults, `#define` ingestion, and `#if` evaluation consume `24–39%` of cold cycles (`21–31%` warm). Reaching `4×+` on single-file TUs requires eliminating serial Phase-1 file/directive bottlenecks (e.g., cached/pre-indexed headers or speculative multi-core chunking across `#include` boundaries), NOT only parallelizing behind `#5265`.
2. **`#5306` (Call-Site Callee-Hint Release) is NOT worth building ahead of `#5226` + snapshot isolation:** it adds only `+2.4%..+3.1%` E2E on `raddbg` (`+1.2%..+1.6%` `radbin`, `-0.1%` `lnk`) while requiring up to 1,529–1,617 provisional jobs behind the commit cursor, and deferred lowering currently performs **899 destructive `eng->binds[]` undo swaps** across 11 mutated shared tables on `raddbg` (`375` `radbin`, `637` `lnk`). Pre-materializing lazy structs/prototypes (or worker-isolated side-tables) is a hard prerequisite for ANY concurrent deferred lowering.
3. **`#5231` (Parallel Interning) gets a clean architectural simplification:** `ident_id` order is **100% invisible** to ELF output (`4,122 / 4,122` bit-identical `.o`), while frozen-snapshot T1M miss replay degrades sharply at 8-core lag (`56–81%` unresolved at outer `d=8`, plus 34–45% PP-interleaved allocs). Skip frozen-snapshot miss replay; if parallel interning is built, seed a read-only table from Phase-1 `#define`/header names and let workers assign independent per-worker/tile-local IDs.

---
Agent session: 06a8223f-cb40-470b-a43f-7b8aefb105ee (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)

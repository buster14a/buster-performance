# Wavefront #5225 / #5216 / #5272 / #5273 — 9700X Pre-Build Census

Measurement-only pre-build census on `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, SMT sibling `cpu10` offline, governor `performance`, `exclusive.sh` held per individual command) against clean `buster14a/buster` `origin/main` (`547ac4f1c980d85c93cf27862fe006afe4f23403`). Zero production changes were made to `buster14a/buster`. All probe builds and runs verified **100% SHA-256 `.o` byte-identical** to stock `buster-wf-cc` across all 1,589 units (`musl 1,336`, `Lua 33`, `c-testsuite 220`, given and shuffled orders), **`100.00%` `perf` running share** (zero multiplexing across all 18 `perf stat`, 8 bracketed PMU, and 2 `--perf-stages` passes), and **`PERF_RECORD_THROTTLE == 0` / `PERF_RECORD_LOST == 0`** across all 9 uninstrumented `perf record` captures.

## Executive Summary — Decision Gates

| Issue | Scope / Sub-part | Gate Threshold | Measured (`musl 1,336` / `Lua 33`) | Verdict |
| --- | --- | --- | --- | --- |
| **#5225** | Exact common-prefix preamble sharing (prefix-tree coverage + sibling `!same_ent` LCA restore sharing) | `>= 5%` (`>= 7.0 M` cyc `musl` or `>= 2.0 M` cyc `Lua`) net of capture | `musl`: `<= 1.01 M` cyc sibling LCA ceiling + `-0.14 M` net (`+1.54 M` gross) online prefix-tree (`t2`) -> **`~0.7%` net** (`<= 1.0 M` cyc); `Lua`: `0` sibling LCA, `-0.05 M` net prefix-tree (stock pool already `+1.92 M` slower than `--no-preamble-pool`) | **NO-GO** |
| **#5216 (a)** | $O(\text{dirty})$ watermark sticky warm reset (`wf_engine_reset_warm` + `wf_pre_restore_cold`) | `>= 2.0 M` cyc `musl` or `>= 0.5 M` cyc `Lua` | `musl`: **`10.61 M`** user cyc PMU (`4.71 M` reset + `5.90 M` restore; `3.05 M` L1D misses = `38.1%` of `musl`); `Lua`: `0.40 M` cyc (`0.336 M` + `0.063 M`). **Critical catch:** naive `pmut==0 & !pre_mac_dirty` qualifies only `125/466` (`26.8%`) of `same_ent` `musl` TUs (`0/5` `Lua`) due to monotonic lazy materializations (`7935`, `2504`, `10439`, `20493`). | **GO (SCOPED)** — *only if preserving monotonic lazy materializations* |
| **#5216 (b)** | Leading-`#define` preamble pooling | Unlocks `>= 3%` of `musl` or `Lua` cycles | Stock `wf_pre_block_scan_ex` already hoists `30/33` `Lua` file-marker defines (`0` `no-block`) and keeps `musl`'s `184/185` header-tested `_GNU_SOURCE`/`_BSD_SOURCE` defines in `canon`. Residual ceiling: `musl` **`<= 0.13%`** (`1` unit: `libc_calloc.c`, `0.18 M` cyc), `Lua` **`< 0.1%`** (`3` bloom-FP units: `ldebug`/`lstate`/`ltable`). | **NO-GO** |
| **#5272** | `wf_hdr_replay_seg_cold` bitmask-AND overlap + contiguous `b_ids` copy; `wf_engine_reset_warm` macro teardown; `wf_hdr_bake_mac_seg_cold` $O(N^2)$ scan | Combined `seg_ok + replay + bake >= 1.5 M` `musl` (or `>= 0.5 M` `Lua`) + invariant/density | Combined uninstrumented self: **`7.12 M` `musl`** (`13.88 M` incl.), **`2.25 M` `Lua`** (`3.99 M` incl.). Dual-check invariant **`17,344 / 17,344` agree (`0` mismatches)** across given+shuffled orders. Overlap ops cut **`23.75×`** (`385,724 -> 16,238`). **`85.8%`** of `musl` baked macros are `100%`-contiguous (`94.8%` in runs `>= 4`). Reset macro teardown: `1.71 M` cyc (`949 K` iters, 65 reader sites -> conditional). Bake $O(N^2)$: `nbw <= 13`, `sum_j = 16,317`, `0.17 M` total bake -> trivial piggyback only. | **GO** (Sub-parts 1 & 3 strong GO; Sub-part 2 conditional; Sub-part 4 piggyback only) |
| **#5273** | 64-bit word-packed `must_not_be_macro` & `kind == 0/2` dep bitmasks in `wf_hdr_seg_ok_cold` (+ `wf_hdr_try_match_cold`) | Combined `>= 1.5 M` `musl` (or `>= 0.5 M` `Lua`) + word density & pass rate | `seg_ok` `1.44 M` + `try_match` `0.74 M` = **`2.18 M` self `musl`** (`0.58 M + 0.41 M = 0.99 M` `Lua`; `7.12 M`/`2.25 M` combined). `fast_id = 100.0%`. Pass rate **`95.44%` `musl` / `96.89%` `Lua`** (symbol loop reached on `95–97%` of calls). Compression: **`6.88×` `musl` / `6.79×` `Lua`** on `must_not_be_macro` symbols (`p95 81 -> 6` = `13.5×`), **`2.99×` `musl`** on `k0/k2` deps. **Idea 3 (4-way SIMD multi-variant):** `98.8%` `musl` / `87.7%` `Lua` check `<= 1` variant; `0` headers have 4 variants. | **GO** (Ideas 1 & 2 GO; **DROP Idea 3**) |

---

## Stock Uninstrumented Baseline (`perf stat -r 5`, `100.00%` Running Share)

All 18 passes (`3` corpora × `{pooled, --no-preamble-pool}` × `3` passes of `<= 4` events) ran at `100.00%` running share (`raw/perfstat/*.json`, `summary/stock_perf_stat.tsv`):

| Corpus | Mode | Total Cycles | User Cycles | Kernel Cycles | User Insns | L1D Misses | L2 DC Misses (`0x0864`) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `musl 1,336` | Stock pooled | **139.79 M** | 112.43 M | 27.17 M | 302.71 M | 8.01 M | 1.03 M |
| `musl 1,336` | `--no-preamble-pool` | 158.57 M | 138.16 M | 20.23 M | 445.64 M | 8.88 M | 0.80 M |
| `musl 1,336` | *Pool delta* | **-18.78 M (-11.8%)** | **-25.73 M (-18.6%)** | +6.94 M (+34.3%) | -142.93 M (-32.1%) | -0.87 M | +0.23 M |
| `Lua 33` | Stock pooled | **44.18 M** | 39.07 M | 5.09 M | 94.19 M | 1.01 M | 0.24 M |
| `Lua 33` | `--no-preamble-pool` | 42.26 M | 37.89 M | 4.35 M | 92.45 M | 0.97 M | 0.23 M |
| `Lua 33` | *Pool delta* | **+1.92 M (+4.5%)** | +1.18 M (+3.1%) | +0.74 M (+17.0%) | +1.73 M (+1.9%) | +0.05 M | +0.01 M |
| `c-testsuite 220` | Stock pooled | **14.72 M** | 9.17 M | 5.52 M | 21.20 M | 0.28 M | 0.04 M |
| `c-testsuite 220` | `--no-preamble-pool` | 15.10 M | 11.00 M | 4.06 M | 32.33 M | 0.40 M | 0.03 M |

**Key stock finding on `Lua 33`:** The existing preamble pool is **net slower by `+1.92 M` total cycles (`+4.5%`)** than `--no-preamble-pool`, because 20/23 prefix hits match only depth-1 `"lprefix.h"` (which is tiny and already fast via compositional header replay), while paying `7` captures (`1.12 M` cycles), `21` restores, and `+0.74 M` kernel cycles to zero `WfPrePool` mappings.

---

## Part A — Preamble Pool Coverage, Miss Reasons & Prefix-Tree Ceilings (#5225 + #5216)

### A.1 Mutually-Exclusive TU Breakdown (Stock Pool at `547ac4f1`)

Measured with `probe-preamble-wf-cc` (`rdpmc` `cycles:u`, 100% SHA-256 identical `.o` outputs; `summary/preamble_coverage_and_sim.tsv`):

| Category | `musl 1,336` Units | `musl` Pooled FE (`LEX+INT+PP+FS`) | `musl` Pooled Hdr-FE | `Lua 33` Units | `Lua` Pooled FE | `Lua` Pooled Hdr-FE | `ctest 220` Units |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Full preamble hit — restored | 644 (48.2%) | 6.38 M | 0.67 M | 0 (0.0%) | 0 | 0 | 51 (23.2%) |
| Full preamble hit — live capture reuse | 150 (11.2%) | 1.42 M | 0.02 M | 1 (3.0%) | 0.21 M | 0.04 M | 2 (0.9%) |
| Partial prefix hit (differing trailing `#include`s) | 298 (22.3%) | 28.73 M | 16.01 M | 23 (69.7%) | 16.65 M | 7.56 M | 4 (1.8%) |
| Miss — `first-or-full` (shared prefix exists in corpus) | 157 (11.8%) | 22.97 M | 15.79 M | 9 (27.3%) | 12.24 M | 7.57 M | 3 (1.4%) |
| Miss — `first-or-full` (zero shared prefix) | 79 (5.9%) | 10.03 M | 5.53 M | 0 | 0 | 0 | 2 (0.9%) |
| Miss — `no-block` (leading `#define` before first `#include`) | 1 (0.1%) | 0.18 M | 0.16 M | 0 | 0 | 0 | 0 |
| Miss — `no-block` (leading other `#if`/`#pragma`) | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Miss — `no-block` (no `#include` or C code first) | 7 (0.5%) | 0.01 M | 0 | 0 | 0 | 0 | 158 (71.8%) |
| Miss — `hoist-touched` | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Miss — `refused` (section bytes emitted; fell back to `prefix`) | *(2: `getc.c`, `putc.c`)* | — | — | 0 | 0 | 0 | 0 |
| Miss — differing `-D`/`-I` | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

*(Note: `probe-preamble-wf-cc` `rdpmc` stage totals include per-stage probe overhead (`159.3 M` vs stock `112.4 M` on `musl`, `43.4 M` vs `39.1 M` on `Lua`); all unperturbed cycle ceilings below are anchored to uninstrumented `perf stat` and `perf record`.)*

### A.2 Leading-`#define` Pooling Audit (#5216 Part b)

- **`musl 1,336`:** `185 / 1,336` units have a directive before their first `#include`: `144` `#define _GNU_SOURCE`, `37` `#define _BSD_SOURCE`, `2` `#define _GNU_SOURCE 1`, `1` `#define SYSCALL_NO_TLS 1`, and `1` `libc_calloc.c` (`#define calloc __libc_calloc; #define malloc __libc_malloc`). All `184` feature-test macros are semantically tested by musl headers (`<features.h>` / `<syscall.h>`) and are **already accepted in `canon`** by `wf_pre_block_scan_ex`. Only **1 unit** (`libc_calloc.c`, `0.18 M` FE cycles = **`0.13%`** of musl) misses due to leading `#define`.
- **`Lua 33`:** `33 / 33` units have leading `#define <file>_c` (+ `LUA_CORE` or `LUA_LIB`). Stock `wf_pre_block_scan_ex` **already hoists `30 / 33`** file-marker defines (`no-block = 0`). The remaining `3` (`ldebug.c`, `lstate.c`, `ltable.c`, all 8-char names never referenced in any `.h`) hit a bloom false positive in `pool->hdr_tested_bloom`; hoisting them would only match depth-1 `"lprefix.h"` for `< 0.03 M` cycles (`< 0.1%` of Lua).
- **Verdict for `#5216(b)`:** **NO-GO** (`<= 0.13%` ceiling vs `>= 3%` gate).

### A.3 Prefix-Tree Coverage & Sibling Restore Sharing Ceilings (#5225)

1. **Prefix-tree coverage (`tools/prefix_tree_sim.c`):** Stock `main` **already implements** longest-ready-prefix lookup (`bounds.lines[i]`), prefix capture on 3rd sight, and chained capture from the longest ready prefix (`98/98` ready candidates on `musl`, `4/4` on `Lua`).
   - **`musl 1,336` (`3,153` total leading `#include` lines):**
     - `stock_exact` (`t3` prefix / `t2` full): `796` full + `296` partial = `1,092` hits, `207` captures, `1,570` covered `#include` lines (`49.8%`), `40.93 M` gross / `23.51 M` net.
     - `5225_pfx_tree_d1_t2` (depth 1, `t2`): `504` full + `646` partial, `99` captures, `1,150` lines, `36.95 M` gross / `20.63 M` net (`-2.88 M` vs stock).
     - `5225_pfx_tree_d2_t2` (depth 2, `t2`): `719` full + `431` partial, `222` captures, `1,545` lines, `41.73 M` gross / `23.31 M` net (`-0.19 M` vs stock).
     - `5225_pfx_tree_dN_t2` (unlimited depth, `t2`): `796` full + `354` partial (`+58` hits), `258` captures (`+51`), `1,692` lines (`+122` lines = `+3.9%` of total lines), `42.46 M` gross (**`+1.54 M` gross**) / `23.37 M` net (**`-0.14 M` net** after `+51` captures + restores).
     - Why `online_t2` is bounded: `157` of `236` miss TUs are `sight #1` of a shared prefix (cannot be restored on sight #1 without compiling once), and `158 / 298` partial-prefix TUs are *already* at their maximal corpus-wide shared prefix.
   - **`Lua 33` (`356` total leading `#include` lines):**
     - Stock covers `34 / 356` (`9.6%`); online `dN_t2` covers `59 / 356` (`16.6%`, `+6` captures, `+0.19 M` gross, **`-0.05 M` net**). Even an impossible zero-cost offline oracle covers only `84 / 356` (`23.6%`), because each Lua `.c` file includes a distinct alphabetical subset of standard C `<...>` headers before `"lua.h"`.
2. **Sibling `!same_ent` LCA restore sharing (`summary/restore_transitions.tsv`):**
   - Total bracketed hardware PMU cost of ALL `985` `wf_pre_restore_cold` calls on `musl`: **`5.90 M` cycles** (`100.00%` running share).
   - Breakdown of all `985` `musl` restores (scaled to `5.90 M` unperturbed PMU cycles):
     - `same_ent` (`466` calls = `158` mac-clean + `308` mac-dirty): `42.0%` (`2.48 M` cyc; owned by `#5216(a)`).
     - `diff_ent` with shared LCA (`126` LCA-ready + `6` LCA-unready = **`132` calls**, mean `70.5%` prefix overlap): `16.3%` = **`0.96 M` cyc** (plus `<= 0.33 M` reset share -> **`<= 1.01 M` cyc gross ceiling** before rollback/suffix-apply overhead!).
     - `diff_ent` **unrelated** (`cp_lines == 0`, **`289 / 421 = 68.6%`** of `!same_ent` unit restores!): `31.9%` = `1.88 M` cyc (zero shareable state!).
     - `cap_chain_restore` (`98` calls): `9.8%` = `0.58 M` cyc.
   - On `Lua 33`: **`0 / 12`** `!same_ent` restores have any shared prefix (`0` cycles!).
3. **Verdict for `#5225`:** **NO-GO** — Combined prefix-tree + sibling LCA net ceiling is **`<= 1.0 M` cycles (`~0.7%` of `musl`)** and **`<= 0` on `Lua`**, far below the `>= 5%` (`>= 7.0 M` `musl` / `>= 2.0 M` `Lua`) gate.

---

## Part B — Warm Reset & Sticky Watermark Audit (#5216 Part a)

### B.1 Hardware PMU & Uninstrumented `perf record` Cross-Check

Bracketed zero-multiplexing `perf_event_open` passes (`100.0000%` running share, `raw/pmu_*/pmu_*.tsv`, inclusive of `memmove`/`memset` callees) cross-checked with uninstrumented `perf record` (`PERF_RECORD_THROTTLE == 0`, self only):

| Corpus & Function | Calls | PMU `cycles:u` (incl.) | `perf record` self `cycles:u` | PMU `instructions:u` | PMU `L1D-load-misses:u` | PMU `L2-DC-miss:u` (`0x0864`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `musl` `wf_engine_reset_warm` | 1,335 | **4.71 M** (`4.19%` user) | 3.01 M (`2.68%`) | 16.82 M (`5.56%`) | **1.27 M** (`15.9%` of musl) | 61.6 K (`6.0%`) |
| `musl` `wf_pre_restore_cold` | 985 | **5.90 M** (`5.25%` user) | 3.26 M (`2.90%`) | 13.65 M (`4.51%`) | **1.78 M** (`22.2%` of musl) | 147.4 K (`14.4%`) |
| **`musl` Combined** | — | **10.61 M** (`9.44%` user / `7.59%` total) | 6.27 M self | **30.47 M** (`10.1%`) | **3.05 M (`38.1%`)** | **209.0 K (`20.4%`)** |
| `Lua` `wf_engine_reset_warm` | 32 | **0.336 M** (`0.86%` user) | 0.297 M (`0.76%`) | 0.86 M | 70.7 K (`7.0%`) | 21.3 K (`8.8%`) |
| `Lua` `wf_pre_restore_cold` | 21 | **0.063 M** (`0.16%` user) | 0.039 M (`0.10%`) | 0.07 M | 3.6 K (`0.4%`) | 1.0 K (`0.4%`) |
| **`Lua` Combined** | — | **0.399 M** (`1.02%` user / `0.90%` total) | 0.336 M self | 0.93 M | 74.3 K (`7.3%`) | 22.3 K (`9.2%`) |

Sub-phase breakdown of `wf_engine_reset_warm` on `musl` (`5.29 M` `rdpmc` -> `4.71 M` PMU): `mac_scatter` (`33.3%`, `1.71 M` in `probe-hdr`), `dirty_lists` (`12.3%`), `proto_arr_hdr` (`12.0%`), `bitsets` (`10.3%`), `members` (`8.4%`), `predef_snap` (`8.0%`), `sections` (`1.9%`).

### B.2 Dirty vs Cleared Watermark Audit (`musl 1,335` warm resets, `Lua 32` warm resets)

| Table | `musl` Cleared Items | `musl` Post-Pre Dirty | `musl` Post/All | `musl` Cleared Bytes | `Lua` Cleared Items | `Lua` Post/All |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `macro_of_ident` + `mac_fast_id` | 945,996 | 421,529 | 44.6% | 9,459,960 B | 40,391 | 96.4% |
| `binds` | 292,010 | 95,218 | 32.6% | 2,336,080 B | 21,637 | 97.3% |
| `fn_proto_idx` | 229,104 | 69,776 | 30.5% | 458,208 B | 11,546 | 97.2% |
| `hdr_ino_ht` + `hdr_ang_ht` | 18,177 | 6,983 | 38.4% | 58,288 B | 2,845 | 95.4% |
| `ident_sym_idx` | 15,017 | 10,167 | 67.7% | 60,068 B | 2,217 | 99.8% |
| `ident_ty_extra` | 14,873 | 5,566 | 37.4% | 14,873 B | 1,953 | 97.2% |
| `members` (`member_l1` bits: 11,798) | 13,181 | 11,555 | 87.7% | 843,584 B | 3,920 | 100.0% |
| `tag_struct_id` | 7,983 | 3,467 | 43.4% | 31,932 B | 1,084 | 98.4% |
| `arr_ht` | 3,700 | 1,900 | 51.4% | 7,400 B | 332 | 92.8% |
| `is_macro_bits` + `is_defined_bits` | — | — | — | 3,930,000 B | — | (45,328 B) |
| `defined_bloom` (copied every reset) | — | — | — | 5,468,160 B | — | (131,072 B) |

### B.3 Critical Eligibility Catch on `same_ent` (Why Naive Sticky Reset Fails & How to Scope It)

- On `musl`, `same_ent` = `466 / 1,335` (`34.9%`) resets and `466 / 985` (`47.3%`) restores (`~4.12 M` combined `reset + restore` cycles).
- **Naive predicate (`pmut == 0 && !pre_mac_dirty && hoist == 0`) qualifies only `125 / 466` (`26.8%`) on `musl` and `0 / 5` (`0%`) on `Lua`!**
- Root cause from exact first-mutation site histogram (`summary/warm_reset_pmu_and_dirty.tsv`):
  - `pre_mac_dirty`: **`515 / 759` (`67.9%`)** fire in `wf_pp_materialize_macro_cold` (`c_wavefront_pp.c:7935` — monotonic lazy macro body parsing, NOT redefinition!), vs `126` in `wf_hdr_replay_seg_cold` (`3739`), `86` in `wf_pp_define_empty` (`2425`), `18` (`3915`), `14` (`2200`).
  - `pre_mut_mask`: **`229`** fire on `ce->guard_checked = true` (`c_wavefront_pp.c:10439`), **`213`** on `wf_materialize_lazy_struct` (`c_wavefront_lower.c:2504`), and **`190`** on `d->emitted = true` (`c_wavefront_lower.c:20493`).
- **Verdict for `#5216(a)`:** **GO (SCOPED)** — `10.61 M` cycles clears the `>= 2.0 M` `musl` gate by `5.3×`, **conditioned on** treating monotonic lazy materializations (`7935`, `2504`, `10439`) as sticky-safe (and resetting `inl_defs[0..pre_hwm_inl].emitted = false`), which lifts `same_ent` eligibility from `26.8%` to `~80%` (`~2.0–2.8 M` cyc target).

---

## Part C — Header-Segment Validation, Replay & Baking Census (#5272 + #5273)

### C.1 Uninstrumented `perf record` & `rdpmc` Cycles (Single-Unit Controls Verified `0`)

| Function | `musl 1,336` `perf record` Self | `musl` `rdpmc` Incl. | `Lua 33` `perf record` Self | `Lua` `rdpmc` Incl. | `ctest 220` Self | Single `sqlite3.c` / `lvm.c` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `wf_hdr_replay_seg_cold` | **5.51 M** (`4.90%` user) | 11.37 M | **1.55 M** (`3.98%` user) | 2.98 M | 0.16 M | **0** |
| `wf_hdr_seg_ok_cold` | **1.44 M** (`1.28%` user) | 2.25 M | **0.58 M** (`1.48%` user) | 0.89 M | 0.05 M | **0** |
| `wf_hdr_bake_mac_seg_cold` | **0.17 M** (`0.15%` user) | 0.26 M | **0.12 M** (`0.30%` user) | 0.11 M | 0.01 M | **0** |
| **Combined Gate Sum (`seg_ok + replay + bake`)** | **7.12 M (`6.33%` user)** | **13.88 M** | **2.25 M (`5.76%` user)** | **3.99 M** | **0.22 M** | **0** |
| `wf_hdr_try_match_cold` (seg 0 validation) | 0.74 M (`0.66%` user) | 2.95 M | 0.41 M (`1.05%` user) | 1.54 M | 0.04 M | **0** |
| `wf_cond_hdr_try_cold` | 2.19 M (`1.95%` user) | 3.18 M | 0.08 M (`0.21%` user) | 0.38 M | 0.01 M | **0** |

**Both `musl` (`7.12 M` self / `13.88 M` incl. vs `>= 1.5 M`) and `Lua` (`2.25 M` self / `3.99 M` incl. vs `>= 0.5 M`) clear the gate by `4.5×–9.3×`!**

### C.2 Opus Pre-Build Gate for `#5273` (`wf_hdr_seg_ok_cold` & `wf_hdr_try_match_cold`)

| Metric | `musl` `seg_ok` (`seg>=1`) | `musl` `try_seg0` (`seg=0`) | `Lua` `seg_ok` (`seg>=1`) | `Lua` `try_seg0` (`seg=0`) | `ctest` `seg_ok` |
| --- | ---: | ---: | ---: | ---: | ---: |
| Validations (`fast_id == true` %) | 11,379 (**100.0%**) | 8,379 (**100.0%**) | 4,115 (**100.0%**) | 4,627 (**100.0%**) | 338 (**100.0%**) |
| Pass rate | **95.44%** (10,860) | **98.04%** (8,215) | **96.89%** (3,987) | **83.90%** (3,882) | **94.97%** (321) |
| Failures (`kw` / `k0` / `k1` / `k2` / `sym`) | `0 / 439 / 0 / 79 / 1` | `0 / ... / 0` | `0 / 37 / 0 / 91 / 0` | `0 / ... / 0` | `0 / 2 / 0 / 15 / 0` |
| Dep count (`total` = `k0 + k1 + k2`) | `41,297` (`22,338+7,441+11,518`) | `12,753` (`10,635+956+1,162`) | `12,864` (`5,071+6,048+1,745`) | `16,429` (`10,913+2,650+2,866`) | `1,285` (`442+687+156`) |
| `k0+k2` presence deps -> distinct `u64` words | `33,856 -> 11,328` (**`2.99×`**) | `11,797 -> 9,200` (`1.28×`) | `6,816 -> 2,923` (**`2.33×`**) | `13,779 -> 7,412` (`1.86×`) | `598 -> 274` (`2.18×`) |
| `must_not_be_macro` syms (when loop reached) -> distinct `u64` words | `119,525 -> 17,376` (**`6.88×`**) | `23,672 -> 3,007` (**`7.87×`**) | `32,983 -> 4,860` (**`6.79×`**) | `6,194 -> 1,059` (**`5.85×`**) | `2,006 -> 286` (**`7.01×`**) |
| `sym_mnbm` per seg (`mean / p95 / max`) | `11.99 / 81.0 / 226` | — | `8.16 / 48.0 / 192` | — | `6.08 / 40.0 / 94` |
| `distinct_sym_w` per seg (`mean / p95 / max`) | `1.66 / 6.0 / 21` | — | `1.21 / 8.0 / 19` | — | `0.87 / 5.0 / 12` |
| Early-exit `fail_dep_idx` top buckets | `idx 0: 170, idx 1: 156, idx 2..7: 192` | `idx 3: 90, idx 4: 57` | `idx 2: 56, idx 1: 28, idx 0: 15` | `idx 2: 270, idx 0: 198, idx 1: 85` | `idx 1: 15` |

- **Multi-variant header frequency (`vcap = 4` check):**
  - `musl`: `238 / 242` (`98.3%`) headers have `1` variant (`1` has `2`, `3` have `3`, **`0` have `4`**); **`98.8%`** (`8,123/8,223`) of non-miss lookups inspect only `1` variant.
  - `Lua`: `149 / 160` (`93.1%`) headers have `1` variant (`8` have `2`, `3` have `3`, **`0` have `4`**); **`87.7%`** (`3,501/3,994`) inspect only `1` variant.
- **Verdict for `#5273`:** **GO for Ideas 1 & 2** (word-packed `must_not_be_macro` + `k0/k2` presence dep masks in both `wf_hdr_seg_ok_cold` and `wf_hdr_try_match_cold`); **NO-GO / DROP Idea 3** (4-way SIMD variant match).

### C.3 Opus Pre-Build Gate for `#5272` (`wf_hdr_replay_seg_cold`, `wf_hdr_bake_mac_seg_cold`, `wf_engine_reset_warm`)

| Metric | `musl` (given) | `musl` (shuffled) | `Lua` (given) | `Lua` (shuffled) | `ctest` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `replay_calls` (`cnt0` / `empty1` / `baked` / `slow`) | `19,075` (`5,325`/`4,365`/`6,701`/`4,013`) | `18,889` (`5,287`/`4,345`/`6,585`/`3,990`) | `7,869` (`2,984`/`560`/`1,964`/`2,540`) | `7,819` (`2,966`/`562`/`1,945`/`2,522`) | `628` (`247`/`37`/`149`/`233`) |
| Baked `sum_cnt` -> `sum_nbw` (compression) | `385,724 -> 16,238` (**`23.75×`**) | `383,023 -> 15,312` (**`25.01×`**) | `26,843 -> 2,595` (**`10.34×`**) | `26,707 -> 2,622` (**`10.19×`**) | `1,180 -> 176` (`6.70×`) |
| **Dual-check invariant (`moi != 0` iff `imb & bb != 0`)** | **`6,701 / 6,701` (0 mismatch)** | **`6,585 / 6,585` (0 mismatch)** | **`1,964 / 1,964` (0 mismatch)** | **`1,945 / 1,945` (0 mismatch)** | **`149 / 149` (0 mismatch)** |
| Contiguous `b_ids` (100%-contig macros / `run>=4` / `run>=8`) | **`85.83%`** / **`94.80%`** / `93.03%` | **`84.56%`** / **`94.74%`** / `92.96%` | **`44.63%`** / **`82.79%`** / `73.42%` | **`44.90%`** / **`82.83%`** / `73.45%` | `60.00%` / `72.88%` / `55.85%` |
| `any_ov != 0` / `any_low != 0` / `has_pdep` | `1,329` / `349` / `722` | `1,318` / `339` / `719` | `299` / `0` / `333` | `296` / `0` / `328` | `38` / `0` / `6` |
| `bake_calls` (`ok` / `abort`), `max_cnt`, `max_nbw` | `168` (`152`/`16`), `726`, **`13`** | `165` (`149`/`16`), `726`, `12` | `124` (`107`/`17`), `411`, **`7`** | `124` (`107`/`17`), `411`, `7` | `43` (`34`/`9`), `42`, `2` |
| `bake_sum_j` (`mean / p95 / max`) & `bake_cycles` | **`16,317`** (`81.9 / 300.6 / 5,057`), `0.26 M` | `16,003` (`80.0 / 265.0 / 4,553`), `0.28 M` | **`4,783`** (`44.6 / 142.3 / 1,718`), `0.11 M` | `4,801` (`44.7 / 141.1 / 1,652`), `0.14 M` | `258`, `0.02 M` |
| `reset_mac_iters_total` (`above_pre`) & `reset_mac_loop_cyc` | **`949,292`** (`424,825`), **`1.71 M`** | `949,993` (`426,728`), `1.79 M` | `40,391` (`38,920`), `0.085 M` | `40,835` (`39,336`), `0.086 M` | `18,886` (`2,798`), `0.042 M` |

- **Verdict for `#5272`:** **GO** — Sub-part 1 (bitmask-AND overlap + `bs->min_id <= sid_hwm`, `23.75×` fewer ops, invariant `17,344/17,344` verified) and Sub-part 3 (contiguous `b_ids` vector copy, `85.8%` of `musl` macros 100%-contiguous) are immediate **STRONG GO** wins targeting the `#1` header-replay hotspot (`5.51 M` self / `11.37 M` incl. `musl`, `1.55 M` self / `2.98 M` incl. `Lua`). Sub-part 2 (epoch-stamped `mac_of_id[]` teardown) is **CONDITIONAL GO** (`1.71 M` cyc on `musl`, requires auditing 65 reader sites). Sub-part 4 (`wf_hdr_bake_mac_seg_cold` $O(N^2)$ linear scan) is **TRIVIAL / PIGGYBACK ONLY** (`nbw <= 13`, `sum_j = 16,317`, `0.17 M` self total bake).

---

## Record Contents

- `provenance.txt` — Host, toolchain, commit (`547ac4f1`), corpus specs, and verification receipts.
- `summary/` — Machine-readable summary TSVs (`decision_gates.tsv`, `stock_perf_stat.tsv`, `perf_record_functions.tsv`, `preamble_coverage_and_sim.tsv`, `restore_transitions.tsv`, `warm_reset_pmu_and_dirty.tsv`, `hdr_replay_validation_baking.tsv`).
- `raw/` — All 18 `perf stat -j` JSONs, 9 uninstrumented `perf record` flat reports + throttle log, `--perf-stages` outputs, stock traces, per-TU/reset/restore/leading-directive TSVs, bracketed PMU TSVs, header-replay summary & event TSVs, lock/loadavg/`ps` hygiene logs, and stock reference `.o` `SHA256SUMS`.
- `tools/` — C corpus generator, C probes (`probe_preamble.h`, `probe_hdr_replay.h`), patchers, standalone C prefix-tree simulator (`prefix_tree_sim.c`), runners, and analyzers.
- `SHA256SUMS` — Integrity hashes for every file in this record.

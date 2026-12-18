# Wavefront Phase 1A `0C` Front-End Pre-Build Census (`#5271`, `#5243`, `#5233`) on the Ryzen 7 9700X

[Compiler revision `b8f097da`](https://github.com/buster14a/buster/tree/b8f097da6f4937499514a7a40a79bbbe9b19a097) (clean post-`#5369` `T1L` OOB fix & post-`#5368` `-MD` replay `origin/main`) · Issues: [#5271](https://github.com/buster14a/buster/issues/5271) · [#5243](https://github.com/buster14a/buster/issues/5243) · [#5233](https://github.com/buster14a/buster/issues/5233)

**Measurement-only pre-build census** on `benchpress` (AMD Ryzen 7 9700X). Zero production edits were made to `buster14a/buster`; every build used a clean `git archive` export of `origin/main` (`b8f097da6f4937499514a7a40a79bbbe9b19a097`) under `~/buster-fast-bench/census-5271-5243-5233-fe/`.

## Executive Decision Gate Summary

| Issue / Sub-part | Decision Gate | Measured Key Result (`9700X`) | Verdict |
|---|---|---|---|
| **Part A — `#5271`** (`wf_handle_directive` `#define` bursts & registration) | Unbatched `#define` reg + intern `>= 1.5 M` cyc on `musl` (or `>= 1.0 M` on `sqlite3`/`raddbg`) **AND** `>= 50%` of `#define`s in runs `>= 4` | **`musl 1,336`:** **`5.262 M` cyc (`4.67%` total)** in `#define` name-intern + macro-table writes (`99.5%` of `t1m24` & `96.6%` of `t1s8` from `#define`), **`80.12%`** in-loop runs `>= 4` (`75.38%` `>= 8`). **`raddbg`:** **`4.369 M` cyc (`2.70%` total)**, **`77.60%`** in-loop `>= 4` (`82.64%` logical). | **STRONG GO** (both gates exceeded by 3.5–4.5×) |
| **Part B — `#5243`** (`wf_intern_batch_t1s_4w` `TZCNT` / 8-wide `VPMULLQ`) | Either surgical `TZCNT` or 8-wide `VPMULLQ` beats stock by `>= 0.5%` repeatable 3-placement cold wall (or `>= 1.0 M` `INTERN` cyc) on `sqlite3`/`musl`/`raddbg` with zero regressions | **All 3 prototypes regressed 7/7 corpus medians** across 3 placements: `v1_tzcnt` `+0.23%..+1.27%` (`INTERN +0.37..+1.06 M`), `v2_vpmullq8` `+0.45%..+1.70%` (`INTERN +0.63..+1.51 M`), `v3_vpcomp` (8-wide `VPMULLQ` keeping stock `VPCOMPRESSQ`) `+0.22%..+1.08%` (`21/21` pairs slower, `INTERN +0.47..+1.17 M`). | **NO-GO** (stock 21-insn loop is at Zen 5 floor) |
| **Part C1 — `#5233` Part A** (`T1L` `>24 B` post-`#5369`) | Self cycle ceiling `>= 0.8 M` cyc (`>= 1%` `INTERN` or `>= 0.5%` total) AND headroom above post-`#5369` floor | `#5369` OOB fix live (`wf_pp_intern_baked_zmm56` hits `65.2–76.5%` on RAD vs `0%` pre-`#5369`). `T1L` hits `89.6%` on `raddbg` (`2.467 M` cyc, `1.53%`), `wf_intern_l2` probe depth is **`100.00%` depth 1** on 6/7 corpora and **`99.81%` depth 1** (`max=2`) on `raddbg`. Per `#5322` / PR `#5369`, 18 `T1L` layouts proved stock is already at the Zen 5 floor. | **NO-GO** (already at post-`#5369` floor) |
| **Part C2 — `#5233` Part B** (`wf_intern_chunk64` int stream unification vs `wf_parse_ints_batch`) | Uninstrumented self cycle ceiling `>= 0.8 M` cyc (`>= 1%` `INTERN` or `>= 0.5%` total) on `>= 1` major corpus | `wf_intern_chunk64` `k_r1` (`int2/3/4p` emission) is only **`0.219 M` cyc (`0.14%` total)** on `raddbg` and `<= 0.050 M` on all other 6 corpora (`0.401 M` total including `int1`). However, `wf_parse_ints_batch` is **`1.458 M` cyc (`0.90%` total, `7.1%` `INTERN`)** on `raddbg`, with **`0.948 M` (`65.0%`)** in `int4p` (`72,442` literals). | **NO-GO** for `chunk64` unification; **CONDITIONAL GO** only if rescoped to `wf_parse_ints_batch` `int4p` |
| **Part C3 — `#5233` Part C** (`wf_intern_mark_batch_macros_cold`) | Uninstrumented self cycle ceiling `>= 0.8 M` cyc (`>= 1%` `INTERN` or `>= 0.5%` total) on `>= 1` major corpus | **`musl 1,336`:** **`1.247 M` cyc (`1.11%` total!)**, `4.402 M` insns, `28.45 K` L1D, `6.32 K` L2DC, `15.28 K` branch misses (`1.48%` of all musl bmiss); `61.35%` of calls mark zero tokens (`7,114/11,595`), `95.92%` of marked tokens expand. **`Lua 33`:** **`0.325 M` cyc (`0.83%` total)**, `67.01%` zero-mark calls. `0` calls on single-TU corpora. | **STRONG GO** (exceeds `0.8 M` / `0.5%` gate on `musl`) |

---

## Host, Toolchain, Hygiene & Parity Receipts

Receipts: [`provenance.txt`](provenance.txt), [`summary_hygiene.tsv`](summary_hygiene.tsv), [`ref_objects.sha256`](ref_objects.sha256).

- **Host & pinning:** `benchpress` — AMD Ryzen 7 9700X (8 physical cores), Linux `6.18.50-2-lts`, `taskset -c 2`, SMT sibling offline (`cpu10/online=0`), governor `performance`, `perf 7.2.9-1` (`perf_event_paranoid=-1`).
- **Compiler:** Pinned CI Clang `23.1.4` (`efdd1dbd089b99bf...`) at `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`. Uninstrumented `perf stat`/`record`/`annotate` used `buster-wf-cc-stock-g` (`-g`); paired cold timings used non-`-g` `cc_*` binaries.
- **Locking:** All **136** build, parity, `perf`, and `wf_bench` commands held `~/buster-fast-bench/exclusive.sh` per run (`EXCLUSIVE_OWNER=agy-5271-5243-5233`). All 9 settle notices settled to `<= 0.03` busy CPUs before timing started (exact notices preserved in [`provenance.txt`](provenance.txt)).
- **Zero multiplexing & zero throttling:**
  - **22/22** `perf stat -j -r 5` JSON files (`<= 4` hardware PMCs/pass, direct invocation with zero wrapper) recorded **`pcnt-running == 100.00%`** on every event.
  - **43/43** `perf record` captures (35 uninstrumented single-event captures + 8 DWARF `--call-graph dwarf,4096` captures; AMD Zen 5 PMU does not support `--call-graph lbr` on `cycles:u`) recorded **`PERF_RECORD_THROTTLE == 0`** (`perf report -D`).
- **100% `.o` byte-identity (`1,374/1,374` objects across all 7 canonical corpora):**
  - Read-only census probe (`patches/probe_fe.h`, `patches/apply_probe_fe.py`): `1,373/1,374` exact SHA-256 match vs [`ref_objects.sha256`](ref_objects.sha256); the 3-byte diff in `lnk/lnk.o` at `0x1d3cfa` was verified via `cmp -l` + `strings` to be `lnk_config.c:1112`'s `__TIME__` (`"08:19:47"` vs `"08:27:41"`).
  - `#5243` disposable arms `v1_tzcnt`, `v2_vpmullq8`, `v3_vpcomp`: **`1,374/1,374` exact SHA-256 match** (including same-second `cmp -s` `lnk.o` verification).

### Uninstrumented 7-Corpus Baselines (`summary_hygiene.tsv`)

| Corpus | Objects | `perf stat` min running | Max throttle (5 ev) | Total `cycles:u` (M) | `instructions:u` (M) | IPC | `branch-misses:u` (K) | `L1D-misses:u` (K) | `L2-DC-misses:u` (`0x64/0x08`, K) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 1 | 100.00% | 0 | 42.829 | 97.153 | 2.27 | 633.98 | 806.90 | 128.51 |
| `shell` | 1 | 100.00% | 0 | 15.112 | 35.096 | 2.32 | 208.94 | 270.87 | 44.09 |
| `lua` | 33 | 100.00% | 0 | 38.981 | 94.313 | 2.42 | 517.68 | 1,022.13 | 242.91 |
| `musl` | 1,336 | 100.00% | 0 | 112.570 | 302.956 | 2.69 | 1,032.02 | 8,068.99 | 1,021.24 |
| `radbin` | 1 | 100.00% | 0 | 44.085 | 130.022 | 2.95 | 427.66 | 1,098.24 | 186.14 |
| `lnk` | 1 | 100.00% | 0 | 56.369 | 156.434 | 2.78 | 614.91 | 1,371.77 | 236.29 |
| `raddbg` | 1 | 100.00% | 0 | 161.758 | 492.191 | 3.04 | 1,222.16 | 4,382.01 | 631.49 |

---

## Part A — `#5271`: `wf_handle_directive` `#define` Registration L2-Miss & Burst Profile → **STRONG GO**

Receipts: [`summary_5271_directives_and_bursts.tsv`](summary_5271_directives_and_bursts.tsv), [`raw/perf_uninst/`](raw/perf_uninst/), [`raw/dwarf_cg/`](raw/dwarf_cg/), [`raw/probe/`](raw/probe/).

### 1. Uninstrumented Cycles, L2 DC Misses, and `(a)/(b)/(c)/(d)` Decomposition

`perf annotate --stdio -l` decomposes `wf_handle_directive` + `wf_register_define` + `wf_register_define_empty` + `wf_pp_define_full_cold` into:
- **(a) Dispatch / lexing:** `wf_handle_directive` keyword dispatch, `while (running)` loop, `#define` name scanning (`c_wavefront_lex.c:3291–3424, 3712–3764`).
- **(b) Macro-name interning:** inline T1S/T1M fast lookup inside `wf_register_define*`/`wf_pp_define_full_cold` (`b_in`) **plus** external cold interners (`b_ext`: `#define`-attributed share of `wf_t1_intern_24_entry_cold`, `wf_t1s_intern_8_cold`, and `wf_intern_l2` measured by DWARF `--call-graph dwarf,4096`).
- **(c) Macro-table writes:** `macro_of_ident`, `mac_fast_id`, `is_macro_bits`, `defined_bloom`, `ident_mac_ver`, `macros[]`.
- **(d) Body parsing / materialization:** inline integer/token body scan (`wf_handle_directive`) and full body materialization (`wf_pp_define_full_cold`).
- **(e) Non-`#define` directives:** `#ifdef/#ifndef/#if/#else/#elif/#endif/#undef` inside `wf_handle_directive`.

| Corpus | `wf_handle_directive` self (M cyc / % / L1D K / L2DC K) | `wf_register_define*` (M / L2DC K) | `wf_pp_define_full_cold` (M / L2DC K) | `(a)` Disp/Lex (M) | `(b)` Name Intern inline + ext (M) | `(c)` Table Writes (M) | `(d)` Body Parse (M) | `(e)` Other Dir (M) | **`(b)+(c)` Total (M / %)** | DWARF CG `#define` Share (`t1m24` / `t1s8` / `l2`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl 1,336`** | **3.732** (3.32% / 113.1K / 19.1K) | 1.227 (8.0K) | 1.901 (6.3K) | 2.615 | 0.996 + **3.170** | **1.096** | 1.744 | 0.409 | **5.262 M (4.67%)** | **99.5% / 96.6% / 85.7%** |
| **`raddbg`** | **2.491** (1.54% / 64.9K / 12.6K) | 0.766 (3.8K) | 0.790 (4.6K) | 2.001 | 0.510 + **3.215** | **0.644** | 0.593 | 0.298 | **4.369 M (2.70%)** | **94.3% / 100.0% / 51.1%** |
| `lnk` | 1.122 (1.99% / 36.2K / 6.1K) | 0.180 (0.4K) | 0.427 (3.3K) | 0.781 | 0.174 + 0.562 | 0.200 | 0.287 | 0.288 | 0.936 M (1.66%) | 94.6% / 60.0% / 8.6% |
| `radbin` | 1.136 (2.58% / 38.2K / 6.7K) | 0.117 (0.7K) | 0.485 (2.8K) | 0.780 | 0.190 + 0.540 | 0.154 | 0.356 | 0.258 | 0.884 M (2.01%) | 85.7% / 90.0% / 18.1% |
| `sqlite3` | 0.931 (2.17% / 31.3K / 3.9K) | 0.121 (0.8K) | 0.247 (1.0K) | 0.664 | 0.111 + 0.459 | 0.086 | 0.226 | 0.211 | 0.655 M (1.53%) | 96.6% / 100.0% / 65.2% |
| `lua 33` | 1.055 (2.71% / 32.0K / 6.0K) | 0.140 (1.0K) | 0.315 (2.4K) | 0.805 | 0.150 + 0.322 | 0.155 | 0.197 | 0.203 | 0.627 M (1.61%) | 84.1% / 66.7% / 0.0% |
| `shell` | 0.620 (4.10% / 19.6K / 2.3K) | 0.067 (0.4K) | 0.167 (0.6K) | 0.427 | 0.079 + — | 0.070 | 0.149 | 0.129 | 0.149 M+ (0.99%+) | — |

- **L2 DC miss confirmation (DWARF call-graph on `cpu/event=0x64,umask=0x08/u`):**
  - On `musl 1,336`, `wf_t1_intern_24_entry_cold` (`15.10 K` L2DC misses) has **`94.6%`** of its L2DC misses from `#define` registration, and `wf_t1s_intern_8_cold` (`3.46 K`) has **`100.0%`**; combined with `b_in` (`4.79 K`) and `c_tbl` (`5.79 K`), `#define` registration + name-interning accounts for **`~29.7 K` L2 DC misses** (`~48%` of all directive L2DC misses).
  - On `raddbg`, **`100.0%`** of `wf_t1_intern_24_entry_cold` (`8.55 K`) and **`100.0%`** of `wf_t1s_intern_8_cold` (`1.94 K`) L2DC misses come from `#define` registration (`~21.5 K` L2DC misses in `(b)+(c)` including `51.1%` of `wf_intern_l2`).

### 2. `#define` Consecutive Burst Run-Length Distribution

| Corpus | Total `#define`s | Name Tier (`T1S` / `T1M 9–24B` / `T1L`) | In-Loop Run `1` | `2..3` | `4..7` | `8..15` | `>= 16` | **In-Loop `>= 4`** | **In-Loop `>= 8`** | Logical `>= 4` (across comments) | Max Run (in-loop) | Comment-Gap Exits |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl 1,336`** | 61,071 | 14,893 / **43,152** / 3,030 | 9,520 | 2,623 | 2,892 | 20,927 | 25,109 | **80.12%** | **75.38%** | 80.15% | 1,416 | 55 |
| **`raddbg`** | 26,415 | 2,609 / **19,460** / 4,352 | 3,782 | 2,134 | 2,330 | 2,734 | 15,435 | **77.60%** | **68.78%** | 82.64% | 411 | 1,379 |
| `sqlite3` | 5,241 | 834 / 4,050 / 357 | 1,301 | 724 | 777 | 993 | 1,446 | **61.36%** | 46.54% | 68.52% | 109 | 268 |
| `shell` | 3,582 | 668 / 2,727 / 187 | 1,039 | 535 | 519 | 561 | 928 | **56.06%** | 41.57% | 63.85% | 109 | 191 |
| `lnk` | 8,559 | 1,401 / 6,294 / 864 | 2,531 | 1,247 | 993 | 1,024 | 2,764 | **55.85%** | 44.26% | 63.33% | 222 | 476 |
| `radbin` | 8,446 | 1,341 / 6,227 / 878 | 2,527 | 1,212 | 977 | 1,010 | 2,720 | **55.73%** | 44.16% | 63.23% | 222 | 470 |
| `lua 33` | 6,692 | 1,987 / 4,581 / 124 | 3,234 | 1,085 | 1,293 | 739 | 341 | 35.46% | 16.14% | 48.27% | 34 | 247 |

**Architectural takeaway for `#5271`:** The existing `while (running)` loop in `wf_handle_directive` already keeps consecutive `#define`s inside the directive handler without returning to `wf_lex_tile_core`, **but it executes name-interning (`71–74%` T1M `9–24 B`) and macro-table updates (`macro_of_ident`, `mac_fast_id`, `is_macro_bits`, `defined_bloom`, `macros[]`) strictly one `#define` at a time**, exposing the full serial L2/L3 latency of `wf_t1_intern_24_entry_cold` and macro-table writes on every line. Staging an 8–16-wide batch of consecutive simple `#define`s (`empty`, `int`, and short object-like) inside `while (running)` — computing hashes via SIMD, software-prefetching T1M/T1S/L2 sets + `macro_of_ident[id]`/`mac_fast_id[id]`, and batch-inserting — directly targets **`5.262 M` cycles (`4.67%` total)** on `musl 1,336` and **`4.369 M` cycles (`2.70%` total)** on `raddbg`.

---

## Part B — `#5243`: `wf_intern_batch_t1s_4w` `TZCNT` & 8-Wide `VPMULLQ` Micro-Floor → **NO-GO**

Receipts: [`summary_5243_t1s_profile_and_ab.tsv`](summary_5243_t1s_profile_and_ab.tsv), [`raw/ab_5243/`](raw/ab_5243/), [`patches/5243_v1_tzcnt.patch`](patches/5243_v1_tzcnt.patch), [`patches/5243_v2_vpmullq8.patch`](patches/5243_v2_vpmullq8.patch), [`patches/5243_v3_vpmullq8_vpcomp.patch`](patches/5243_v3_vpmullq8_vpcomp.patch).

### 1. Uninstrumented `wf_intern_batch_t1s_4w` Profile & Batch / Miss-Mask Distribution

| Corpus | Self `cycles:u` (M / %) | `insns` (M) | IPC | `L1D` (K) | `L2DC` (K) | `bmiss` (K) | Idents | Misses (%) | Cyc/id | `count <4 / 4..7 / 8..15 / >=16` (% idents) | 4w zero-miss | 8w zero-miss | `count%8` tail |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|---:|---:|
| `raddbg` | 3.257 (2.01%) | 7.319 | 2.25 | 96.07 | 20.17 | 15.58 | 372,216 | 5,992 (1.61%) | 8.75 | `0.1 / 0.3 / 0.8 / 98.8%` | 94.66% | 91.24% | 2.27% |
| `musl 1,336` | 2.213 (1.97%) | 6.039 | 2.73 | 58.60 | 21.22 | 11.84 | 229,040 | 3,751 (1.64%) | 9.66 | `5.3 / 6.4 / 4.2 / 84.2%` | 94.62% | 91.36% | 16.13% |
| `lnk` | 1.522 (2.70%) | 3.203 | 2.10 | 55.15 | 8.73 | 9.17 | 211,299 | 3,891 (1.84%) | 7.20 | `0.1 / 0.2 / 0.7 / 98.9%` | 93.82% | 89.90% | 2.06% |
| `sqlite3` | 1.465 (3.42%) | 5.285 | **3.61** | 42.77 | 9.90 | 6.76 | 207,487 | 4,269 (2.06%) | **7.06** | `0.1 / 0.1 / 0.3 / 99.5%` | 93.25% | 89.13% | 1.21% |
| `radbin` | 1.339 (3.04%) | 3.147 | 2.35 | 41.32 | 7.89 | 7.55 | 168,847 | 3,547 (2.10%) | 7.93 | `0.2 / 0.3 / 1.1 / 98.5%` | 93.10% | 89.00% | 2.44% |
| `shell` | 0.490 (3.24%) | 0.843 | 1.72 | 9.28 | 2.91 | 4.08 | 49,324 | 2,247 (4.56%) | 9.93 | `0.3 / 0.3 / 0.8 / 98.7%` | 85.59% | 78.20% | 2.04% |
| `lua 33` | 0.400 (1.03%) | 1.054 | 2.63 | 15.03 | 6.36 | 2.62 | 53,065 | 1,933 (3.64%) | 7.54 | `0.8 / 0.9 / 1.1 / 97.3%` | 88.65% | 82.09% | 3.97% |

### 2. Disposable 3-Placement Paired Cold A/B (`wf_bench --cpu 2 --reps 21 --pair`, `#5266` + `#5237`)

Three disposable prototypes were verified at `1,374/1,374` `.o` SHA-256 parity and paired against stock across 3 placements (`WF_PAD_BYTES={0,1040,2096}`; for `v3_vpcomp`, an additional in-TU `.text.wf_hot_fe` pad `{0,320,1088}` moved `wf_intern_batch_t1s_4w` cleanly across 3 distinct 4 KiB page offsets `0xfc0`, `0x000`, `0xa00` with identical `mod 4096` alignment in `stock` and `v3`, verified in [`raw/ab_5243/nm_placements_v3.txt`](raw/ab_5243/nm_placements_v3.txt)):

- **`v1_tzcnt`:** Surgical `st->dk[_tzcnt_u32(m) & 3u]` replacing `VPCOMPRESSQ`.
- **`v2_vpmullq8`:** 8-wide `VPMULLQ` hash + branch-free miss-mask + `TZCNT` scalar load + `wf_intern_t1s_miss8_cold`.
- **`v3_vpcomp`:** 8-wide `VPMULLQ` hash + branch-free miss-mask **keeping stock's `VPCOMPRESSQ + VMOVD + VPEXTRB` hit path** (zero `TZCNT`, register-extracted `sidx` pairs avoiding stack STLF on the critical path).

| Corpus | Stock Cold Med (ms) | `v1_tzcnt` Med (3-pad range) | `v2_vpmullq8` Med (3-pad range) | `v3_vpcomp` Med (3-pad range) | `--perf-stages` `INTERN` Stock (M) | `Δ INTERN` (`v1` / `v2` / `v3`, M) | `INTERN` `BE_STAL` (`st / v1 / v2 / v3`, M) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | 8.339 | **+1.27%** (`+1.24..+1.32%`) | **+1.70%** (`+1.55..+1.72%`) | **+1.08%** (`+0.95..+1.38%`) | 3.639 | `+0.534 / +0.759 / +0.519` | `4.84 / 9.36 / 10.50 / 8.91` |
| **`raddbg`** | 34.833 | **+0.67%** (`+0.51..+0.74%`) | **+0.89%** (`+0.71..+1.01%`) | **+0.52%** (`+0.49..+0.68%`) | 20.350 | `+1.063 / +1.505 / +1.173` | `44.65 / 53.41 / 53.69 / 50.98` |
| **`musl 1,336`** | 25.325 | **+0.23%** (`-0.11..+0.45%`) | **+0.45%** (`-0.01..+0.82%`) | **+0.23%** (`+0.23..+0.44%`) | *(stat `cyc:u`)* | `+0.419 / +1.119 / +0.796` | *(bmiss `+3K / +8K / +13K`)* |
| `radbin` | 9.545 | **+0.91%** (`+0.58..+1.07%`) | **+1.12%** (`+0.99..+1.16%`) | **+0.76%** (`+0.63..+0.85%`) | 5.726 | `+0.372 / +0.632 / +0.474` | `6.34 / 9.92 / 10.72 / 9.36` |
| `lnk` | 12.045 | **+0.93%** (`+0.56..+0.97%`) | **+1.02%** (`+0.94..+1.28%`) | **+0.81%** (`+0.73..+0.88%`) | 6.395 | `+0.433 / +0.823 / +0.499` | `8.39 / 12.50 / 13.80 / 11.32` |
| `shell` | 3.150 | **+0.71%** (`+0.17..+0.90%`) | **+0.88%** (`+0.86..+1.37%`) | **+0.72%** (`+0.42..+0.87%`) | — | — | — |
| `lua 33` | 7.802 | **+0.47%** (`+0.13..+0.47%`) | **+0.51%** (`+0.22..+0.64%`) | **+0.22%** (`+0.11..+0.43%`) | *(stat `cyc:u`)* | `+0.155 / +0.352 / +0.529` | — |

### 3. Exact Zen 5 Microarchitectural Root Cause (`objdump -d`)

1. **Why surgical `TZCNT` (`v1_tzcnt`) loses `+0.53..+1.06 M` `INTERN` cycles:** Inspection of [`raw/ab_5243/disasm_stock_t1s.txt`](raw/ab_5243/disasm_stock_t1s.txt) shows stock **does NOT emit `VMOVQ` (XMM→GPR)** at all! Clang lowers the hit path to **4 vector instructions** (`vmovdqa 0x20(%rax),%ymm0; vpcompressq %ymm0,%ymm0{%k1}{z}; vmovd %xmm0,(%r10,%rsi,4); vpextrb $4,%xmm0,(%r14,%rsi,1)`), where `vmovdqa` speculatively loads `st->dk` **in parallel with `vpcmpeqq`** (zero address dependency on `%k1`, zero mask-to-GPR transfer). Replacing it with `TZCNT` emits **+4 instructions/iter** (`kmovd; movzbl; tzcnt; and $3; mov 0x20(%rax,%rcx,8); shr $32`) and turns `st->dk` into a **dependent address load** serialized behind `st->k → vpcmpeqq → kmovd → tzcnt → and → load`, nearly **doubling** `INTERN` `BE_STAL` on `sqlite3` (`4.84 M → 9.36 M`).
2. **Why 8-wide `VPMULLQ` + branch-free miss-mask (`v3_vpcomp`) STILL loses `+0.52..+1.17 M` `INTERN` cycles:** Stock's entire inner loop is **21 instructions (96 bytes)** with zero stack spills; Zen 5's 448-entry ROB already overlaps ~20 independent iterations in flight (`IPC = 3.61` on `sqlite3`, `7.06 cyc/ident`). Even keeping `VPCOMPRESSQ` and eliminating `TZCNT`, `v3_vpcomp` cuts `0.34–0.61 M` branches **yet increases `branch-misses` (`+3.3 K` on `raddbg`, `+13 K` on `musl`)** — because a 1.6% per-identifier miss branch (`98.4%` not-taken) becomes an **8.8–10.9% taken** per-8-chunk branch that mispredicts more often — while adding `+0.40–0.74 M` instructions, `+1.20–2.16 M` L1D loads (packing `vk8`, saving `offs8`/`keys8`, reloading `p[j]`/`keys8[j]`), and `+4.06–6.33 M` `BE_STAL`.

---

## Part C — `#5233`: Independent Sub-Part Census (`T1L`, `chunk64` Integers, `mark_batch_macros_cold`)

Receipts: [`summary_5233_t1l_ints_macromark.tsv`](summary_5233_t1l_ints_macromark.tsv), [`raw/perf_uninst/`](raw/perf_uninst/), [`raw/probe/`](raw/probe/), [`raw/dwarf_cg/`](raw/dwarf_cg/).

### C1 (`#5233` Part A) — Post-`#5369` `T1L` `>24 B` Census → **NO-GO**

| Corpus | `T1L` Lookups | `T1L` Hits (%) | `T1L` Misses | `wf_pp_intern_baked_zmm56` Hits / Calls (%) | `L2` Probe Depth (`1 / 2 / 3 / >=4`, max) | `wf_intern_batch_t1l` Self (M / % / L1D K / L2DC K) | `wf_intern_l2` Self (M / L1D K / L2DC K) |
|---|---:|---:|---:|---:|---|---:|---:|
| **`raddbg`** | 119,711 | 107,257 (**89.60%**) | 12,454 | 1,285 / 1,970 (**65.23%**) | `12,430 / 24 / 0 / 0` (max **2**, 99.81% depth 1) | **2.467 M** (1.53% / 212.0K / 20.8K) | 1.325 M (28.8K / 10.9K; 48.9% from `T1L`) |
| `lnk` | 14,112 | 8,773 (62.17%) | 5,339 | 499 / 715 (**69.79%**) | `5,339 / 0 / 0 / 0` (max **1**, 100.0%) | 0.347 M (0.62% / 38.8K / 10.3K) | 0.401 M (8.5K / 5.2K) |
| `radbin` | 11,201 | 6,452 (57.60%) | 4,749 | 829 / 1,084 (**76.48%**) | `4,749 / 0 / 0 / 0` (max **1**, 100.0%) | 0.276 M (0.63% / 29.8K / 7.5K) | 0.424 M (7.7K / 3.9K) |
| `musl 1,336` | 976 | 854 (87.50%) | 122 | 1 / 16 (6.25%) | `122 / 0 / 0 / 0` (max **1**, 100.0%) | 0.040 M (0.04% / 4.1K / 0.9K) | 0.171 M (4.7K / 1.6K) |
| `sqlite3` | 2,121 | 1,437 (67.75%) | 684 | 5 / 8 (62.50%) | `684 / 0 / 0 / 0` (max **1**, 100.0%) | 0.040 M (0.09% / 7.2K / 2.2K) | 0.096 M (0.8K / 0.9K) |
| `lua 33` | 206 | 131 (63.59%) | 75 | 5 / 8 (62.50%) | `75 / 0 / 0 / 0` (max **1**, 100.0%) | 0.010 M (0.03% / 0.2K / 0.1K) | 0.010 M (0.3K / 0.1K) |
| `shell` | 403 | 242 (60.05%) | 161 | 3 / 5 (60.00%) | `161 / 0 / 0 / 0` (max **1**, 100.0%) | 0.006 M (0.04% / 0.3K / 0.4K) | 0.030 M (0.3K / 0.2K) |

- `#5369`'s `T1L` OOB fix is confirmed active: `wf_pp_intern_baked_zmm56` now hits `65.2–76.5%` on RAD corpora (vs `0.00%` pre-`#5369`).
- `L2` probe chains on `T1L` misses are essentially zero-collision (`100.00%` depth 1 on 6/7 corpora; `99.81%` depth 1, max 2 on `raddbg`). Combined with `#5322` / PR `#5369`'s 18-variant 9700X proof that 2-way/MRU/1-pass `T1L` layouts cannot beat stock (2-way saves only 649 misses on `raddbg` while adding `+1.21 M` insns), **`#5233` Part A is NO-GO**.

### C2 (`#5233` Part B) — `wf_intern_chunk64` Integer Batching vs `wf_parse_ints_batch` → **NO-GO for `chunk64` unification; CONDITIONAL GO only if rescoped to `wf_parse_ints_batch` `int4p`**

Exact PC-range decomposition of `wf_intern_block` (`0x4a6445–0x4a647f` full + tail for `int1`; `0x4a6792–0x4a6850` full + tail for `k_r1` `int2/3/4p`) and `wf_parse_ints_batch` (`0x4a7a51–0x4a7f8a` for `int4p`):

| Corpus | `c64` Chunks | `k_r1` Active (%) | `int1 / int2 / int3 / int4p` Tokens | `dec_blk` / `hex16` Tokens | `wf_intern_block` Total (M) | **`c64_int1` (M)** | **`c64_r1` (`int2/3/4p`, M)** | `wf_parse_ints_batch` Total (M) | **`ints_batch` `int4p` (M)** | `dec_blk` / `hex16` / `slow_ext` (M) |
|---|---:|---:|---|---:|---:|---:|---:|---:|---:|---|
| **`raddbg`** | 46,764 | **47.94%** | `85,826 / 15,668 / 17,448 / 72,442` | `768 / 11,072` | 1.908 | 0.182 | **0.219** (0.14%) | **1.458** (0.90%) | **0.948** (65.0%) | `0.097 / 0.061 / 0.280` |
| `musl 1,336` | 21,467 | 12.52% | `14,553 / 3,225 / 837 / 6,948` | `83,072 / 0` | 1.398 | 0.020 | **0.050** (0.04%) | 0.463 (0.41%) | 0.252 | `0.171 / 0.000 / 0.201` |
| `lnk` | 12,293 | 10.00% | `16,148 / 2,321 / 451 / 3,707` | `154 / 688` | 0.608 | 0.067 | **0.020** (0.04%) | 0.234 (0.42%) | 0.087 | `0.000 / 0.007 / 0.040` |
| `radbin` | 9,952 | 12.09% | `13,992 / 2,533 / 495 / 3,264` | `352 / 672` | 0.436 | 0.031 | **0.037** (0.08%) | 0.190 (0.43%) | 0.080 | `0.000 / 0.000 / 0.049` |
| `sqlite3` | 11,123 | 11.40% | `24,738 / 1,203 / 1,333 / 1,500` | `7,616 / 320` | 0.518 | 0.015 | **0.025** (0.06%) | 0.181 (0.42%) | 0.045 | `0.000 / 0.005 / 0.010` |
| `shell` | 3,143 | 13.71% | `7,191 / 439 / 94 / 699` | `448 / 0` | 0.152 | 0.015 | **0.009** (0.06%) | 0.055 (0.36%) | 0.027 | `0.006 / 0.000 / 0.012` |
| `lua 33` | 3,194 | 2.60% | `3,892 / 69 / 9 / 177` | `0 / 112` | 0.140 | 0.005 | **0.005** (0.01%) | 0.015 (0.04%) | 0.005 | `0.000 / 0.000 / 0.000` |

- Unifying `int2/3/4p` streams inside `wf_intern_chunk64` (`#5233` Part B as scoped) has a strict hard ceiling of **`0.219 M` cycles (`0.14%` total)** on `raddbg` and **`<= 0.050 M` cycles** everywhere else — well below the `0.8 M` / `0.5%` gate (**NO-GO**).
- The actual integer hotspot is **`wf_parse_ints_batch`'s `int4p` path** on `raddbg` (**`0.948 M` cycles**, `65.0%` of `wf_parse_ints_batch`'s `1.458 M` / `0.90%` total, driven by `72,442` Zydis 4+-digit literals + `0.280 M` in `wf_parse_int_slow_ext`). That clears `0.8 M` only on `raddbg` and warrants work only if explicitly rescoped to `wf_parse_ints_batch` `int4p` (not `wf_intern_chunk64`).

### C3 (`#5233` Part C) — `wf_intern_mark_batch_macros_cold` Cost & Deletion Ceiling → **STRONG GO**

| Corpus | Self `cycles:u` (M / % total) | `insns` (M) | `L1D` (K) | `L2DC` (K) | `bmiss` (K / % total) | Invocations | Zero-Mark Calls (%) | Tokens Scanned | Idents Checked | Tokens Marked | Top-Level Expanded (%) | Non-Exp Func (no `(`) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`musl 1,336`** | **1.247 M (1.11%)** | **4.402** | **28.45** | **6.32** | **15.28 (1.48%)** | 11,595 | **7,114 (61.35%)** | 771,613 | 261,840 | 19,860 | 19,049 (**95.92%**) | 19 (0.10%) |
| **`lua 33`** | **0.325 M (0.83%)** | 1.134 | 4.22 | 1.33 | 3.77 (0.73%) | 985 | **660 (67.01%)** | 150,368 | 67,188 | 8,115 | 7,993 (**98.50%**) | 6 (0.07%) |
| `sqlite3 / shell / radbin / lnk / raddbg` | 0.000 M (0.00%) | 0.000 | 0.00 | 0.00 | 0.00 | 0 | 0 (—) | 0 | 0 | 0 | 0 (—) | 0 |

- Reversing the earlier `~0.3%` paper estimate, uninstrumented `wf_intern_mark_batch_macros_cold` costs **`1.247 M` cycles (`1.11%` of total compile!)** and `15.28 K` branch misses (`1.48%` of all musl branch misses) on `musl 1,336`, plus **`0.325 M` cycles (`0.83%` total)** on `Lua 33` — cleanly exceeding the `>= 0.8 M` / `>= 0.5%` GO gate.
- **`61.35%`** of musl calls (`7,114 / 11,595`) and **`67.01%`** of Lua calls (`660 / 985`) scan an entire tile and mark **zero tokens** (`771,613` tokens scanned for only `19,860` marks on `musl`, `95.92%` of which expand at top level and `~4%` live inside outer macro arguments). Deleting or fusing `wf_intern_mark_batch_macros_cold` (e.g., propagating unit-local `is_macro` state into T1S/T1M cached `sk` or lazily checking only when `has_unit_defines` marks a bit) has an exact **`1.247 M`-cycle (`1.11%`) ceiling on `musl 1,336`** and **`0.325 M`-cycle (`0.83%`) ceiling on `Lua 33`**.

---

## Record Inventory

- [`provenance.txt`](provenance.txt) — host, kernel, CPU 2 pinning, Clang `23.1.4`, `origin/main` SHA, lock-hold & settle notices, parity receipts.
- [`summary_hygiene.tsv`](summary_hygiene.tsv) — 7-corpus running share (`100.00%`), zero throttles, total HW PMC baselines.
- [`summary_5271_directives_and_bursts.tsv`](summary_5271_directives_and_bursts.tsv) — Part A (`#5271`) cycle/L2DC decomposition, DWARF CG caller shares, and `#define` burst run-length histograms.
- [`summary_5243_t1s_profile_and_ab.tsv`](summary_5243_t1s_profile_and_ab.tsv) — Part B (`#5243`) 7-corpus `wf_intern_batch_t1s_4w` PMCs, batch/miss histograms, and 3-arm × 3-placement paired cold A/B + `--perf-stages` deltas.
- [`summary_5233_t1l_ints_macromark.tsv`](summary_5233_t1l_ints_macromark.tsv) — Part C (`#5233`) C1 (`T1L`/`L2`), C2 (`chunk64` int / `wf_parse_ints_batch`), and C3 (`wf_intern_mark_batch_macros_cold`) metrics.
- [`ref_objects.sha256`](ref_objects.sha256) — 1,374-object stock reference SHA-256 manifest.
- `raw/probe/` — 7-corpus read-only census counter dumps.
- `raw/perf_uninst/` — 7-corpus `stat{1,2}.json`, `rec_*.throttle`, `report_*.txt`, `stages.txt`, `*.meta`, and key `perf annotate` extracts.
- `raw/dwarf_cg/` — 8 DWARF `--call-graph dwarf,4096` caller splits (`cycles:u` and `L2-DC-miss`) + `.throttle` receipts.
- `raw/ab_5243/` — 42 paired `wf_bench --pair` reports, `nm_placements*.txt`, `disasm_*_t1s.txt`, `--perf-stages`, and `musl`/`lua` `perf stat` JSONs.
- `patches/` — disposable probe (`probe_fe.h`, `apply_probe_fe.py`) and `#5243` A/B patches (`5243_v1_tzcnt.patch`, `5243_v2_vpmullq8.patch`, `5243_v3_vpmullq8_vpcomp.patch`).
- `scripts/` — exact runner scripts used on `benchpress`.
- [`SHA256SUMS`](SHA256SUMS) — SHA-256 checksums of every file in this record.

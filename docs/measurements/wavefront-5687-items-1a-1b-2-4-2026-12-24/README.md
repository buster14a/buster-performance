# Wavefront #5687 follow-up: 9700X re-measurement and falsification of items 1a, 1b, 2, and 4

Measurement record for [buster14a/buster#5687](https://github.com/buster14a/buster/issues/5687) (part of
[#4961](https://github.com/buster14a/buster/issues/4961)). Evaluates all four items that remained open after
`wf_memtrace` landed ([#5716](https://github.com/buster14a/buster/pull/5716)) and `-enable-ipra` / `-fno-pie` / `#5823`
landed on `main`:

1. **Item 1a:** `wf_eval_expr`'s stack-spilled cursors (`otop`, `vsp`, `d_osp`, `p`, `thresh`, `mc`, `sb`, `kinds`).
2. **Item 1b:** `eng->mop_count` as an engine field.
3. **Item 2:** One pass over source text for newlines (replacing `wf_pp_count_newlines_avx512`).
4. **Item 4:** `STRUCT` depth columns (`paren_depth`, `brace_depth`) per 64-token word + popcount (pre-build stage gate).

Design item 3 (keep intermediate record formats) and item 5 (arena initialization, owned by
[#5673](https://github.com/buster14a/buster/issues/5673)) already required no engine change.

## Provenance

- **Repository & base commit:** `buster14a/buster` `b1cd5177b4efd3f8c879055c8e9cbb566bf7f6d6` (`main`, post-`-enable-ipra`,
  `-fno-pie`, `#5823`).
- **Compiler toolchain:** staged CI Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `BUSTER_HOST_ARCH=znver5`
  host flags plus `tools/wavefront/drivers.flags` (`buster-wf-cc` static `-O3 -fno-strict-aliasing -Wall -Wextra -Werror
  -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16
  -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie`).
- **Host:** AMD Ryzen 7 9700X (`benchpress`), pinned to CPU 2 (SMT sibling offline), every measurement run under
  `exclusive.sh` (`<= 110 s` per hold), idle host state recorded before and after every hold.
- **Pinned corpus:** `/var/lib/buster-9700x/corpora/preprocessor-391e729af658` (`sqlite/sqlite3.c` 9,507,037 B,
  `sqlite/shell.c` 1,182,638 B main + headers = 1,992,510 B, `libc/musl/src/stdio/vfprintf.c`).
  - Baseline `--perf-stages 5` and unthrottled `perf record` compiled `sqlite3.c` with
    `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION` (matching `wf_gates`; `sqlite3.o` SHA-256
    `34e144417e016079135d55fe62f0c70d9dd037ce54a764015badff5cef060b85`).
  - Round-1 and Round-2 paired screening compiled `sqlite3.c` with plain `-c -w -I$CORPUS/sqlite` (matching
    `wf_bench --corpora` and the original `#5687` record; `sqlite3.o` SHA-256
    `1ba3d76b2e315ae1ce3274aeded39b8bdb998b99ec7494c6109bc73920818156`, `shell.o`
    `fa668b55f7126286d088ea566668589a1550d7d63e92c94593653e5994ae4c59`, `vfprintf.o`
    `959156824316c1adc43c7798654c0ee946eb27dc50991d597fe33e5d97174b43`). All 14 candidate variants produced 100%
    byte-identical `.o` objects across all three units.

## Verdict Summary

No engine patch beats noise across placements on the 9700X; all four remaining items of `#5687` are cleanly refuted on
current `main` (`b1cd517`):

| Item | Current `main` (`b1cd517`) 9700X count (`sqlite3.c`) | `#5687` Gate | Candidates tested (3 pads `p0, p528, p1056`, 2 copies, 15 reps, byte-identical `.o`) | Result & Verdict |
|---|---|---|---|---|
| **1a. `wf_eval_expr` cursors** | `1.624 M` exact-IP `[rsp+...]` insns (`-32%` vs `da64b9401`'s `2.38 M`), `0.580 M` cyc (`1.27%`), `65.8 K` STLF, `1.106 M` IBS | Must beat `main` across placements (not insn count alone); FUNC_BODY gain `< 0.5 M` cyc refutes | 10 variants across 2 rounds (`s1`, `s3c`, `s3d`, `s3c_mopa`, `s3d_mopa`, `r2_r13_only`, `p_only`, `r_only`, `p_only_r13`, `both_nou_r13`) cutting up to **`-1.97 M` insns (`-1.86%`)** and **`-393 K` STLF (`-7.7%`)** with `-194` to `-261 B` smaller `.text.wf_hot_be` and `7/7` exact placements | **Refuted (NO-GO).** Best branch-neutral cut (`r_only`: `-1.07 M` insns, `-61.7 K` STLF, `+751` bmiss) gives `+31 K` cyc (`+0.07%`), 3-pad mean `1.0011` (`sqlite3`) / `1.0024` (`shell`). Postfix-guarded cuts (`-1.6 M` to `-1.97 M` insns) add `+8.2 K`–`+11.3 K` bmiss (`+0.37%`–`+0.58%` slower). Outlining adds 6 pushes+pops/op (`+0.74%`–`+0.87%` slower). |
| **1b. `eng->mop_count`** | `544 K` exact-IP ops (`204 K` ld, `340 K` st, `-18%` vs `666 K` at `da64b9401`), **`284 K` cyc (`0.62%`)**, `35.2 K` STLF, `398 K` IBS (`46%` at `wf_eval_expr` boundaries) | Must beat `main` across placements; FUNC_BODY gain `< 0.5 M` cyc refutes | 3 surgical fusion variants (`mop_a`, `r2_mop_dc`, `r2_mop_lw`) cutting up to `-70.7 K` STLF | **Refuted (NO-GO).** Entire field costs only `284 K` cyc (`0.62%`). Best 3-pad mean is `0.9994` (`-0.06%`, `mop_a` on `sqlite3`, `shell` `+0.57%` with `+188 K` op-cache misses from `.text.wf_warm_be +384 B`); zero-bloat `r2_mop_dc` (`+0 B`, `7/7` placements) reads `1.0035` / `1.0012`. |
| **2. Newline recount (`__LINE__`)** | `wf_pp_count_newlines_avx512`: **`0.154 M` cyc (`0.34%`)**, `0.396 M` insns, `7,598` L2 misses (`ls_rd_blk_c`); `shell.c`: `0.030 M` cyc (`0.19%`), `883` L2 misses | PP gain must reach `0.23 M` cyc without regressing LEX / non-`__LINE__` units | Source fact-check + zero-LEX-regression `line_l2` (L2-warm subtile advance once `fr->line_uses >= 2u`) | **Refuted (NO-GO).** LEX and skipped-group scanners do *not* hold a `\n` mask on their fast paths; unconditional LEX counting would regress `musl`/`lua` (`0.000 M` cyc per `#5489`). Current `sqlite3.c` cost (`0.154 M`) is already below the `0.23 M` gate. `line_l2` cut `-3,932` L2 misses at `p0`, but added `+236 K` insns, `+39.7 K` L2 hits, and `+223 K` OC misses, losing at all 3 placements (`sqlite3` `1.0040`, `shell` `1.0061`). |
| **4. `STRUCT` depth columns** | Entire `STRUCT` stage: `0.739 M` cyc (`0.259 M` total `BE_STAL`); `wf_structure_tile`: `0.494 M` cyc, **`1,211` L2 misses** (`<= 0.054 M` cyc upper bound at 45 cyc/miss); `shell.c`: `454` L2 misses (`<= 0.020 M` cyc) | Pre-build gate: under `0.2 M` cyc for `STRUCT` far fills refutes it | Refuted before building (avoids touching 153 call sites) | **Refuted pre-build (NO-GO).** `1,211` hardware far fills (`<= 0.054 M` cyc, 3.7x below `0.2 M` threshold). Zen 5's streaming prefetch hides sequential depth-column fills completely. |

---

## 1. Bottom-Up Zen 5 Baseline on Current `main` (`b1cd517`)

### 1.1 Per-stage `--perf-stages 5` (`sqlite3.c` & `shell.c`)

Measured via `taskset -c 2 ./build/buster-wf --perf-stages 5` (`min_running = 100.00%` on every pass; full logs in
`baseline/stages_sqlite3.txt` and `baseline/stages_shell.txt`):

| Stage (`sqlite3.c`, `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`) | Cycles (M) | Insns (M) | IPC | BMiss (K) | L1D Ms (K) | L1I Ms (K) | OC Ms (M) | FE_NOOP (M slots) | BE_STAL (M slots) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `READ` | 0.082 | 0.001 | 0.01 | 0.17 | 0.04 | 0.07 | 0.006 | 0.393 | 0.178 |
| `LEX` | 8.942 | 18.255 | 2.04 | 118.45 | 113.76 | 67.64 | 1.032 | 29.052 | 12.181 |
| `INTERN` | 3.777 | 10.633 | 2.82 | 34.70 | 149.13 | 17.86 | 0.322 | 9.092 | 4.900 |
| `PP` | 5.277 | 10.737 | 2.03 | 67.46 | 166.59 | 40.93 | 0.692 | 17.646 | 7.597 |
| **`STRUCT`** | **0.739** | **2.097** | **2.84** | **5.10** | **62.55** | **0.55** | **0.011** | **1.099** | **2.072** (`0.259 M` cyc) |
| `FILE_SCOPE` | 2.056 | 5.554 | 2.70 | 24.35 | 47.61 | 13.29 | 0.250 | 6.335 | 2.846 |
| **`FUNC_BODY`** | **21.744** | **49.090** | **2.26** | **370.70** | **181.66** | **194.19** | **3.787** | **100.911** (`12.61 M` cyc) | **6.520** (`0.815 M` cyc) |
| `ENCODE` | 1.815 | 5.685 | 3.13 | 14.33 | 90.57 | 1.42 | 0.033 | 2.146 | 4.331 |
| `ELF_WRITE` | 0.327 | 0.766 | 2.34 | 3.63 | 33.87 | 0.16 | 0.008 | 0.528 | 0.856 |
| **Total (`SUM_STAGES`)** | **44.760** | **102.820** | **2.30** | **638.88** | **845.78** | **336.11** | **6.140** | **167.201** | **41.482** |

Notice the structural ceiling on `FUNC_BODY`: `100.91 M` frontend/mispredict empty slots (`12.61 M` cycles, driven by
`370.7 K` branch mispredicts at 25.6–35 cycles = `9.5–13.0 M` cycles) versus only **`6.52 M` back-end stall slots
(`0.815 M` cycles total across every buffer and spill in `FUNC_BODY`)**.

### 1.2 Unthrottled `perf record` target-function census (`100x sqlite3.c`, `200x shell.c`)

Full dumps in `baseline/unthrottled_analysis.txt` and `baseline/mop_count_analysis.txt` (`PERF_RECORD_THROTTLE=0`,
events `cycles:u`, `instructions:u`, `ls_stlf:u`, `l2_cache_req_stat.ls_rd_blk_c:u`, `ibs_op/cnt_ctl=1/`):

| Function | `sqlite3` cyc | `sqlite3` insns | `sqlite3` STLF | `sqlite3` L2 miss (`ls_rd_blk_c`) | `sqlite3` IBS% | `shell` cyc | `shell` L2 miss |
|---|---:|---:|---:|---:|---:|---:|---:|
| `wf_eval_expr` | 7,512,113 (16.42%) | 17,860,402 (17.44%) | 894,492 (18.14%) | 5,025 (3.43%) | 14.32% | 2,122,032 | 1,413 |
| `wf_lower_function_body_fast` | 3,386,051 (7.40%) | 7,668,173 (7.49%) | 414,428 (8.41%) | 2,886 (1.97%) | 3.13% | 836,013 | 782 |
| `wf_eval_direct_call_hot` | 1,390,021 (3.04%) | 3,176,071 (3.10%) | 163,690 (3.32%) | 1,120 (0.76%) | 2.58% | 421,006 | 494 |
| `wf_structure_tile` | 494,007 (1.08%) | 1,200,027 (1.17%) | 76,242 (1.55%) | **1,211 (0.83%)** | 1.47% | 53,001 | **454** |
| `wf_emit_load_warm` | 414,006 (0.90%) | 1,076,024 (1.05%) | 48,026 (0.97%) | 444 (0.30%) | 1.17% | 112,002 | 156 |
| `wf_load_widen_warm` | 228,003 (0.50%) | 368,008 (0.36%) | 24,013 (0.49%) | 81 (0.06%) | 0.49% | 67,001 | 76 |
| `wf_emit_cond` | 170,003 (0.37%) | 568,013 (0.55%) | 18,610 (0.38%) | 101 (0.07%) | 0.32% | 37,001 | 25 |
| `wf_pp_count_newlines_avx512` | **154,002 (0.34%)** | 396,009 (0.39%) | 6,003 (0.12%) | **7,598 (5.18%)** | 0.62% | **30,000** | **883** |

### 1.3 `wf_eval_expr` `[rsp+...]` spills and `eng->mop_count` on `b1cd517` vs `da64b9401`

- **`wf_eval_expr` `[rsp+...]` exact-IP spills (`sqlite3.c`):** dropped from `2,379,248` ops (`1.24 M` ld + `1.14 M` st)
  at `da64b9401` to **`1,624,037` ops** (`-31.7%`), `580,009` cycles (`7.7%` of `wf_eval_expr`), `65,836` STLF,
  `1,106,033` IBS (`11.4%` of `wf_eval_expr`). Top slots: `rsp+0x10` (`424 K` insns, `110 K` cyc — `vsp`),
  `rsp+0x30` (`380 K` insns, `122 K` cyc — `sb`), `rsp+0x38` (`344 K` insns, `162 K` cyc — `p+1`), `rsp+0x00`
  (`100 K` — `kinds`), `rsp+0x20` (`96 K`), `rsp+0x4c` (`96 K` insns, `142 K` IBS + `20.2 K` STLF on following `jbe` — `thresh`),
  `rsp+0x0c` (`88 K`, `167 K` IBS — `otop`).
- **`eng->mop_count` exact-IP traffic (`&eng = 0x636e00`, offset 0 of `WfEngine`, 1,413 static sites):** dropped from
  `666,203` ops (`382 K` ld + `284 K` st) at `da64b9401` to **`544,012` ops** (`204,005` ld + `340,008` st, `-18.3%`),
  costing **`284,004` cycles (`0.62%` of compile)**, `35,219` STLF, `398,012` IBS (`0.59%`). Breakdown:
  - `wf_eval_expr`: `112 K` ld + `140 K` st (`106 K` cyc, `132 K` IBS) — 46% of total, all at call boundaries
  - `wf_load_widen_warm`: `60 K` st (`30 K` cyc, `6.0 K` STLF)
  - `wf_emit_load_warm`: `52 K` st (`18 K` cyc, `2.4 K` STLF)
  - `wf_lower_function_body_fast`: `12 K` ld + `20 K` st (`18 K` cyc, `84 K` IBS incl. `56 K` on `cmp [eng], 0x1f00`)
  - `wf_eval_call_multi_cold`: `24 K` ld + `8 K` st (`20 K` cyc)
  - `wf_emit_cond`: `16 K` ld + `20 K` st (`6 K` cyc)
  - `wf_eval_direct_call_hot`: `20 K` st (`18 K` cyc)

---

## 2. Round-1 Screening (`round1/`, 7 Candidates vs `base`)

Variants (patches in `patches/r1_*.patch`):
- **`s1`:** Inline `wf_eval_expr` cleanup (`uint64_t pos/vsp/mc`, drop `sb` spill, drop 4 redundant Atom `d_osp &= ~0xf000` clears, `if (BUSTER_UNLIKELY(postfix)) do..while`, `if (otop != 0u && otop > thresh) do..while`). `.text.wf_hot_be` `-98 B`, `[rsp` `73 -> 54`, `7/7` exact placements.
- **`s3c`:** Outline `BINOP`+`ASSIGN`+fallback into `wf_expr_binop_fast` in `.text.wf_hot_be_tail` (right after `.text.wf_hot_be`). `.text.wf_hot_be + tail` `-261 B`, `wf_eval_expr` `sub rsp, 0x18` (`16` `[rsp` ops) + helper `10` `[rsp` ops (`26` total vs `73`), `7/7` exact placements.
- **`s3d`:** Outline entire reduction loop into `wf_expr_reduce_fast` in `.text.wf_hot_be_tail`. `wf_eval_expr` `1,979 B`, `sub rsp, 0x18` (`14` `[rsp` ops), `.text.wf_hot_be + tail` `-31 B`, `7/7` exact placements.
- **`mop_a`:** Fuse `eng->mop_count` in `wf_load_widen_warm`, `wf_direct_call_body`, and `wf_emit_cond` via `wf_emit_load_lval_mc`. `.text.wf_hot_be +0 B`, `.text.wf_warm_be +384 B`.
- **`line_l2`:** Track `fr->line_uses` in `WfIncFrame`'s existing 4-byte padding; once `fr->line_uses >= 2u && !eng->pp_deferred_macro`, advance `fr->line_off` to `eng->lex_pos` at subtile end while `src` is warm in L2 (zero overhead on non-`__LINE__` units).
- **`s3c_mopa`, `s3d_mopa`:** Combinations of `s3c`/`s3d` + `mop_a`.

### 2.1 Round-1 Hardware Counters (`p0`, `perf stat -r 15`, non-multiplexed 2x4, CPU 2)

`sqlite3.c` (plain `-c -w -I$CORPUS/sqlite`):

| Variant | `.text.wf_hot_be` (+tail) | `cycles:u` | Δ cyc | `insns:u` | Δ insns | `bmiss:u` | Δ bmiss | `ls_stlf:u` | Δ STLF | `ls_rd_blk_c` | `OC_miss` | `L1I_miss` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `base` | 10,862 | 46,330,852 | — | 105,704,060 | — | 655,662 | — | 5,113,811 | — | 139,238 | 6,111,469 | 3,529,743 |
| `s1` | 10,764 (`-98`) | 46,366,933 | +36 K | **104,121,759** | **-1.50%** | 665,324 | **+9,662** | 4,862,525 | -251.3 K | 140,545 | 6,093,601 | 3,553,183 |
| `s3c` | 10,601 (`-261`) | 46,425,661 | +95 K | 104,737,640 | -0.91% | 665,328 | **+9,666** | 4,815,696 | -298.1 K | 139,843 | 6,189,146 | 3,453,237 |
| `s3d` | 10,831 (`-31`) | 46,464,733 | +134 K | 105,095,511 | -0.58% | 664,910 | **+9,248** | 4,879,743 | -234.1 K | 140,254 | 6,036,207 | 3,499,583 |
| `mop_a` | 10,862 (`+0`) | 46,192,408 | -138 K | 105,705,594 | +0.00% | 656,656 | +994 | 5,043,086 | -70.7 K | 139,718 | **6,299,982** | 3,530,094 |
| `line_l2` | 10,862 (`+0`) | 46,173,253 | -158 K | 105,940,212 | +0.22% | 656,665 | +1,003 | 5,105,080 | -8.7 K | **135,306** (`-3.9 K`) | **6,334,889** | 3,552,131 |
| `s3c_mopa` | 10,601 (`-261`) | 46,401,712 | +71 K | 104,739,178 | -0.91% | 665,831 | +10,169 | 4,758,966 | -354.8 K | 140,576 | 6,362,911 | 3,470,161 |
| `s3d_mopa` | 10,831 (`-31`) | 46,520,522 | +190 K | 105,097,049 | -0.58% | 664,779 | +9,117 | 4,825,044 | -288.8 K | 141,589 | 6,202,985 | 3,508,654 |

### 2.2 Round-1 3-Placement `wf_bench --pair` (`p0, p528, p1056`, `--copies 2 --copy-dir /dev/shm --reps 15`)

After-itself mean-of-copy-medians ratio to `base` (`base` copy spread `0.04%–0.06%` on `sqlite3`, `0.04%–0.24%` on `shell`):

| Variant | `sqlite3` p0 | `sqlite3` p528 | `sqlite3` p1056 | `sqlite3` 3-pad mean | `shell` p0 | `shell` p528 | `shell` p1056 | `shell` 3-pad mean |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `base` | 1.0000 (9.046 ms) | 1.0000 (9.065 ms) | 1.0000 (9.052 ms) | 1.0000 | 1.0000 (3.290 ms) | 1.0000 (3.293 ms) | 1.0000 (3.308 ms) | 1.0000 |
| `s1` | 1.0046 | 1.0013 | 1.0114 | **1.0058** | 1.0015 | 1.0029 | 1.0020 | **1.0021** |
| `s3c` | 1.0040 | 1.0054 | 1.0128 | **1.0074** | 1.0020 | 1.0046 | 1.0050 | **1.0039** |
| `s3d` | 1.0060 | 1.0075 | 1.0125 | **1.0087** | 1.0043 | 1.0058 | 1.0073 | **1.0058** |
| `mop_a` | 1.0004 | 0.9990 | 0.9987 | **0.9994** | 1.0170* | 1.0027 | 0.9975 | **1.0057** |
| `line_l2` | 1.0099 | 1.0008 | 1.0014 | **1.0040** | 1.0107 | 1.0070 | 1.0006 | **1.0061** |
| `s3c_mopa` | 1.0052 | 1.0060 | 1.0081 | **1.0064** | 1.0054 | 1.0065 | 1.0064 | **1.0061** |
| `s3d_mopa` | 1.0065 | 1.0076 | 1.0087 | **1.0076** | 1.0049 | 1.0076 | 1.0091 | **1.0072** |

*\*`mop_a` shell p0 had copy0 `1.0319`, copy1 `1.0021` (without outlier copy, `shell` 3-pad mean `1.0008`).*

**Round-1 Diagnosis:**
1. **`s1`, `s3c`, `s3d` all gained the exact same `+9.2 K`–`+9.7 K` branch mispredicts** (`~+290 K` cycles on Zen 5), masking
   `s1`'s `-1.58 M` instruction reduction and `-251 K` STLF reduction.
2. **`s3c` and `s3d` trailed `s1` by `+616 K` and `+974 K` instructions** (and `+59 K` / `+98 K` cycles) because the
   outlined `BINOP`/`ASSIGN` helper still requires 14 GPRs for its branchless checks and pushes/pops all 6 callee-saved
   registers on ~70 K calls (plus `minsize` `push imm8; pop reg`).
3. **Disassembly of `s1` exposed LLVM hoisting `movabs r13, 0xffffffff00000000`** (from `(v >> 32) << 32` in
   `wf_store_mop32`/`wf_mop_pack`) 10 times across `wf_eval_expr`, permanently occupying callee-saved `r13`.
4. **`line_l2`** cut `-3,932` L2 misses (`ls_rd_blk_c`), but added `+236 K` instructions, `+39.7 K` L2 hits
   (`dc_access_in_l2`, because `INTERN`+`PP` had already evicted `src` from L1D), and `+223 K` op-cache misses from code
   shift, losing across all 3 placements on both `sqlite3.c` and `shell.c`.

---

## 3. Round-2 Ablations (`round2/`, Isolating Branch Mispredicts, `r13` Freeing & Lean `mop_count`)

Round 2 tested 7 surgical ablations (patches in `patches/*.patch`, 6/7 with exact `7/7` symbol-offset match to `base`):
- **`r2_r13_only`:** Split 64-bit `eng->mops[c]` stores into two 32-bit stores on the 5 `v >> 32` sites in `wf_eval_expr` to free `r13` (`movabs` `6 -> 2`, `.text.wf_hot_be` `-131 B`, zero branch changes).
- **`p_only`:** `s1` clean (`uint64_t pos/vsp/mc`, drop `sb`, drop 4 Atom `cc` clears) + `if (postfix) do..while` **without** `BUSTER_UNLIKELY`, keeping `while (otop > thresh)`. `.text.wf_hot_be` `-128 B`, `[rsp` `73 -> 51`.
- **`r_only`:** `s1` clean + `if (otop > thresh) do..while`, **keeping** `while (POSTFIX)` intact. `.text.wf_hot_be` `-158 B`, `[rsp` `73 -> 60`.
- **`p_only_r13`:** `p_only` + free `r13`. `.text.wf_hot_be` **`-194 B`** (`10,668 B`), `[rsp` `73 -> 50`, `sub rsp, 0x48`.
- **`both_nou_r13`:** Both guards (no `BUSTER_UNLIKELY`) + free `r13`. `.text.wf_hot_be` **`-169 B`**, `[rsp` **`73 -> 46`**, `sub rsp, 0x48`.
- **`r2_mop_dc`:** Only `wf_direct_call_body` branchless `mc` keep (`+0 B` in every section, `7/7` exact placements).
- **`r2_mop_lw`:** `wf_load_widen_warm` + `wf_direct_call_body` (dropping `wf_emit_cond`, `.text.wf_warm_be +224 B`).

### 3.1 Round-2 Hardware Counters (`p0`, `perf stat -r 15`, non-multiplexed 2x4, CPU 2)

`sqlite3.c`:

| Variant | `.text.wf_hot_be` | `[rsp` ops | `cycles:u` | Δ cyc | `insns:u` | Δ insns | `bmiss:u` | Δ bmiss | `ls_stlf:u` | Δ STLF | `OC_miss` | `L1I_miss` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `base` | 10,862 | 73 | 46,119,304 | — | 105,704,016 | — | 654,657 | — | 5,108,373 | — | 6,106,656 | 3,531,361 |
| `r2_r13_only` | 10,731 (`-131`) | 79 | 46,280,703 | +161 K | 105,246,431 | -0.43% | 656,998 | +2,341 | 5,239,818 | **+131.4 K** | 6,134,509 | 3,499,704 |
| `p_only` | 10,734 (`-128`) | 51 | 46,405,444 | +286 K | 104,003,903 | -1.61% | 662,817 | **+8,160** | 4,861,235 | -247.1 K | 6,143,852 | 3,549,562 |
| **`r_only`** | **10,704 (`-158`)** | **60** | **46,150,245** | **+31 K** | **104,635,426** | **-1.01%** | **655,408** | **+751** | **5,046,655** | **-61.7 K** | 6,135,863 | 3,517,252 |
| `p_only_r13` | 10,668 (`-194`) | 50 | 46,403,673 | +284 K | 103,777,809 | -1.82% | 664,523 | **+9,866** | 4,825,481 | -282.9 K | 6,107,217 | 3,543,851 |
| `both_nou_r13` | 10,693 (`-169`) | 46 | 46,372,844 | +254 K | **103,738,206** | **-1.86%** | 665,976 | **+11,319** | **4,714,941** | **-393.4 K** | 6,250,177 | 3,546,659 |
| `r2_mop_dc` | 10,862 (`+0`) | 73 | 46,140,529 | +21 K | 105,746,901 | +0.04% | 654,994 | +337 | 5,111,498 | +3.1 K | 6,119,460 | 3,524,599 |
| `r2_mop_lw` | 10,862 (`+0`) | 73 | 46,182,751 | +63 K | 105,750,490 | +0.04% | 654,485 | -172 | 5,061,489 | -46.9 K | 6,186,667 | 3,556,480 |

`shell.c` (`p0`, `perf stat -r 15`, non-multiplexed 2x4, CPU 2):

| Variant | `cycles:u` | Δ cyc | `insns:u` | Δ insns | `bmiss:u` | Δ bmiss | `ls_stlf:u` | Δ STLF |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `base` | 15,942,186 | — | 36,500,294 | — | 214,426 | — | 1,954,483 | — |
| `r2_r13_only` | 15,917,722 | -24 K | 36,382,148 | -0.32% | 213,958 | -468 | 1,989,278 | +34.8 K |
| `p_only` | 15,945,559 | +3 K | 35,999,028 | -1.37% | 215,654 | +1,228 | 1,880,542 | -73.9 K |
| `r_only` | 15,882,244 | -60 K | 36,164,016 | -0.92% | 214,017 | -409 | 1,939,061 | -15.4 K |
| `p_only_r13` | 15,973,015 | +31 K | 35,932,848 | -1.55% | 216,647 | +2,221 | 1,871,162 | -83.3 K |
| `both_nou_r13` | 15,938,032 | -4 K | 35,915,625 | -1.60% | 215,541 | +1,115 | 1,841,667 | -112.8 K |
| `r2_mop_dc` | 15,886,417 | -56 K | 36,514,187 | +0.04% | 213,930 | -496 | 1,954,669 | +0.2 K |
| `r2_mop_lw` | 15,921,955 | -20 K | 36,514,705 | +0.04% | 214,272 | -154 | 1,935,862 | -18.6 K |

### 3.2 Round-2 3-Placement `wf_bench --pair` (`p0, p528, p1056`, `--copies 2 --copy-dir /dev/shm --reps 15`)

After-itself mean-of-copy-medians ratio to `base` (`base` copy spread `0.04%–0.15%` on `sqlite3`, `0.09%–0.39%` on `shell`):

| Variant | `sqlite3` p0 | `sqlite3` p528 | `sqlite3` p1056 | `sqlite3` 3-pad mean | `shell` p0 | `shell` p528 | `shell` p1056 | `shell` 3-pad mean |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `base` | 1.0000 | 1.0000 | 1.0000 | 1.0000 | 1.0000 | 1.0000 | 1.0000 | 1.0000 |
| `r2_r13_only` | 1.0007 | 1.0000 | 1.0020 | **1.0009** | 0.9993 | 1.0005 | 0.9997 | **0.9998** |
| `p_only` | 1.0059 | 1.0024 | 1.0056 | **1.0046** | 1.0065 | 1.0023 | 1.0023 | **1.0037** |
| **`r_only`** | **0.9979** | **1.0001** | **1.0054** | **1.0011** | 1.0065 | 1.0011 | 0.9996 | **1.0024** |
| `p_only_r13` | 1.0036 | 1.0041 | 1.0034 | **1.0037** | 1.0021 | 0.9992 | 0.9996 | **1.0003** |
| `both_nou_r13` | 1.0048 | 1.0066 | 1.0009 | **1.0041** | 1.0014 | 0.9974 | 0.9982 | **0.9990** |
| `r2_mop_dc` | 1.0009 | 1.0004 | 1.0091 | **1.0035** | 1.0038 | 1.0014 | 0.9985 | **1.0012** |
| `r2_mop_lw` | 1.0058 | 1.0030 | 0.9984 | **1.0024** | 1.0009 | 1.0014 | 0.9992 | **1.0005** |

### 3.3 Microarchitectural Takeaways on Zen 5

1. **Removing L1D-hit `[rsp+...]` spills in `wf_eval_expr` does not move wall time on Zen 5.** `r_only` cuts
   `1.069 M` instructions (`-1.01%`), `61.7 K` STLF, and `-158 B` of `.text.wf_hot_be` with zero branch-mispredict
   penalty (`+751` on `sqlite3.c`, `-409` on `shell.c`) and `7/7` bit-identical symbol placements, yet `cycles:u` is flat
   (`+31 K`, `+0.07%`) and 3-pad wall time is `1.0011` (`sqlite3`) / `1.0024` (`shell`). This directly confirms on
   hardware why `FUNC_BODY` (`2.26 IPC`, `12.61 M` frontend/mispredict stall cycles vs `0.815 M` total back-end stall
   cycles) hides L1-hit stack spills inside the out-of-order shadow of its `370.7 K` branch mispredicts.
2. **Splitting `while (POSTFIX)` into `if (POSTFIX) do..while` costs `+8.2 K`–`+11.3 K` branch mispredicts** even without
   `BUSTER_UNLIKELY`, because splitting the single loop-header branch into separate entry and back-edge branches fragments
   TAGE history right before infix dispatch. Even after subtracting those ~`245–340 K` mispredict cycles from
   `p_only`/`both_nou_r13`, removing `1.70–1.97 M` instructions and `247–393 K` STLF yields `<= 0.09 M` cycles (far below
   `#5687`'s `0.5 M`-cycle refutation gate).
3. **Splitting 64-bit `eng->mops[c]` stores into two 32-bit stores** (`r2_r13_only`) eliminates LLVM's hoisted
   `movabs r13, 0xffffffff00000000` (`-131 B`, `-458 K` insns) but triggers **`+131.4 K` extra `ls_stlf`** (partial-width
   store-to-load forwarding) and `+161 K` cycles (`+0.35%`).
4. **Surgical `eng->mop_count` fusion** (`mop_a`, `r2_mop_dc`, `r2_mop_lw`) operates on a `284 K`-cycle (`0.62%`) L1D-hot
   counter; any warm-section expansion (`+224` to `+384 B`) adds `+80 K`–`+188 K` op-cache misses that offset the
   `-47 K`–`-71 K` STLF reduction, while zero-bloat `r2_mop_dc` is flat (`1.0035` / `1.0012`).

---

## 4. Files

- `baseline/`: `--perf-stages 5` (`stages_sqlite3.txt`, `stages_shell.txt`), non-multiplexed `perf stat -r 15`
  (`stat_*.txt`), `objects.sha256`, `host_state.txt`, `unthrottled_analysis.txt`, `mop_count_analysis.txt`.
- `round1/`: `perf_screen.txt` (SHA-256 byte-identity + 2x4 `perf stat -r 15` for all 8 arms + `mop_count` baseline),
  `pair_p{0,528,1056}.txt`, and `raw_{sq,sh}_p{0,528,1056}.raw`.
- `round2/`: `r2_perf.txt` (SHA-256 byte-identity + 2x4 `perf stat -r 15` for all 8 arms), `pair_p{0,528,1056}.txt`, and
  `raw_{sq,sh}_p{0,528,1056}.raw`.
- `patches/`: all 12 candidate unified diffs (`r1_*.patch`, `r2_*.patch`, `p_only*.patch`, `r_only.patch`,
  `both_nou_r13.patch`).
- `scripts/`: `screen_perf.sh`, `screen_pair.sh`, `r2_screen.sh`, `analyze_mop_count.py`.
- `SHA256SUMS`: SHA-256 checksums of all files in this record.

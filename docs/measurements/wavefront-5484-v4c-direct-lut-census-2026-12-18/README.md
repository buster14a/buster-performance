# Wavefront #5484 Pre-Build Census V4-C: Branchless Direct-to-x86 Template LUT vs Post-#5239 `WfMop` + `wf_encode_flush`

**Issue:** `buster14a/buster#5484` (Part of `#4961`) — Census **V4-C** (measurement-only, **ZERO production edits** to `buster14a/buster`).  
**Baseline:** clean `origin/main` `7f1761797f1a376b64c110ab54564ecd5de44624` exported via `git archive` into `~/buster-fast-bench/census-5484-v4c-direct-lut/src/`.  
**Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, CPU 2 pinned, `cpu10` offline, `performance` governor, THP `[always]` / defrag `[madvise]`, Clang `23.1.4`, `perf 7.2.9-1`).  
**Date (UTC):** 2026-12-18.

---

## Executive Verdict: **DECISIVE NO-GO**

**All three independent GO-gate criteria fail decisively.** The 16-wide AVX-512 `wf_encode_flush` + 64 KiB `WfMop` ring decisively outperforms inline and out-of-line scalar Direct-to-x86 Template LUT emission on AMD Zen 5 and **should be kept even in v4**.

| Gate Criterion | GO Threshold | Measured Result (`sqlite3.c`) | Measured Result (`raddbg_main.c`) | Verdict |
|---|---:|---:|---:|---|
| **1. Part 1 Hard Removable Ceiling** (`emit_fb + pr_ep + mflsh + enc_v + enc_pad + sib_c`, even at impossible `0.00 cyc/mop` LUT cost) | Save `>= 2.0 M` / `>= 6.0 M` cyc | **`2.152 M` cyc** ceiling (`<= 0.52 cyc/mop` budget!) | **`6.046 M` cyc** ceiling (`<= 0.05 cyc/mop` budget!) | **FAIL** (impossible 0-cycle encoder required) |
| **2. Part 2 Bit-Identical Trace Replay** (`direct_opt` / `direct_branchless` / `direct_call` vs fair `stock_unpacked`) | Save `>= 2.0 M` / `>= 6.0 M` cyc | **`+4.147 M` to `+6.084 M` SLOWER** (`2.10×–2.62×` slower) | **`+11.104 M` to `+18.402 M` SLOWER** (`2.14×–2.89×` slower) | **FAIL** (2.1×–2.9× regression) |
| **2b. Theoretical Floor Sensitivity** (`direct_fixed_floor`, illegally dropping `#5239` & `#5302`, bloating `.text` `+31.1%` / `+15.8%`) | Save `>= 2.0 M` / `>= 6.0 M` cyc | **`+2.991 M` SLOWER** (`1.80×` slower) | **`+10.075 M` SLOWER** (`2.03×` slower) | **FAIL** (even illegal floor loses 1.8×–2.0×) |
| **3. L1I `.text.wf_hot_be` Budget** (`wf-hot-be-l1i-ceiling-on-sqlite.md`, Clang 23.1.4 `-O3 -march=znver5`) | `<= 12,288 B` (`12 KB`) | Stock `10,455 B` -> inline compact **`14,991 B` (`+4,536 B`)**, inline fixed **`13,027 B` (`+2,572 B`)** | Same binary (`+16,908 B` in `.text.wf_warm_be` too; total `+21.4 KB` = `6.1×` `wf_encode_flush`'s `3.5 KB`) | **FAIL** (`+2,703 B` over ceiling; out-of-line `11,016 B` is `2.62×–2.89×` slower) |

### Why 16-Wide AVX-512 `wf_encode_flush` Wins on Zen 5
1. **16× SIMD amortization crushes scalar per-mop encoding:** Post-`#5239` x86-64 encoding must classify `disp0`/`disp8`/`disp32`, `imm8` ALU narrowing, `MOV reg, 0 -> XOR`, bare-REX `0x40` omission (preserving SIL/DIL/BPL/SPL byte regs), SIB detection, variable-length byte compaction, and label/branch/reloc side records. AVX-512 does all of this across **16 instructions per vector op** (`33.6` / `32.8` ins/mop packed, `54.1` / `53.0` ins/mop unpacked at **IPC 3.83–4.73**). Scalar Direct-to-x86 repeats it once per mop (**`87.3–157.5` ins/mop**).
2. **Sequential 64 KiB `mops[]` ring is essentially free in Zen 5's cache hierarchy:** Direct-to-x86 cuts L1D load misses by `31%–35%` in trace replay (`202 K -> 132 K` on `sqlite3`, `556 K -> 383 K` on `raddbg`), but Zen 5's L1D/L2 hardware prefetcher + 1 MiB L2 completely hide the sequential 64 KiB ring (`L2DC` misses are only `0.72 K` on `sqlite3` / `4.65 K` on `raddbg`; Part 1B `l2_request_g1.rd_blk_x:u` store write-allocates inside `emit_fb` are only `0.3 K` / `2.4 K`).
3. **`#5302` prologue trimming and `SETCC -> JCC` fusion are `15×–22×` cheaper in `mops[]`:** In stock `WfMop`, trimming unused callee-saved pushes is a single masked 64-byte `VMOVDQU64` zero-overwrite in the ring (`0.030 M` / `0.040 M` cyc). Direct-to-x86 has already emitted machine bytes, forcing `memmove` of the entire function body plus shifting all function labels, branch patches, and relocs (`0.450 M` / `0.872 M` cyc — **`15×–22×` more expensive**).
4. **Inlining destroys the `<= 12 KB` `.text.wf_hot_be` L1I budget:** Every emit call site in `wf_eval_expr` (`+2,571 B`), `wf_lower_function_body_fast` (`+928 B`), `wf_lower_function` (`+674 B`), `wf_emit_load_warm` (`+393 B`), etc. expands by `+21.4 KB` total across `hot_be + warm_be` — `6.1×` larger than the entire `3,509 B` `wf_encode_flush` it tries to remove.

### Bonus Actionable Finding (`raddbg` TLS Flush Storm)
In Part 1C, `raddbg_main.c` executes **`2,261` `wf_emit_raw_reloc_cold` (TLS) calls**, forcing **`2,380` `wf_encode_flush` flushes** (vs only `57` on `sqlite3`) and flushing `287/2,465` functions mid-body (which also disables `#5302` prologue trim on those 287 functions) while costing `0.826 M` cyc in `mop_emit_raw_cold`. Buffering TLS raw relocs without flushing `mops[]` is a clean, isolated future micro-optimization for `raddbg` that preserves `WfMop` + `wf_encode_flush`.

---

## Verification & Measurement Hygiene

- **Zero production edits:** `buster14a/buster` untouched; all builds ran from `git archive 7f1761797f1a376b64c110ab54564ecd5de44624`.
- **`-gline-tables-only` `.text` identity:** Verified byte-for-byte identical `.text` between `buster-wf-cc-p0` and `buster-wf-cc-p0-g1` (`1,413,101 B`, SHA-256 `1309de4e95c3ebcfe1ce52cdad6b3677782eb47db4f2028d6ee51e756609f05d`; `raw/stock/g1_text_identity.txt`).
- **Passive tracer parity:** `buster-wf-tracer` passed **`1,374/1,374`** `.o` SHA-256 parity across all 7 corpora (`sqlite3`, `shell`, `lua33`, `musl1336`, `radbin`, `lnk`, `raddbg`) with `log_overflows = 0` (`raw/part1/census/tracer_parity_1374.txt`).
- **100.00% PMC running share:** All 21 Part 1A `perf stat -j` JSONs (84 readings), all 5 `--perf-stages 5` logs, and all 252 Part 2 3-placement 7-arm `perf stat -j` JSONs (1,008 readings) verified **`min_pcnt_running = 100.00%`** (`<= 4` PMCs/pass).
- **Zero sampling throttle:** All 23/23 Part 1B `perf record` captures (`cycles:u`, `instructions:u`, `l2_request_g1.rd_blk_x:u` across all 7 corpora + zero-skid `ibs_op/cnt_ctl=1/` on `sqlite3` and `raddbg`) verified **`PERF_RECORD_THROTTLE = 0`**.
- **Lock hygiene:** All timed Part 1A, Part 1B, and final Part 2 replay runs executed under per-command `exclusive.sh` on a **100% quiet 9700X** (zero `other processes busy` warnings on any timed run; full lock stderr & host snapshots in `raw/locks_hygiene.txt`).
- **Bit-identical replay verification:** All 5 exact replay arms (`stock`, `stock_unpacked`, `direct_opt`, `direct_branchless`, `direct_call`) verified **100% bit-for-bit identical** against golden `.text` and `.relocs` on both `sqlite3` (`1,109,826 B`, `15,655` relocs) and `raddbg` (`4,187,942 B`, `66,937` relocs) (`raw/part2/verify/`).

---

## Part 1 — Exact Post-`#5239` `WfMop` Round-Trip Cost Across All 7 Corpora

### Part 1A — `--perf-stages 5` (`FUNC_BODY` vs `ENCODE`, 100.00% running share)

| Corpus | Mops | `FUNC_BODY` cyc (M) | `FUNC_BODY` ins (M) | `ENCODE` cyc (M) | `ENCODE` ins (M) | `ENCODE` cyc/mop | `ENCODE` IPC | `ENCODE` bmiss (K) | `ENCODE` L1D miss (K) | `ENCODE` L1I miss (K) | `ENCODE` OC miss (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 292,944 | 20.826 | 46.813 | **1.848** | 5.854 | **6.31** | 3.17 | 15.17 | 90.31 | 1.60 | 0.028 |
| `shell` | 81,440 | 5.978 | 14.998 | **0.557** | 1.719 | **6.84** | 3.08 | 5.43 | 25.26 | 0.47 | 0.009 |
| `radbin` | 182,676 | 12.029 | 34.717 | **1.024** | 3.477 | **5.61** | 3.39 | 6.17 | 57.04 | 0.77 | 0.015 |
| `lnk` | 300,315 | 21.581 | 54.881 | **1.726** | 5.731 | **5.75** | 3.32 | 11.72 | 90.99 | 1.28 | 0.025 |
| `raddbg` | 869,322 | 55.252 | 159.556 | **5.392** | 17.539 | **6.20** | 3.25 | 33.89 | 251.16 | 9.56 | 0.207 |

*(Full 7-corpus 3-pass × 4-PMC `perf stat -j` totals in `summary/part1_stat_totals.tsv`.)*

### Part 1B — Complete `WfMop` Round-Trip Attribution (`cycles:u` in M, `-gline-tables-only` DWARF + `perf record`)

Full breakdown from `summary/part1_attr_cyc.tsv` (instructions in `summary/part1_attr_ins.tsv`, L1D write-allocates `l2_request_g1.rd_blk_x:u` in `summary/part1_attr_rdx.tsv`, zero-skid IBS retired ops in `summary/part1_attr_ibs1.tsv`):

| Corpus | Total `cycles:u` (M) | `emit_fb` (M) | `pr_ep` (M) | `raw_c` (M) | `mflsh` (M) | `trim` `#5302` (M) | `retro` (M) | `enc_vec+pad` (M) | `enc_side` (lbl+br+rel) (M) | `sib_c` (M) | `tpatch` (M) | **Total `WfMop` RT (M / %)** | **Strictly Removable Ceiling (M)** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 44.417 | 0.946 | 0.087 | 0.017 | 0.133 | 0.030 | 0.137 | 0.979 | 0.553 | 0.007 | 0.073 | **2.961 (6.67%)** | **2.152** |
| `shell` | 15.407 | 0.284 | 0.020 | 0.014 | 0.044 | 0.012 | 0.058 | 0.186 | 0.084 | 0.004 | 0.016 | **0.722 (4.68%)** | **0.538** |
| `lua33` | 39.412 | 0.280 | 0.040 | 0.013 | 0.043 | 0.023 | 0.030 | 0.336 | 0.175 | 0.000 | 0.036 | **0.976 (2.48%)** | **0.699** |
| `musl1336` | 112.305 | 0.728 | 0.078 | 0.509 | 0.102 | 0.063 | 0.063 | 1.010 | 0.619 | 0.008 | 0.219 | **3.398 (3.03%)** | **1.926** |
| `radbin` | 41.850 | 0.620 | 0.020 | 0.050 | 0.050 | 0.007 | 0.033 | 0.693 | 0.360 | 0.000 | 0.033 | **1.866 (4.46%)** | **1.383** |
| `lnk` | 55.239 | 1.043 | 0.052 | 0.044 | 0.132 | 0.016 | 0.056 | 1.186 | 0.599 | 0.012 | 0.048 | **3.187 (5.77%)** | **2.425** |
| `raddbg` | 158.469 | 2.606 | 0.048 | 0.826 | 0.215 | 0.040 | 0.135 | 3.178 | 1.796 | 0.000 | 0.167 | **9.010 (5.69%)** | **6.046** |

*Strictly Removable Ceiling = `emit_fb + pr_ep + mflsh + enc_vec + enc_pad + sib_c` (the buckets that vanish if `WfMop` packing + `wf_encode_flush` encoding were replaced by a hypothetical 0-cycle direct encoder; `raw_c`, `#5302` trim, `retro`, label/branch/reloc side records, and `tpatch` remain mandatory work).*

**Zero-skid IBS & L1D Write-Allocate Confirmation:**
- `emit_fb` instructions vs zero-skid `ibs_op/cnt_ctl=1/` retired ops:
  - `sqlite3`: `2.554 M` insns (`8.72 ins/mop`) vs `2.805 M` IBS ops (`9.58 ops/mop`).
  - `raddbg`: `8.751 M` insns (`10.07 ins/mop`) vs `8.512 M` IBS ops (`9.79 ops/mop`).
- `l2_request_g1.rd_blk_x:u` (L1D store write-allocates): `emit_fb` generates only **`0.3 K`** (`sqlite3`) / **`2.4 K`** (`raddbg`) store write-allocates; `enc_vec` generates `0.9 K` / `6.1 K`; while random branch patching in `tile_branch_patch` + `fold_local_relocs` generates `11.7 K` / `41.7 K` (irreducible by Direct-to-x86).

### Part 1C — 7-Corpus Mop-Opcode & Operand-Shape Census (`1,374/1,374` parity, `log_overflows = 0`)

| Corpus | Total Mops | Pure `<= 8 B` fast | Rare `<= 8 B` | SIB `<= 8 B` | SIB `9 B` | `RAW` (`<=8`/`9-15`/`>15`/`rrel`) | `LABEL` | `BRANCH` | `RELOC` | `NOP` (`#5302`) | `#5302` Trimmed Fns | `SETCC->JCC` | Flushes | SIB Chunks |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 292,944 | **70.98%** | 1.70% | 0.14% | 0 | 0.84% (932/9/9/0) | 10.24% | 9.65% | 5.34% | 1.10% | 1,540/2,602 (59.2%) | 10,743 | 57 | 1.37% |
| `shell` | 81,440 | **68.15%** | 1.53% | 0.14% | 0 | 1.17% (400/4/0/0) | 9.47% | 9.40% | 9.30% | 0.83% | 320/546 (58.6%) | 2,520 | 18 | 1.18% |
| `lua33` | 82,341 | **69.47%** | 1.63% | 0.03% | 0 | 2.45% (895/20/1/0) | 10.42% | 7.62% | 6.36% | 2.01% | 815/1,088 (74.9%) | 1,806 | 39 | 0.35% |
| `musl1336` | 265,071 | **57.86%** | 1.08% | 0.05% | 0 | 20.79% (29,906/153/17/0) | 8.47% | 6.31% | 3.54% | 1.90% | 1,871/2,934 (63.8%) | 4,768 | 1,774 | 0.52% |
| `radbin` | 182,676 | **73.68%** | 1.30% | 0.02% | 0 | 2.41% (2,286/112/2/20) | 8.16% | 8.59% | 5.29% | 0.55% | 402/610 (65.9%) | 4,296 | 54 | 0.15% |
| `lnk` | 300,315 | **74.52%** | 1.41% | 0.07% | 0 | 2.17% (3,818/103/7/11) | 8.57% | 7.49% | 4.88% | 0.91% | 1,123/1,670 (67.2%) | 6,418 | 68 | 0.56% |
| `raddbg` | 869,322 | **72.01%** | 0.90% | 0.01% | 0 | 6.85% (31,039/2,449/70/2,261) | 6.30% | 6.04% | 7.44% | 0.44% | 1,507/2,465 (61.1%) | 16,197 | **2,380** | 0.12% |

**Top 12 Mop Opcodes across all 7 corpora (`2,074,109` total mops; full 64-op table in `summary/part1_opcode_freq.tsv`):**
1. `LOAD_DISP`: `21.00%` (`sqlite3`) / `26.78%` (`raddbg`) / `22.69%` (all-7)
2. `STORE_DISP`: `8.05%` / `17.37%` / `13.95%`
3. `MOV_RR`: `12.29%` / `5.32%` / `8.58%`
4. `LABEL`: `10.24%` / `6.30%` / `7.91%`
5. `MOV_RI32`: `5.58%` / `5.45%` / `5.56%`
6. `JCC_REL32`: `6.02%` / `3.39%` / `4.10%`
7. `CALL_REL32`: `4.55%` / `3.93%` / `3.92%`
8. `JMP_REL32`: `3.63%` / `2.65%` / `3.12%`
9. `PUSH_R`: `4.02%` / `2.03%` / `3.06%`
10. `LEA_DISP`: `1.23%` / `3.56%` / `2.35%`
11. `CMP_RI`: `3.28%` / `1.78%` / `2.24%`
12. `LEA_RIP`: `0.80%` / `3.52%` / `2.19%`

**Post-`#5239` Compact-Encoding Hit Rates (`summary/part1_mop_census_7corpora.tsv`):**
- `sqlite3`: `disp0` `7,436` + `disp8` `65,210` (`72.1%` of `100,746` disp ops narrowed vs `27,346` `disp32`), `imm8_alu` `17,374 / 22,433` (`77.4%`), `mov0->xor` `8,235 / 16,348` (`50.4%`), `drop_rex` `32,426` (`11.1%` of all mops).
- `raddbg`: `disp0` `35,234` + `disp8` `97,055` (`30.9%` of `428,153` disp ops), `imm8_alu` `27,214 / 33,856` (`80.4%`), `mov0->xor` `17,479 / 47,414` (`36.9%`), `drop_rex` `71,539` (`8.2%` of all mops).

---

## Part 2 — Standalone 9700X Trace-Replay Microbenchmark & L1I Code-Size Check

### Replay Arm Architecture (`scripts/wf_v4c_replay.c`, `-O3 -march=znver5`, 3 code placements `p0/p1040/p2096`)
To avoid any harness bias (an initial audit caught Clang folding a packed->repack loop into one `and` and emitting ternary branches/spills in an unoptimized Arm 2), the final replay suite tests **both** a packed stock baseline and a **fair 16-byte unpacked-operand stream** (`WfUnpackedEv { kind, op, sz, dst, src, aux, fl, pad, imm, aux_idx }`) fed identically to all unpacked arms:
- **`stock`** (packed `uint64_t` stream): `mops[mc++] = ev` + stock 16-wide AVX-512 `arm1_encode_flush` + `#5302` trim. **100% bit-identical.**
- **`stock_unpacked`** (fair Arm 1 baseline): Reads unpacked fields, executes real `wf_mop_pack` (verified un-folded in `raw/part2/l1i/disasm_replay_arm1_unpacked.txt`), stores into 64 KiB `mops[]` ring, flushes via stock 16-wide AVX-512 `arm1_encode_flush` + `#5302` trim. **100% bit-identical.**
- **`direct_opt`** (steelman Arm 2a): Reads identical unpacked fields, 2-load SoA LUT (`2 KiB wf_lut_tmpl + 1 KiB wf_lut_meta`), zero `NO_REX`/reg-mode branches (`cmov`), local-register `text_pos`/`pc`/`rc`, exact `#5239` + `#5302` trim. **100% bit-identical.**
- **`direct_branchless`** (zero-`fl`-mispredict Arm 2b): Same unpacked stream + SoA LUT, handling `fl==0`, `LABEL`, `JCC`/`JMP`, and `CALL` **100% branchlessly** via `cmov`/bitmasks + dummy-slot stores (verified **only 3 branches in the entire hot loop** in `raw/part2/l1i/disasm_replay_arm2_branchless.txt`). **100% bit-identical.**
- **`direct_notrim`** (`#5302` sensitivity): Identical to `direct_branchless` without `#5302` `memmove` + label/patch/reloc shifting.
- **`direct_fixed_floor`** (theoretical physical floor): Drops `#5239` compact narrowing, drops bare-REX omission, AND drops `#5302` trim (`+31.1%` / `+15.8%` `.text` bloat — violates GO gate compactness, isolates absolute scalar LUT speed floor).
- **`direct_call`** (ONLY L1I-compliant `<= 12 KB` Arm 2): Out-of-line `noinline` `arm2_emit_opt_noinline`. **100% bit-identical.**

### Part 2A — 3-Placement Median 4-PMC Hardware Replay Results (`100.00%` running share, `--reps 0` subtracted)

#### `sqlite3.c` (`292,944` mops, `500` reps/pass, 3 placements `p0/p1040/p2096`, `< 0.7%` placement spread)

| Arm | Bit-Identical? | `cycles:u` (M) | cyc/mop | `Δ` vs `stock_unpacked` | `insns:u` (M) | ins/mop | IPC | `bmiss` (K) | `L1D` miss (K) | `L2DC` miss (K) | `rd_blk_x` (K) | `OC_MISS` (K) | ms/iter |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `stock` (packed) | YES (`1,109,826 B`) | **3.077** | 10.50 | `-0.683 M` | 9.842 | 33.60 | 3.20 | 31.39 | 161.90 | 2.27 | 8.20 | 19.74 | 0.555 |
| **`stock_unpacked`** (fair Arm 1) | **YES (`1,109,826 B`)** | **3.761** | **12.84** | **`+0.000 M`** | **15.846** | **54.09** | **4.21** | **33.60** | **202.22** | **0.72** | **7.59** | **349.71** | **0.679** |
| `direct_opt` | YES (`1,109,826 B`) | 7.907 | 26.99 | **`+4.147 M` (2.10×)** | 25.575 | 87.30 | 3.23 | 97.17 | 132.41 | 0.56 | 7.49 | 33.04 | 1.427 |
| `direct_branchless` | YES (`1,109,826 B`) | 9.239 | 31.54 | **`+5.479 M` (2.46×)** | 40.776 | 139.19 | 4.41 | 39.06 | 132.11 | 0.45 | 7.33 | 72.05 | 1.668 |
| `direct_notrim` | NO (`+6,442 B` `.text`) | 8.790 | 30.00 | **`+5.029 M` (2.34×)** | 38.738 | 132.24 | 4.41 | 36.88 | 131.04 | 0.44 | 7.20 | 44.33 | 1.586 |
| `direct_fixed_floor` | NO (`+345,383 B` / `+31.1%`) | 6.752 | 23.05 | **`+2.991 M` (1.80×)** | 29.879 | 102.00 | 4.43 | 35.68 | 138.53 | 0.49 | 11.15 | 450.41 | 1.220 |
| `direct_call` (L1I-safe) | YES (`1,109,826 B`) | 9.844 | 33.60 | **`+6.084 M` (2.62×)** | 46.144 | 157.52 | 4.69 | 40.46 | 132.06 | 0.45 | 7.78 | 34.19 | 1.777 |

#### `raddbg_main.c` (`869,322` mops, `200` reps/pass, 3 placements `p0/p1040/p2096`, `< 0.7%` placement spread)

| Arm | Bit-Identical? | `cycles:u` (M) | cyc/mop | `Δ` vs `stock_unpacked` | `insns:u` (M) | ins/mop | IPC | `bmiss` (K) | `L1D` miss (K) | `L2DC` miss (K) | `rd_blk_x` (K) | `OC_MISS` (K) | ms/iter |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `stock` (packed) | YES (`4,187,942 B`) | **7.437** | 8.55 | `-2.305 M` | 28.490 | 32.77 | 3.83 | 55.25 | 434.24 | 3.32 | 28.23 | 46.26 | 1.343 |
| **`stock_unpacked`** (fair Arm 1) | **YES (`4,187,942 B`)** | **9.742** | **11.21** | **`+0.000 M`** | **46.097** | **53.03** | **4.73** | **56.06** | **556.16** | **4.65** | **28.95** | **1,015.21** | **1.759** |
| `direct_opt` | YES (`4,187,942 B`) | 20.847 | 23.98 | **`+11.104 M` (2.14×)** | 77.583 | 89.25 | 3.72 | 161.63 | 382.70 | 4.45 | 27.25 | 89.73 | 3.762 |
| `direct_branchless` | YES (`4,187,942 B`) | 26.278 | 30.23 | **`+16.536 M` (2.70×)** | 117.789 | 135.50 | 4.48 | 85.74 | 382.41 | 4.42 | 28.19 | 273.53 | 4.743 |
| `direct_notrim` | NO (`+7,686 B` `.text`) | 25.406 | 29.22 | **`+15.663 M` (2.61×)** | 112.542 | 129.46 | 4.43 | 82.66 | 377.82 | 4.09 | 26.66 | 126.90 | 4.586 |
| `direct_fixed_floor` | NO (`+661,479 B` / `+15.8%`) | 19.817 | 22.80 | **`+10.075 M` (2.03×)** | 87.092 | 100.18 | 4.39 | 82.19 | 386.42 | 4.73 | 29.49 | 1,219.51 | 3.576 |
| `direct_call` (L1I-safe) | YES (`4,187,942 B`) | 28.144 | 32.38 | **`+18.402 M` (2.89×)** | 133.209 | 153.23 | 4.73 | 92.85 | 382.32 | 4.22 | 28.87 | 104.51 | 5.078 |

*Even under the maximally generous credit subtracting 100% of `direct_opt`'s extra replay-loop `fl` branch mispredicts (`+63.57 K` / `+105.57 K` at `18 cyc/bmiss` = `1.14 M` / `1.90 M` cyc), `direct_opt` remains **`+3.00 M` (`1.80×`) slower** on `sqlite3` and **`+9.21 M` (`1.95×`) slower** on `raddbg`.*

### Part 2B — Real `c_wavefront.c` L1I Code-Size Check (`Clang 23.1.4 -O3 -march=znver5`, `summary/part2_l1i_sizes.tsv`)

Measured by compiling full `wf_cc.c` with `wf_emit_mop_fast` / `wf_store_mop32` / `wf_mop_put` replaced by `static const wf_v4c_direct_lut[256]` (letting Clang constant-fold compile-time-known `op` call sites):

| ELF Section / Symbol | Stock (`7f176179`) | `lut_inline_compact` (post-`#5239`) | `Δ` Compact | `lut_inline_fixed` (no `#5239`) | `Δ` Fixed | `lut_outofline_pm` (`preserve_most`) | `Δ` Out-of-Line |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`.text.wf_hot_be`** (`<= 12,288 B` ceiling!) | **10,455 B** | **14,991 B (FAIL)** | **`+4,536 B` (+43.4%)** | **13,027 B (FAIL)** | **`+2,572 B` (+24.6%)** | **11,016 B (PASS)** | `+561 B` (+5.4%) |
| **`.text.wf_warm_be`** | 27,683 B | **44,591 B** | **`+16,908 B` (+61.1%)** | 33,075 B | `+5,392 B` (+19.5%) | 25,969 B | `-1,714 B` (-6.2%) |
| **`.text.wf_hot_enc`** (`wf_encode_flush`) | 3,509 B | 3,509 B *(removable)* | — | 3,509 B | — | 3,509 B | — |
| **`.rodata`** | 70,883 B | 74,979 B | `+4,096 B` | 74,979 B | `+4,096 B` | 74,979 B | `+4,096 B` |
| `wf_eval_expr` | 4,328 B | 6,899 B | `+2,571 B` | 5,492 B | `+1,164 B` | 4,458 B | `+130 B` |
| `wf_lower_function_body_fast` | 2,606 B | 3,534 B | `+928 B` | 3,369 B | `+763 B` | 2,732 B | `+126 B` |
| `wf_lower_function` | 1,942 B | 2,616 B | `+674 B` | 2,254 B | `+312 B` | 1,917 B | `-25 B` |
| `wf_eval_direct_call_hot` | 1,495 B | 1,871 B | `+376 B` | 1,827 B | `+332 B` | 1,480 B | `-15 B` |
| `wf_emit_load_warm` | 197 B | 590 B | `+393 B` (3.0×) | 455 B | `+258 B` | 188 B | `-9 B` |
| `wf_emit_cond` | 305 B | 500 B | `+195 B` | 437 B | `+132 B` | 312 B | `+7 B` |
| `wf_v4c_emit_direct_pm` | — | — | — | — | — | 353 B | `+353 B` |

---

## Directory Contents

- `provenance.txt` — exact host, kernel, CPU, governor, THP, Clang, `perf`, and commit metadata.
- `SHA256SUMS` — SHA-256 verification manifest for all committed files.
- `summary/` — parsed TSVs (`part1_stat_totals.tsv`, `part1_attr_{cyc,ins,rdx,ibs1}.tsv`, `part1_mop_census_7corpora.tsv`, `part1_opcode_freq.tsv`, `part2_replay_{med3,per_pad}.tsv`, `part2_l1i_sizes.tsv`).
- `scripts/` — complete reproducible C/Python/bash harness (`wf_v4c_replay.c`, `make_mop_tracer.py`, `make_l1i_probe.py`, runners, analyzers).
- `raw/` — raw `perf stat -j` JSONs, `--perf-stages 5` logs, `perf record` throttle/report/IP-hist/annotate receipts, 7-corpus mop census JSONs, `1,374/1,374` parity & `.o` SHA-256s, `-gline-tables-only` `.text` identity receipt, `readelf -SW` / `nm -nS` / `objdump -d` disassemblies, `trace_and_binary_sha256.txt`, and `locks_hygiene.txt`.

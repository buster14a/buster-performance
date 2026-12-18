# Wavefront `#5276` / `#5245` / `#5278` — Phase 1C `0C` Scalar `FUNC_BODY` 9700X Pre-Build Census

Measurement-only Ryzen 7 9700X (`benchpress`, CPU 2 pinned, SMT sibling `cpu10` offline, governor `performance`, per-command `exclusive.sh`) pre-build census at untouched `buster14a/buster` `origin/main` commit `b8f097da6f4937499514a7a40a79bbbe9b19a097` (exported via `git archive`; zero production edits). Builds on prior `#5230`/`#5250` LBR and `#5318` IBS results with zero duplicate work (`#5245` Part 3 already dropped by `#5318`; `#5278` direct-pointee `&p->f`/`&p[i]` already censused in comment `7811858594`).

## Executive Verdicts

| Issue / Sub-part | Decision Gate | Measured Result on 9700X (`b8f097da`) | Verdict |
|---|---|---|---|
| **[`#5276`](https://github.com/buster14a/buster/issues/5276)** — `wf_lower_function_body_impl` (`c_wavefront_lower.c:16382`) dense statement-class dispatch | GO iff reducible chain-cascade mispredicts (above irreducible statement-class entropy, preserving `typedef + (` soundness) save `>= 40 K` branch misses (`>= 1.0 M` cyc) on `sqlite3` or `raddbg` | Zero-skid outer 9-branch chain totals **`58.32 K` (LBR) / `59.98 K` (IBS)** on `sqlite3` and **`55.06 K` (LBR) / `40.86 K` (IBS)** on `raddbg`; irreducible 1-table TAGE class entropy floor is **`44.53 K`** (`sqlite3`, `60.5%` of `73,579` stmts) and **`44.63 K`** (`raddbg`, `40.0%` of `111,471` stmts). Removable cascade ceiling is **`13.79–15.45 K` (`0.25–0.39 M` cyc)** on `sqlite3` (max `18.48 K` / `0.46 M` cyc vs unbounded order-4 Markov) and **`0.00–10.43 K` (`0.00–0.26 M` cyc)** on `raddbg` — **2.2×–3.8× below gate**. Also confirms `1` real `typedef_name (` (`TypedefRet (*fp)(...)`) in `raddbg_main.c`. | **NO-GO** |
| **[`#5245`](https://github.com/buster14a/buster/issues/5245) Part 1** — Zero-added-branch `cmov` `IDENT`/`INT` atom fetch at `9214` (ex-`7618`) + `6897` (ex-`5602`) | GO iff disposable `cmov` cuts `branch-misses:u` cleanly (`>= 15 K` `sqlite3` / `>= 25 K` `raddbg`) AND improves 3-placement paired cold wall with zero regressions | 100% SHA-256 `.o` parity (`1,374/1,374` objs) for `cmov-v1`, `cmov-v2`, and `cmov-s2`. True branch-free `cmov` verified in `objdump`. Cold 4-PMC `bmiss_u` delta: **`-8.38 K` (`v1`) / `-13.21 K` (`v2`)** on `sqlite3` (`< 15 K`), **`-4.27 K` (`v1`) / `-1.25 K` (`v2`)** on `raddbg` (`6×–20×` below `25 K`). 3-placement paired cold wall: `cmov-v1` regresses **`+0.21%..+1.20%`** (20/21 cells); zero-spill `cmov-v2` regresses **ALL 3 RAD corpora across ALL 3 pads** (`raddbg +0.34%`, `radbin +0.33%`, `lnk +0.45%`, `shell +0.16%`; `sqlite3 -0.04%` layout noise). | **NO-GO** |
| **[`#5245`](https://github.com/buster14a/buster/issues/5245) Part 2** — `IMM op IMM` inline constant fold (cross-ref [`#5309`](https://github.com/buster14a/buster/issues/5309) 64-bit fold) | GO iff inline `IMM op IMM` saves `>= 0.5 M` compile cycles OR removes `>= 0.5%` dynamic/static runtime instructions cleanly | `IMM op IMM` is **`40.6%–54.0%`** of all `wf_expr_binop_io_cold` calls on RAD (`13,948` `raddbg` -> **`0.659 M` self / `1.703 M` incl compile cycles**). Stock already folds `i32/i32` in `wf_expr_binop_io_cold:8467`, but leaves **`7,040` `i64` (`size_t` from `sizeof`) unfolded on `raddbg`, emitting `29,577` runtime mops (`3.14%` of all `940,489` mops, ~`162 KB` `.text`)**, **`5.46%`** on `radbin` (`12,896` mops), **`4.85%`** on `lnk` (`17,148` mops), **`0.82%`** on `musl`, **`0.57%`** on `lua`. Passes **both** prongs when paired with `#5309` 64-bit folding (in a compact warm helper / `wf_expr_binop_io_cold`, avoiding `.text.wf_hot_be` bloat); pure `i32/i32` inline-only saves `0` runtime instructions. | **GO** (scoped to `#5309` 64-bit + compact fold helper; **NO-GO** for `.text.wf_hot_be` inline-only `i32`) |
| **[`#5278`](https://github.com/buster14a/buster/issues/5278) C1** — `wf_infer_expr_type_cold` (`c_wavefront_lower.c:10219`) `sizeof` short-span fast path | GO iff uninstrumented self cycles `>= 0.5 M` on `raddbg`/`sqlite3` AND `>= 60%` of calls hit the fast path | Self cycles = **`2.931 M`** (`3.288 M` incl) on `raddbg` (`>= 0.5 M` passes; `sqlite3` is only `0.033 M`), **BUT** on `raddbg` **`71.8%` (`6,813 / 9,493`) of calls come from `c_wavefront_lower.c:11590` (non-`sizeof` struct-initializer brace-elision probing)**, of which `95.1%` (`6,480`) have **`span >= 8`**! Overall `span <= 7` is only **`26.6%`** (`2,522 / 9,493`), `sizeof` share is **`28.2%`**, and outer `wf_find_rparen_depth` fires only **`26` times (`0.27%`)**. Fails `>= 60%` fast-path hit gate. | **NO-GO** (opens new finding: `line 11590` struct-init probe) |
| **[`#5278`](https://github.com/buster14a/buster/issues/5278) C2** — `wf_scan_addr_taken_cold` (`c_wavefront_lower.c:14991,16965`) fast-skip | GO iff uninstrumented self cycles `>= 0.5 M` on `raddbg`/`sqlite3` AND `>= 60%` of calls hit the fast skip | Self cycles = **`1.644 M`** (`2.238 M` incl) on `raddbg` (`>= 0.5 M` passes; `sqlite3` is `0.372 M`), **BUT** stock `main` ALREADY skips **`60.2%–85.0%`** of all functions via AVX-512 `tile->amp_mask` in `wf_lower_function:16945` before calling `wf_scan_addr_taken_cold`. Among called functions, zero real unary `&` is only **`2.00%` (`20/1,000`) on `raddbg`** and **`0.69%` (`6/875`) on `sqlite3`** (`nat==0`: `1.00%` / `1.37%`; no params/decls: `0.40%` / `0.46%`) — **30×–87× below the `60%` gate**. | **NO-GO** |

---

## Audit & Measurement Hygiene

- **Base tree:** `buster14a/buster` `b8f097da6f4937499514a7a40a79bbbe9b19a097` (zero edits to `buster14a/buster`).
- **7-corpus `.o` SHA-256 parity (`1,374 / 1,374` objects, `time_only = 0`):** Verified `BYTE_IDENTICAL` across `sqlite3` (1), `shell` (1), `raddbg` (1), `radbin` (1), `lnk` (1), `Lua 5.4.8` (33), and `musl` (1,336) for `census`, `cmov-v1`, `cmov-v2`, and `cmov-s2` (`raw/census/*.parity`, `raw/b1_hw/parity_v2_s2.tsv`).
- **PMC running share:** `100.00%` (`<= 4` PMCs per pass: `cycles:u,instructions:u,branches:u,branch-misses:u`) on `6/6` stock warm profiles and `35/35` cold A/B `perf stat -j` rows.
- **`PERF_RECORD_THROTTLE == 0`:** Verified on all `43/43` retained `perf record` captures (`raw/perf_stock/*/throttle*.tsv`, `raw/perf_cmov/throttle.tsv`; initial `-c 10007` IBS trial throttled and was discarded/replaced by `-c 400000` with `THROTTLE=0`).
- **Paired after-itself (`#5266`) across 3 placements (`WF_PAD_BYTES={0,1040,2096}`, `#5237`):** `42/42` corpus × placement paired runs (`wf_bench --cpu 2 --reps 15 --pair`, `raw/b1_pair/`, `raw/b1_pair_v2/`).

---

## Part A — `#5276` (`wf_lower_function_body_impl` Hardware Dispatch Mispredict Audit)

### 1. Exact Disassembly & Cross-Function Skid Discovery
In `buster-wf-stock-g` (`wf_lower_function_body_fast` at `0x4ab840..0x4ac248`, `2,569 B`), Clang 23.1.4 lowers the outer statement-dispatch chain into **9 conditional branches**, reordering `RETURN` ahead of `LPAREN` and `LBRACE` ahead of `SEMI` (and attributing `0x4abaf3` to line `16403` in DWARF):
1. `0x4ab899` (`cmp $1,%ebp; jne`): `D1_IDENT` (`k == WF_TOK_IDENT`)
2. `0x4abaf3` (`cmp $0x13,%ebp; jne`): `D2_RBRACE` (`k == WF_TOK_RBRACE`)
3. `0x4abd3e` (`lea -0x53(%rbp); test $~2; jne`): `D3_IF_WHILE` (`k == IF || WHILE`)
4. `0x4abe7f` (`cmp $0x52,%rbp; je`): `D4_RETURN` (`k == WF_TOK_KW_RETURN`, hoisted)
5. `0x4abe84` (`cmp $0x10,%ebp; jne`): `D5_LPAREN` (`k == WF_TOK_LPAREN`)
6. `0x4abf27` (`test $8,%cl; jne`): `D6_DECL_KW` (`ROLE_DECL_KW`)
7. `0x4abf2c` (`cmp $0x12,%ebp; je`): `D7_LBRACE` (`k == WF_TOK_LBRACE`, hoisted)
8. `0x4abf31` (`cmp $0x16,%ebp; jne`): `D8_SEMI` (`k == WF_TOK_SEMI`)
9. `0x4abfc2` (`test $4,%cl; jne`): `D9_UNARY_CTRL` (`ROLE_UNARY` -> fallthrough `wf_stmt_ctrl_warm`)

Cross-checking `perf record -e branch-misses:u` (non-precise PMC) against **zero-skid LBR** (`-b -e ex_ret_brn_misp:u`, `THROTTLE=0`) and **zero-skid IBS Op** (`--raw-samples -e ibs_op/cnt_ctl=1/ -c 400000`, `THROTTLE=0`) uncovered severe Zen 5 non-precise PMC interrupt skid: non-precise `branch-misses:u` skids 5–15 instructions past `D1_IDENT`/`D3_IF_WHILE`/`D6_DECL_KW` into internal arms (`INT_IDENT_LABEL`, `INT_IF_WHILE_BODY`) and even across `call` into `wf_eval_expr`/`wf_emit_cond`, under-reporting `wf_lower_function_body_fast` (`9.05%` PMC vs `13.21%` LBR / `15.62%` IBS on `sqlite3`). Using **zero-skid LBR + IBS Op** gives exact branch-PC attribution that agrees with our dynamic `gshare` stock-chain simulator (`wf_stmt_entropy.c`) to within 3–6% on `sqlite3`!

### 2. Outer Dispatch Chain vs Irreducible Statement-Class Entropy (`summary/partA_5276_summary.tsv`)

| Corpus | Stmts | `fb` self cyc (`%`) | `fb` `bmiss` PMC (`%`) | Outer 9-br LBR (`K`) | Outer 9-br IBS (`K`, `n/tot`) | `gshare` Chain Sim (`K`) | Irreducible 1-Table TAGE Floor (`K`, `%`) | Order-4 Markov Floor (`K`) | Hybrid `IDENT`+Table (`K`) | Removable Ceiling vs TAGE (`K`, `LBR/IBS`) | Removable Cycles `@18–25` (`M`, `LBR/IBS`) | `typedef_name (` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | 73,579 | 3.757 M (7.99%) | 61.93 K (9.05%) | **58.32 K** | **59.98 K** (`44/502`) | 61.76 K | **44.53 K** (60.5%) | 41.50 K | 51.48 K | **13.79 / 15.45 K** | **0.25–0.34 / 0.28–0.39 M** | **0** |
| **`raddbg`** | 111,471 | 4.436 M (2.24%) | 64.85 K (4.10%) | **55.06 K** | **40.86 K** (`14/542`) | 62.12 K | **44.63 K** (40.0%) | 47.70 K | 49.74 K | **10.43 / 0.00 K** | **0.19–0.26 / 0.00 M** | **1** |
| `radbin` | 38,529 | 1.096 M (2.16%) | 14.41 K (2.83%) | 14.03 K | 13.19 K (`5/193`) | 18.02 K | 12.29 K (31.9%) | 14.21 K | 13.91 K | 1.74 / 0.90 K | 0.03–0.04 / 0.02 M | 0 |
| `lnk` | 49,508 | 1.870 M (2.88%) | 25.62 K (3.56%) | 24.18 K | 31.57 K (`10/228`) | 29.27 K | 21.57 K (43.6%) | 23.05 K | 24.44 K | 2.61 / 10.00 K | 0.05–0.07 / 0.18–0.25 M | 0 |
| `lua` (33) | 16,463 | 0.748 M (1.76%) | 12.65 K (2.29%) | 12.40 K | 13.47 K (`6/246`) | 12.12 K | 8.33 K (50.6%) | 8.37 K | 9.77 K | 4.07 / 5.14 K | 0.07–0.10 / 0.09–0.13 M | 0 |
| `musl` (1336) | 32,390 | 1.862 M (1.30%) | 27.57 K (2.15%) | 28.72 K | 17.21 K (`2/149`) | 23.00 K | 16.49 K (50.9%) | 17.22 K | 19.47 K | 12.23 / 0.72 K | 0.22–0.31 / 0.01–0.02 M | 0 |
| `shell` | 17,090 | — | — | — | — | 14.95 K | 10.67 K (62.4%) | 10.04 K | 12.39 K | — | — | 0 |

### 3. Per-Branch Outer Dispatch Breakdown (`sqlite3` & `raddbg`, `summary/partA_5276_exact_buckets.tsv`)

| Outer Branch PC | Branch | `sqlite3` LBR (`K`, `n`) | `sqlite3` IBS (`K`, `n`) | `raddbg` LBR (`K`, `n`) | `raddbg` IBS (`K`, `n`) |
|---|---|---:|---:|---:|---:|
| `0x4ab899` | `D1_IDENT` | **26.34 K** (416) | **25.90 K** (19) | **33.03 K** (138) | **23.35 K** (8) |
| `0x4abaf3` | `D2_RBRACE` | 8.29 K (131) | 9.54 K (7) | 11.01 K (46) | 8.76 K (3) |
| `0x4abd3e` | `D3_IF_WHILE` | 8.55 K (135) | 9.54 K (7) | 5.27 K (22) | 2.92 K (1) |
| `0x4abe7f` | `D4_RETURN` | 6.08 K (96) | 2.73 K (2) | 1.20 K (5) | 2.92 K (1) |
| `0x4abe84` | `D5_LPAREN` | 4.24 K (67) | 9.54 K (7) | 0.48 K (2) | 0.00 K (0) |
| `0x4abf27` | `D6_DECL_KW` | 1.52 K (24) | 1.36 K (1) | 0.48 K (2) | 2.92 K (1) |
| `0x4abf2c` | `D7_LBRACE` | 0.57 K (9) | 1.36 K (1) | 2.87 K (12) | 0.00 K (0) |
| `0x4abf31` | `D8_SEMI` | 1.39 K (22) | 0.00 K (0) | 0.48 K (2) | 0.00 K (0) |
| `0x4abfc2` | `D9_UNARY_CTRL` | 1.33 K (21) | 0.00 K (0) | 0.24 K (1) | 0.00 K (0) |
| **Sum Outer 9** | | **58.32 K** (921) | **59.98 K** (44) | **55.06 K** (230) | **40.86 K** (14) |
| **Sum Internal Arms** | (e.g. `RBRACE_CTRL_CLOSE`, `FAST_ASSIGN`, `TYPEDEF`, `RETURN_BODY`) | **32.10 K** (507) | **49.07 K** (36) | **53.14 K** (222) | **46.70 K** (16) |

- **Why `#5276` fails the gate:** `74%–100%` of the outer chain's hardware branch misses are **irreducible statement-class entropy** (`D1_IDENT` + `D2_RBRACE` + `D3_IF_WHILE` alone account for `74%–89%` of outer misses, because C statement sequences inherently alternate unpredictably among `IDENT`, `}`, `if`/`while`, and decls). Meanwhile `35%–53%` of `wf_lower_function_body_fast`'s misses sit in **internal arm branches** (`INT_RBRACE_CTRL_CLOSE` `14.4–24.7 K`, `INT_IDENT_FAST_ASSIGN` `9.6 K`, `INT_IDENT_TYPEDEF` `12.5 K` on `raddbg`) which an outer dispatch table cannot remove.
- **C17 `typedef_name (` correctness:** Across `339,030` statements in 7 corpora (`summary/partA_5276_typedef_lparen_7corpora.tsv`), `raddbg_main.c` contains **`1` real occurrence** (`tdef_lp_sample_0: 1,16,58,1,17,16,1,58` -> `TypedefRet (*fp)(TypedefArg *...)`), confirming Opus review `7805995405`: checking `k1 == LPAREN` before `WF_SYM_TYPEDEF` would miscompile `raddbg_main.c`.

---

## Part B1 — `#5245` Part 1 (`cmov` `IDENT`/`INT` Atom Fetch at `9214` + `6897`)

### 1. Codegen & Ablations Tested (`patches_and_probes/cmov_5245_*.patch`)
- **LLVM codegen trap confirmed:** Clang 23.1.4 splits `(fast_id | fast_int) != 0` and `(wf_role_lut[k1] & id_mask & POSTFIX) == 0` **back into conditional branches** unless guarded by 0-instruction `__asm__("" : "+r"(x))` barriers (matching `llm-memory` `select-compiled-to-a-branch.md`). All 3 disposable variants were verified truly branch-free in `objdump -d`:
  - **`cmov-v1`** (`cmov_5245_p1.patch`): both Site 1 (`wf_eval_expr:9214`, ex-`7618`, `-38 B`, zero address drift on all 5 hot symbols) + Site 2 (`wf_eval_direct_call_hot:6897`, ex-`5602`, `+0 B`).
  - **`cmov-v2`** (`cmov_5245_v2.patch`): improved Site 1 using `(uint32_t)(k - 1u) <= 1u` (`is_id = k & 1u`, eliminates the `0x10(%rsp)` stack spill, shrinks `wf_eval_expr` `-69 B` to `0x10a3`) + Site 2 (`6897`).
  - **`cmov-s2`** (`cmov_5245_s2.patch`): Site 2 (`wf_eval_direct_call_hot:6897`) ONLY ablation.
- **100% `.o` SHA-256 parity:** `1,374 / 1,374` objects exact byte-match across all 7 corpora for all 3 variants.

### 2. Non-Multiplexed 4-PMC Cold `perf stat` (`100.00%` Running Share, `summary/partB1_5245_cold_4pmc.tsv`)

| Corpus | `cmov-v1` `Δ bmiss` | `cmov-v1` `Δ cyc` | `cmov-v1` `Δ insns` | `cmov-v2` `Δ bmiss` | `cmov-v2` `Δ cyc` | `cmov-v2` `Δ insns` | `cmov-s2` `Δ bmiss` |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | **-8.38 K** (-1.33%) | +0.755 M (+1.78%) | +2.557 M (+2.63%) | **-13.21 K** (-2.09%) | -0.165 M (-0.39%) | +1.740 M (+1.79%) | -3.83 K (-0.61%) |
| `shell` | -1.05 K (-0.51%) | +0.209 M (+1.39%) | +0.807 M (+2.30%) | -1.59 K (-0.76%) | +0.080 M (+0.53%) | +0.508 M (+1.45%) | -0.81 K (-0.39%) |
| **`raddbg`** | **-4.27 K** (-0.35%) | +2.265 M (+1.39%) | +6.721 M (+1.36%) | **-1.25 K** (-0.10%) | +0.088 M (+0.05%) | +1.665 M (+0.34%) | **+1.10 K** (+0.09%) |
| `radbin` | -1.27 K (-0.30%) | +0.074 M (+0.17%) | +2.117 M (+1.62%) | -1.77 K (-0.41%) | -0.314 M (-0.71%) | +0.779 M (+0.60%) | +0.46 K (+0.11%) |
| `lnk` | -1.45 K (-0.23%) | +0.876 M (+1.53%) | +2.888 M (+1.84%) | -1.84 K (-0.30%) | +0.088 M (+0.15%) | +1.103 M (+0.70%) | +1.02 K (+0.17%) |
| `lua` (33) | **+1.97 K** (+0.38%) | +0.441 M (+1.13%) | +1.104 M (+1.17%) | -3.78 K (-0.73%) | +0.044 M (+0.11%) | +0.147 M (+0.16%) | -3.23 K (-0.62%) |
| `musl` (1336) | -8.86 K (-0.85%) | +0.159 M (+0.14%) | +1.597 M (+0.53%) | -12.20 K (-1.18%) | +0.176 M (+0.16%) | +0.847 M (+0.28%) | -6.53 K (-0.63%) |

### 3. 3-Placement Paired After-Itself Cold Wall (`WF_PAD_BYTES={0,1040,2096}`, `reps=15`, `summary/partB1_5245_3pad_wall.tsv`)

| Corpus | `cmov-v1` `p0` | `cmov-v1` `p1040` | `cmov-v1` `p2096` | `cmov-v1` Geomean | `cmov-v2` `p0` | `cmov-v2` `p1040` | `cmov-v2` `p2096` | `cmov-v2` Geomean |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | 1.0106 | 1.0094 | 1.0106 | **+1.02%** | 1.0015 | 0.9987 | 0.9985 | **-0.04%** |
| `shell` | 1.0107 | 1.0071 | 1.0098 | **+0.92%** | 1.0057 | 0.9999 | 0.9991 | **+0.16%** |
| **`raddbg`** | 1.0104 | 1.0125 | 1.0103 | **+1.11%** | 1.0027 | 1.0049 | 1.0027 | **+0.34%** |
| `radbin` | 1.0109 | 1.0080 | 1.0111 | **+1.00%** | 1.0021 | 1.0053 | 1.0025 | **+0.33%** |
| `lnk` | 1.0145 | 1.0106 | 1.0109 | **+1.20%** | 1.0041 | 1.0058 | 1.0037 | **+0.45%** |
| `lua` (33) | 1.0059 | 1.0035 | 1.0050 | **+0.48%** | 1.0025 | 0.9982 | 0.9952 | **-0.14%** |
| `musl` (1336) | 1.0035 | 1.0043 | 0.9984 | **+0.21%** | 0.9998 | 1.0002 | 0.9985 | **-0.05%** |

### 4. Root Cause from Zero-Skid LBR (`summary/partB1_5245_lbr_summary.tsv`) & `--perf-stages`
- **Mispredict conservation / transfer:** Eliminating `k == WF_TOK_IDENT` (`0x4ac2ec`: `263` LBR topM on `sqlite3`, `129` on `raddbg`) transfers most mispredicts directly onto the merged `(k-1)<=1` (`147` / `100`), `is_call` (`180 -> 229` on `sqlite3`, `57 -> 105` on `raddbg`), and `has_post` (`174 -> 232` on `sqlite3`, `70 -> 62` on `raddbg`) branches. At Site 2 (`wf_eval_direct_call_hot:6897`), `raddbg` actually **increases** LBR topM (`88 -> 120`, `+36%`).
- **Critical-path load latency & backend stalls:** Speculatively executing `binds[id_idx]` on every `INT` leaf adds `+1.67–6.72 M` dynamic instructions and `+1.30–3.20 M` `BE_STAL` in `FUNC_BODY` (`raw/b1_hw/perf_stages_ablations.txt`), outweighing the tiny `-1.25 K.. -13.21 K` `bmiss_u` reduction. Both `cmov-v1` and `cmov-v2` fail both prongs of the `#5245` Part 1 GO gate -> **NO-GO**.

---

## Part B2 — `#5245` Part 2 (`IMM op IMM` Inline Constant Fold & `#5309` 64-bit Cross-Reference)

(`summary/partB2_5245_imm_fold.tsv`, `raw/census/*.tsv`)

| Corpus | `binop_cold` Calls | `IMM op IMM` Total (`%` of cold) | `i32/i32` Folded Cold | **`i64` Unfolded (`#5309`)** | **`i64` Unfolded Mops (`%` of all mops)** | Est. `.text` Save / Total `.text` | Unary `IMM` Cold | Zero-ID ALU | `binop_cold` Self / Incl (`M` cyc) | `IMM op IMM` Share Self / Incl (`M` cyc) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | 34,388 | **13,948** (40.6%) | 6,905 | **7,040** | **29,577 (3.14%)** | **~162.4 KB** / 5,164 KB | 1,437 | 474 | 1.624 / 4.199 M | **0.659 / 1.703 M** |
| **`radbin`** | 18,078 | **9,756** (54.0%) | 6,665 | **3,088** | **12,896 (5.46%)** | **~67.8 KB** / 1,241 KB | 362 | 311 | 0.624 / 1.253 M | **0.337 / 0.676 M** |
| **`lnk`** | 20,736 | **10,968** (52.9%) | 6,998 | **3,965** | **17,148 (4.85%)** | **~89.0 KB** / 1,836 KB | 483 | 307 | 0.805 / 1.708 M | **0.426 / 0.903 M** |
| `musl` (1336) | 11,340 | 1,276 (11.3%) | 724 | **551** | **2,257 (0.82%)** | ~9.6 KB / 1,171 KB | 1,745 | 18 | 0.573 / 2.449 M | 0.064 / 0.276 M |
| `lua` (33) | 5,305 | 3,709 (69.9%) | 2,772 (+820 sub32/u32) | **117** | **495 (0.57%)** | ~2.3 KB / 397 KB | 3,271 | 106 | 0.145 / 0.459 M | 0.101 / 0.321 M |
| `sqlite3` | 5,925 | 1,465 (24.7%) | 1,149 | 316 | 1,141 (0.38%) | ~5.6 KB / 1,501 KB | 2,188 | 1 | 0.357 / 0.729 M | 0.088 / 0.180 M |
| `shell` | 2,342 | 1,512 (64.6%) | 1,453 | 59 | 268 (0.31%) | ~1.3 KB / 430 KB | 476 | 0 | — | — |

- **Key finding:** On RAD (`raddbg`, `radbin`, `lnk`), `sizeof(...)` returns 64-bit `size_t` constants (`WF_VAL_IMM` with `ty = 3u/7u`), and stock `wf_expr_binop_io_cold:8467` only folds `lv_ty == 2u && rv_ty == 2u` (`int`). Consequently, `7,040` `i64` constant ops on `raddbg` (`-`: `3,089`, `*`: `2,216`, `>`: `1,330`, `/`: `210`) fall through to full runtime code emission (`29,577` mops = **`3.14%`** of all emitted mops; **`5.46%`** on `radbin`, **`4.85%`** on `lnk`, **`0.82%`** on `musl`, **`0.57%`** on `lua`)!
- **Design guidance & verdict:** **GO** on `#5245` Part 2 **when unified with `#5309` 64-bit constant folding** (passes BOTH `>= 0.5 M` compile cycles on `raddbg` — `0.659 M` self / `1.703 M` incl plus downstream encode/ELF savings from `-29,577` fewer mops — AND `>= 0.5%` static runtime instructions across 5 of 7 corpora!). Keep `.text.wf_hot_be` untouched (do NOT inline a big switch into `wf_eval_expr` given `L1I` ceiling); handle `i32` + `i64` folding inside `wf_expr_binop_io_cold` (or a compact warm register-arg helper). Zero-identity ALU (`ADD/SUB/OR/XOR/SHL/SHR` with `0`) is negligible (`1` `sqlite3`, `474` `raddbg`) and does not warrant hot-path code.

---

## Part C — `#5278` Remaining Unmeasured Parts (`wf_infer_expr_type_cold` & `wf_scan_addr_taken_cold`)

*(Direct-pointee `&p->f`/`&p[i]` placement was already censused in comment `7811858594` and is intentionally not re-measured.)*

### 1. Part C1 — `wf_infer_expr_type_cold` (`c_wavefront_lower.c:10219`, `summary/partC1_5278_infer_sizeof.tsv`)

| Corpus | `infer` Self / Incl (`M` cyc) | `sizeof_cold` Self / Incl (`M` cyc) | `infer` Calls | `span == 1` | `span 2..3` | `span 4..7` | `span >= 8` | `span <= 7` (`%`) | `sizeof` Callers (`4683+4800`) | **Non-`sizeof` `line 11590` (`%`)** | Outer `rparen_depth` | `deref_rparen` | Already `fast_done` | Slow Path |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | **2.931 / 3.288 M** | 1.228 / 2.476 M | **9,493** | 87 | 352 | 2,083 | **6,971** | **26.6%** | 2,680 (28.2%) | **6,813 (71.8%)** | **26 (0.27%)** | 1,459 | 523 | **8,970 (94.5%)** |
| `lnk` | 0.500 / 0.500 M | 0.286 / 0.889 M | 1,823 | 12 | 223 | 1,082 | 506 | 72.2% | 1,751 (96.1%) | 72 (3.9%) | 1 | 646 | 371 | 1,452 |
| `radbin` | 0.249 / 0.254 M | 0.188 / 0.477 M | 874 | 17 | 63 | 636 | 158 | 81.9% | 839 (96.0%) | 35 (4.0%) | 1 | 634 | 148 | 726 |
| `musl` (1336) | 0.186 / 0.158 M | 0.072 / 0.458 M | 502 | 163 | 221 | 66 | 52 | 89.6% | 500 (99.6%) | 2 (0.4%) | 30 | 16 | 327 | 175 |
| `lua` (33) | 0.055 / 0.060 M | 0.026 / 0.115 M | 54 | 2 | 3 | 35 | 14 | 74.1% | 54 (100%) | 0 (0.0%) | 0 | 20 | 11 | 43 |
| **`sqlite3`** | **0.033 / 0.056 M** | 0.028 / 0.089 M | 246 | 3 | 133 | 109 | 1 | 99.6% | 246 (100%) | 0 (0.0%) | 2 | 0 | 200 | 46 |
| `shell` | — | — | 196 | 8 | 44 | 62 | 82 | 58.2% | 196 (100%) | 0 (0.0%) | 0 | 0 | 96 | 100 |

- **Why `#5278` C1 fails the gate:** On `sqlite3`, `wf_infer_expr_type_cold` is negligible (`0.033 M` self cyc, `246` calls, `81.3%` already fast-pathed). On `raddbg` (`2.931 M` self cyc), **`71.8%` (`6,813 / 9,493`) of calls are NOT `sizeof` at all** — they come from `c_wavefront_lower.c:11590` (struct-initializer brace-elision probing on multi-token initializer expressions like `str8_lit(...)`, `v2f32(...)`, `r2f32p(...)`), and **`95.1%` (`6,480 / 6,813`) have `span >= 8`**! Only `26.6%` of `raddbg` calls have `span <= 7` (`< 60%` gate), and outer `wf_find_rparen_depth` (`10236`) fires only `26` times (`0.27%`). `sizeof(ident)` / `sizeof(*p)` / `sizeof(p->f)` / `sizeof(a[i])` are already handled in the existing fast path (`10249–10314`). -> **NO-GO on `#5278` C1 `sizeof` short-span fast path** (if future work targets `raddbg`'s `2.931 M` cyc, it should fast-path `line 11590` directly for direct call `fn(...)` return-type lookup without full token-span scanning).

### 2. Part C2 — `wf_scan_addr_taken_cold` (`c_wavefront_lower.c:14991,16965`, `summary/partC2_5278_scan_addr.tsv`)

| Corpus | `scan` Self / Incl (`M` cyc) | Total Fns | **Already Skipped by Stock `amp_mask` (`%`)** | `scan` Called | **Remaining Zero Real Unary `&` (`%` of called)** | `nat == 0` (`%`) | No Params & No Decls (`%`) | Total `amp_mask` Bits | Pointee `&p->f`/`&p[i]` Bits | Real Local `&x` Bits |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | **1.644 / 2.238 M** | 2,515 | 1,515 (**60.2%**) | 1,000 | **20 (2.00%)** | 10 (1.00%) | 4 (0.40%) | 26,978 | 19,165 (71.0%) | 7,492 |
| **`sqlite3`** | **0.372 / 0.404 M** | 2,544 | 1,669 (**65.6%**) | 875 | **6 (0.69%)** | 12 (1.37%) | 4 (0.46%) | 3,486 | 1,496 (42.9%) | 1,672 |
| `lnk` | 0.364 / 0.441 M | 1,720 | 1,041 (**60.5%**) | 679 | 32 (4.71%) | 20 (2.95%) | 2 (0.29%) | 4,079 | 1,078 (26.4%) | 2,713 |
| `lua` (33) | 0.272 / 0.213 M | 1,088 | 649 (**59.7%**) | 439 | 26 (5.92%) | 71 (16.17%) | 0 (0.00%) | 2,350 | 682 (29.0%) | 663 |
| `radbin` | 0.233 / 0.233 M | 662 | 466 (**70.4%**) | 196 | 13 (6.63%) | 4 (2.04%) | 1 (0.51%) | 2,463 | 342 (13.9%) | 1,942 |
| `musl` (1336) | 0.186 / 0.100 M | 2,934 | 2,493 (**85.0%**) | 441 | 13 (2.95%) | 20 (4.54%) | 9 (2.04%) | 1,411 | 324 (23.0%) | 961 |
| `shell` | — | 546 | 383 (**70.1%**) | 163 | 3 (1.84%) | 0 (0.00%) | 1 (0.61%) | 830 | 159 (19.2%) | 504 |

- **Why `#5278` C2 fails the gate:** Stock `main` ALREADY builds AVX-512 `tile->amp_mask` in `wf_structure_tile` and skips **`60.2%–85.0%`** of all functions before calling `wf_scan_addr_taken_cold` (`c_wavefront_lower.c:16945–16966`). Among functions that actually call `wf_scan_addr_taken_cold`, only **`0.69%–6.63%`** have zero real unary `&` (**30×–87× below the `60%` fast-skip gate**). Furthermore, `raw/perf_stock/raddbg/annotate_cycles_scan_addr_cold.txt` confirms the `1.644 M` self cycles on `raddbg` are spent processing `26,978` real `amp_mask` bits (`19,165` = `71.0%` are `&p->f`/`&p[i]` pointees — already censused in comment `7811858594` as a register-allocation / generated-code fix paired with `#5302`, not a compile-time fast-skip!). -> **NO-GO on `#5278` C2 fast-skip**.

---

## Directory Layout

- `README.md` — this report.
- `provenance.txt` — base commit, host/kernel/CPU/toolchain provenance, corpus SHA-256 trees, binary SHA-256 hashes, and audit receipts.
- `summary/` — finalized TSV tables for Parts A (`#5276`), B1 (`#5245` Part 1), B2 (`#5245` Part 2), C1/C2 (`#5278`), and stock function profile (`fn_profile_stock.tsv`).
- `raw/census/` — 7-corpus dynamic probe counters (`*.tsv`), statement-entropy simulator outputs (`*.entropy`), `.o` SHA-256 parity logs (`*.parity`), and `.text` byte counts (`*.text_bytes`).
- `raw/b1_hw/` — 4-PMC cold `perf stat` TSVs (`100.00%` running share), `cmov-v2`/`cmov-s2` 7-corpus parity, and `--perf-stages 5` outputs.
- `raw/b1_pair/`, `raw/b1_pair_v2/` — 3-placement (`WF_PAD_BYTES={0,1040,2096}`) paired after-itself `wf_bench` logs and raw sample dumps for `cmov-v1` and `cmov-v2`.
- `raw/perf_stock/`, `raw/perf_cmov/` — `perf stat -j`, `perf report`, `perf annotate` extracts (incl. `wf_lower_function_body_fast`, `wf_eval_expr`, `wf_eval_direct_call_hot`, `wf_infer_expr_type_cold`, `wf_eval_sizeof_size_cold`, `wf_scan_addr_taken_cold`, `wf_expr_binop_io_cold`), zero-skid LBR & IBS Op PC tables, and `THROTTLE=0` logs.
- `patches_and_probes/` — disposable patches (`cmov_5245_p1.patch`, `cmov_5245_v2.patch`, `cmov_5245_s2.patch`), census probe & entropy simulator sources, disassembly extracts (`asm_*.txt`), symbol maps (`nm_wf_*.txt`), and runner/analysis scripts.
- `SHA256SUMS` — SHA-256 manifest of all files in this record.

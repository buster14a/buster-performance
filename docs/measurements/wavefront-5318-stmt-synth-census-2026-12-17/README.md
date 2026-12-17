# Wavefront `#5318` Step 0 — Coverage, Streak & Mispredict Census (`WfStmtPlan`)

- **Issue:** [buster14a/buster#5318](https://github.com/buster14a/buster/issues/5318) (*Wavefront: data-driven branchless AVX-512 statement-template synthesizer (`WfStmtPlan`) breaking the `0.351`/tok Bucket B mispredict wall*)
- **Verdict:** **NO-GO (STOP at Step 0; zero production lowerer edits)**
- **Date (UTC):** `2026-12-17`
- **Host:** `benchpress` — AMD Ryzen 7 9700X 8-Core Processor, Linux `6.18.50-2-lts`, `clang version 23.1.1`
- **Baseline:** `buster14a/buster` `main` @ `972214c887d35df40f95271eb92a003835461487`
- **Hardware IBS/LBR reference:** [`wavefront-5230-5250-lbr-gate-2026-12-17/partB`](../wavefront-5230-5250-lbr-gate-2026-12-17/partB) (`sqlite3`: `366,350` total `FUNC_BODY` mispredicts, `73.57%` Bucket B IBS, `20.41 M` `FUNC_BODY` cycles; `raddbg`: `595,670` total mispredicts, `65.94%` Bucket B IBS, `58.09 M` `FUNC_BODY` cycles; `~26 cyc/misp`).

---

## 1. Decision Gate Summary

| Gate Criterion | Required (GO) | Measured — Family 0 Exact (`FT-PureExpr`) | Measured — `FT-ExprCall` Top-64 (`P-Top`) | Measured — `FT-ExprCall + IF/WHILE <= 16` Top-64 (`P-Top`) | Gate Outcome |
| --- | --- | --- | --- | --- | --- |
| Fast-type-eligible normalized `<= 16`-tok coverage on **`sqlite3.c`** | `>= 35%` body tokens | **`8.44%`** (`7.99%` strict) | **`16.74%`** (`15.99%` univ64; `22.84%` raw incl. decls) | **`22.86%`** | **FAIL** (`2.1x–4.1x` short) |
| Fast-type-eligible normalized `<= 16`-tok coverage on **`raddbg_main.c`** | `>= 35%` body tokens | **`3.06%`** (`2.69%` strict) | **`4.09%`** (`3.93%` univ64; `10.23%` raw; `19.77%` raw *all*) | **`6.03%`** | **FAIL** (`5.8x–11.4x` short) |
| Net mispredict delta on **`sqlite3.c`** (`removed - added_hit`) | `>= 80 K` misp (`>= 2.0 M` cyc / `>= 10%` `FUNC_BODY`) | **`+14.8 K`** HW Bucket B (`+8.8 K` 36-site TAGE; `+6.6 K` 4-gram) -> **`0.39 M` cyc (`1.89%`)** | **`+30.7 K`** HW Bucket B (`+20.6 K` 36-site TAGE; `+15.1 K` 4-gram) -> **`0.80 M` cyc (`3.91%`)** | **`+39.6 K`** HW Bucket B (`+29.5 K` 36-site TAGE; `+20.2 K` 4-gram) -> **`1.03 M` cyc (`5.04%`)** | **FAIL** (`2.0x–5.4x` short) |
| Net mispredict delta on **`raddbg_main.c`** (sanity check) | meaningful Bucket B win | **`+1.7 K`** HW Bucket B -> **`0.04 M` cyc (`0.07%`)** | **`+8.9 K`** HW Bucket B (`+1.0 K` 2-stage) -> **`0.23 M` cyc (`0.40%`)** | **`+17.4 K`** HW Bucket B -> **`0.45 M` cyc (`0.78%`)** | **FAIL** (`< 0.8%` of `FUNC_BODY`) |

**Conclusion:** Both Step 0 gates fail by large margins across every variant (Family 0 exact, Top-64 expression + fast-call templates, permissive global/kw-decl templates, and even Family 0 + Family 1 `if/while <= 16`). Even an **infinite** template table covering 100% of raw straight-line `<= 16`-token statements (including every typedef declaration, by-value struct, global, float, bitfield, and cold call) reaches only **`19.77%`** of interior body tokens on `raddbg_main.c` because `EXPR+RETURN > 16` tokens alone consume **`40.45%`** of `raddbg_main.c` interior tokens (`589,268 / 1,456,631`) and typedef local declarations consume another **`19.11%`** (`278,306 / 1,456,631`). Furthermore, `synthesizer_hit` is overwhelmingly **isolated length-1 bursts** (`78.5%–85.0%` of hit streaks have length 1; `mean_HIT = 1.22–1.32` statements on `sqlite3.c`), creating `12.4 K–18.5 K` brand-new mispredicts on the `synthesizer_hit` guard itself (`20.2 K` under a 2-stage shape + type gate), erasing `38%–45%` of the gross per-token savings.

Per the issue's Step 0 gate, Phase B is **not** entered and `buster` `main` remains untouched.

---

## 2. Methodology & Byte-Identical `.o` Verification

We built an instrumented counter probe (`buster-wf-5318-census`, enabled only under `#ifdef BUSTER_WF_5318_CENSUS`, scripts in [`scripts/`](scripts/)) from a disposable copy of `main` (`972214c8`) and ran both stock `buster-wf-cc` and `buster-wf-5318-census` across all 7 corpora on `benchpress` (each invocation pinned to core 2 under its own `exclusive.sh` lock hold; before/after host activity recorded in [`raw/host_activity.txt`](raw/host_activity.txt)).

For every function body and every statement-loop iteration in `wf_lower_function_body_impl`, the probe records:
1. Exact statement category (`EXPR_STMT`, `RETURN`, `DECL_KW`, `DECL_TDEF`, `VOID_ZERO`, `EMPTY_SEMI`, `IF_HDR`, `WHILE_HDR`, `RBRACE`, `LBRACE`, `LABEL`, `CTRL_OTHER`, `DECL_COLD`), length, `semi_mask` exactness (`100.00%` exact on straight-line `<= 16` across all 7 corpora), stock bypass flags (`return ATOM;`, `x = y;`, `int x = 0;`), and `wf_eval_expr` calls.
2. Exact 16-byte raw token kinds and role-normalized 16-byte token kinds (`IDENT`/`INT` -> `ATOM`, `+ - * & | ^ << >> == != < <= > >=` -> `BINOP`, `+= -= &= |= ^=` -> `OP=`). Already-cheap `((void)(INT));` (`8.90%` of `sqlite3.c` interior tokens) and empty `;` (`0.47%`) are excluded from straight-line template candidates.
3. Exact runtime fast-type rejection bitmask across 19 orthogonal reasons (evaluated on a pre-statement `binds[]` snapshot + read-only `members` cache lookup, zero mutation of compiler state): `LOCAL_DECL`, `TYPEDEF`, `GLOBAL_OR_TLS`, `FLOAT`, `BITFIELD`, `VOLATILE`, `STRUCT_BYVAL`, `ARRAY_NONSCALAR`, `INT64_LIT`, `CALL_COLD`, `HAS_CALL`, `PTR_ARITH`, `WIDEN_NARROW`, `FIELD_UNRES`, `SLOW_OP`, `CAST_OR_SIZEOF`, `STR_LIT`, `SUBSCRIPT`, `DEREF_OR_ADDR`.
4. Full post-PP interior body token stream (reproducing the Claude 4-gram body-token entropy benchmark) and exact 1-byte dynamic branch event stream across all 36 Top-30 `FUNC_BODY` branch sites in `c_wavefront_lower.c`.

### 7-Corpus Verification & Reconciliation (`provenance.txt`)

| Corpus | TUs / `.o`s | Stock vs Probe `.o` Diff | Funcs | Stmts | Interior Body Toks | 36-Site Dynamic Branch Execs | Claude 4-Gram Misses / Tok | Raw SL `<= 16` %Tok (vs `#5295` D3) |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `sqlite3.c` | 1 | **BYTE_IDENTICAL** (`32843ed0...`) | 2,544 | 73,579 | 542,731 | 1,543,498 | **`0.352`** (Claude `0.351`) | `41.74%` (`+8.90%` void0 `+0.47%` `;` = `51.11%` vs `51.06%`) |
| `raddbg_main.c` | 1 | **BYTE_IDENTICAL** (`f722b401...`) | 2,515 | 109,683 | 1,456,631 | 4,228,411 | `0.288` | `19.77%` (vs `19.74%`) |
| `radbin_main.c` | 1 | **BYTE_IDENTICAL** (`91e74305...`) | 662 | 38,500 | 405,818 | 1,300,695 | `0.283` | `23.51%` (vs `23.43%`) |
| `lnk.c` | 1 | **BYTE_IDENTICAL** except 2 B of `__TIME__` (`17:05:49` vs `17:05:50` in `2,434,120 B`) | 1,720 | 49,443 | 554,197 | 1,720,873 | `0.316` | `26.83%` (vs `26.80%`) |
| `shell.c` | 1 | **BYTE_IDENTICAL** (`9129b7b3...`) | 546 | 16,826 | 149,328 | 454,796 | `0.352` | `37.72%` (vs `37.61%`) |
| `Lua 33` | 33 | **BYTE_IDENTICAL** (`8f231c59...`) | 1,088 | 16,463 | 194,944 | 629,829 | `0.342` | `31.25%` (vs `31.59%`) |
| `musl 1,336` | 1,336 | **BYTE_IDENTICAL** (`e78c333f...`) | 2,934 | 32,390 | 296,767 | 948,384 | `0.374` | `37.16%` (vs `36.76%`) |

---

## 3. Role-Normalized `<= 16`-Token Coverage Across All 7 Corpora

All percentages are **interior function-body tokens** (excluding `((void)(INT));` and empty `;`). Tier definitions:
- **RAW SL `<= 16`:** all straight-line `<= 16`-token statements (including declarations).
- **`FT-ExprCall`:** no declarations, allows scalar/pointer non-volatile/non-bitfield/non-float/non-typedef expressions plus fast direct calls (rejects `LOCAL_DECL`, `TYPEDEF`, `GLOBAL_OR_TLS`, `FLOAT`, `BITFIELD`, `VOLATILE`, `STRUCT_BYVAL`, `ARRAY_NONSCALAR`, `INT64_LIT`, `CALL_COLD`, `FIELD_UNRES`, `SLOW_OP`, `CAST_OR_SIZEOF`, `STR_LIT`, `SUBSCRIPT`, `DEREF_OR_ADDR`).
- **`FT-PureExpr`:** `FT-ExprCall` without calls (`HAS_CALL` rejected).
- **`Family0-Exact`:** exact #5318 Family 0 shapes (`lval = atom [binop atom];`, `lval op= atom;`, `p->f = atom;`, `x = p->f;`, `x++;`, `return atom;`) under `FT-PureExpr` / `FT-Strict` (also rejecting `WIDEN_NARROW` & `PTR_ARITH`).
- **`FT-ExprCall + IF/WHILE <= 16`:** adds Family 1 (`if`/`while` condition headers `<= 16` tokens) with fast-type filtering.
- **`FT-Permissive`:** relaxes `LOCAL_DECL` (keyword decls), `GLOBAL_OR_TLS`, `PTR_ARITH`, `WIDEN_NARROW`, and `STR_LIT`.
- **`Univ64`:** single universal 64-shape table chosen from pooled tokens across all 7 corpora (reflecting a fixed compiled-in `WfStmtPlan` table rather than per-corpus oracle top-64).

| Corpus | RAW SL `<= 16` All (incl. decl) | RAW SL `<= 16` Top-16 / 32 / 64 | `FT-ExprCall` Top-16 / 32 / 64 / All (`Univ64`) | `FT-PureExpr` Top-64 | `Family0-Exact` (Pure / Strict) | `FT-ExprCall + IF <= 16` Top-64 | `FT-Permissive` Top-64 | `EXPR+RET > 16` %Tok |
| --- | ---: | --- | --- | ---: | --- | ---: | ---: | ---: |
| **`sqlite3.c`** | `41.74%` | `14.44% / 18.92% / 22.84%` | **`12.09% / 14.69% / 16.74%`** / `20.95%` (`15.99%`) | `10.32%` | **`8.44% / 7.99%`** | `22.86%` | `19.05%` | `12.75%` |
| **`raddbg_main.c`** | **`19.77%`** | `6.35% / 8.18% / 10.23%` | **`3.31% / 3.79% / 4.09%`** / `4.64%` (`3.93%`) | `3.63%` | **`3.06% / 2.69%`** | `6.03%` | `4.80%` | **`40.45%`** |
| `radbin_main.c` | `23.51%` | `7.79% / 10.51% / 13.33%` | `4.77% / 5.30% / 5.77%` / `6.25%` (`5.35%`) | `5.15%` | `4.08% / 3.03%` | `8.40%` | `6.19%` | `36.46%` |
| `lnk.c` | `26.83%` | `7.88% / 10.30% / 13.08%` | `4.78% / 5.35% / 5.89%` / `6.79%` (`5.51%`) | `5.30%` | `4.15% / 3.31%` | `8.62%` | `6.22%` | `33.75%` |
| `shell.c` | `37.72%` | `11.85% / 16.00% / 20.50%` | `9.08% / 10.39% / 11.49%` / `13.08%` (`10.71%`) | `6.81%` | `5.27% / 4.95%` | `16.86%` | `16.35%` | `28.45%` |
| `Lua 33` | `31.25%` | `12.15% / 15.80% / 19.52%` | `6.69% / 8.06% / 9.23%` / `10.84%` (`7.97%`) | `4.94%` | `2.96% / 2.70%` | `10.37%` | `11.51%` | `26.93%` |
| `musl 1,336` | `37.16%` | `10.20% / 13.66% / 16.89%` | `6.40% / 7.73% / 8.80%` / `10.24%` (`7.98%`) | `7.48%` | `5.87% / 5.40%` | `13.40%` | `11.26%` | `20.26%` |

### Why Coverage Collapses (Three Independent Ceilings)

1. **Length ceiling (`> 16` tokens) + declarations:** On the RAD corpora (`raddbg`, `radbin`, `lnk`), `EXPR+RETURN > 16` tokens alone are **`33.75%–40.45%`** of all body tokens, and typedef local declarations (`DECL_TDEF`) are **`19.11%–24.99%`**. Even before any shape cap or type filtering, `raddbg` has only `11.96%` of body tokens in straight-line `<= 16`-token `EXPR+RETURN` statements (`19.77%` including declarations).
2. **Heavy shape tail:** Even with role normalization (`ATOM`, `BINOP`, `OP=`), the Top-64 raw shapes capture barely half of straight-line `<= 16`-token tokens (`22.84% / 41.74%` on `sqlite3`; `10.23% / 19.77%` on `raddbg`).
3. **Runtime fast-type attrition (non-exclusive % of interior body tokens on straight-line `<= 16`):**
   - `sqlite3.c`: `HAS_CALL` (`16.50%`), `LOCAL_DECL` (`8.37%`), `TYPEDEF` (`6.16%`), `SUBSCRIPT` (`5.59%`), `DEREF_OR_ADDR` (`5.15%`), `ARRAY_NONSCALAR` (`2.38%`), `FIELD_UNRES` (`2.06%`), `STRUCT_BYVAL` (`2.00%`), `CAST_OR_SIZEOF` (`2.00%`), `GLOBAL_OR_TLS` (`1.54%`), `CALL_COLD` (`1.51%`).
   - `raddbg_main.c`: `TYPEDEF` (`8.06%`), `LOCAL_DECL` (`7.81%`), `HAS_CALL` (`7.80%`), **`STRUCT_BYVAL` (`6.95%` — 10,959 stmts!)**, **`CALL_COLD` (`5.12%` — 7,189 stmts!)**, `DEREF_OR_ADDR` (`2.94%`), `GLOBAL_OR_TLS` (`2.52%`), `SUBSCRIPT` (`2.12%`).
   - `musl 1,336`: `HAS_CALL` (`10.87%`), **`FLOAT` (`7.35%`)**, `DEREF_OR_ADDR` (`6.84%`), `LOCAL_DECL` (`6.75%`), `CALL_COLD` (`5.95%`), `GLOBAL_OR_TLS` (`5.43%`), `SUBSCRIPT` (`5.01%`), `ARRAY_NONSCALAR` (`4.89%`).
4. **Stock `main` already bypasses the two easiest Family 0 shapes:** `return ATOM;` (`99.7%` bypassed on `sqlite3`, `99.8%` on `raddbg`) and `ATOM = ATOM;` (`94.5%` bypassed on `sqlite3`, `71.7%` on `raddbg`) already skip `wf_eval_expr` in stock `c_wavefront_lower.c`!
5. **1-byte `vpshufb` unary/binary collision hazard:** Normalizing `-`, `+`, `*`, `&` to `BINOP` collides unary operators with binary operators: **`100%`** of `return BINOP ATOM ;` (musl Rank #5, `0.38%`) and `ATOM = BINOP ATOM ;` (musl Rank #17, `0.12%`), and `100%` of `ATOM ( ATOM , BINOP ( ATOM ) BINOP ATOM ) ;` (Lua Rank #9, `0.25%`), are unary (`return -1;`, `x = -y;`). A table keyed only on `vpshufb`-normalized kinds would either reject them or miscompile them unless `-`/`+`/`*`/`&` stay distinct from pure binary operators.

---

## 4. Predictability, Streak Lengths & Net Mispredict Delta

For each configuration we evaluate `synthesizer_hit` as an online boolean stream across:
- **4-table TAGE-lite** (base 4K bimodal + 4 tagged geometric-history tables: 4, 12, 32, 80 bits), **12-bit gshare**, and **4-gram statement-category context predictor** (`Ctx4_A`),
- **2-stage guard (`shape_hit` + `type_ok | shape_hit`)**,
- **36-site dynamic branch trace TAGE-lite simulation** (both isolated `SimNet = SimRem - TAGE_A` and integrated **shared-GHR** `sharedGHR_net` with `synthesizer_hit` placed at the exact causal point in the branch stream),
- **Claude 4-gram body-token entropy model** (with matched template tokens masked out), and
- **Hardware IBS/LBR Bucket B calibration** against `top30_annotated_{sqlite3,raddbg}.tsv` at `26 cyc/misp` (`top30_rem` scaled per-PC by exact `SimRem/SimStk` plus non-Top-30 Bucket B scaled by `overall_rem_ratio`, minus `TAGE_A`).

Two placements are modeled:
- **`P-Top`:** synthesizer runs at the top of the statement loop (before `k == IDENT`, `k == '}'`, `if/while`, `return`).
- **`P-Idnt`:** synthesizer replaces the existing `BR_STMT_MICRO` check (`c_wavefront_lower.c:13618`), running only on non-label, non-typedef `IDENT`-starting statements.

### `sqlite3.c` (`FUNC_BODY` = `20.41 M` cyc, `366.4 K` total misp, `73.57%` Bucket B; stock 36-site TAGE = `262,877` misp; stock 4-gram = `190,846` misses)

| Config | `%IntTok` | `Hit%` | `mean_HIT` (`H=1` share) | `Added TAGE` (`2-stage`) | `SimRem` -> `SimNet` (`sharedGHR`) | `4-gram Net` | **HW Bucket B Rem -> Net** | **HW Bucket B Cyc Saved (`% FUNC_BODY`)** |
| --- | ---: | ---: | --- | ---: | --- | ---: | --- | ---: |
| `F0-Exact(Pure)` `P-Top` | `8.44%` | `13.6%` | `1.22` (`85.0%` len-1) | `12,359` (`13,286`) | `21,133` -> `+8,774` (`+14,971`) | `+6,645` | `27.2 K` -> **`+14.8 K`** | **`0.39 M` (`1.89%`)** |
| `F0-Exact(Strict)` `P-Top` | `7.99%` | `12.8%` | `1.21` (`85.8%` len-1) | `11,773` | `18,439` -> `+6,666` | — | `25.4 K` -> **`+13.6 K`** | **`0.35 M` (`1.73%`)** |
| `FT-ExprCall T16` `P-Top` | `12.09%` | `15.8%` | `1.25` (`81.9%` len-1) | `14,321` | `25,211` -> `+10,890` | — | `34.0 K` -> **`+19.6 K`** | **`0.51 M` (`2.50%`)** |
| `FT-ExprCall T32` `P-Top` | `14.69%` | `19.3%` | `1.30` (`79.5%` len-1) | `17,095` | `33,875` -> `+16,780` | — | `43.3 K` -> **`+26.2 K`** | **`0.68 M` (`3.34%`)** |
| **`FT-ExprCall T64` `P-Top`** | **`16.74%`** | `21.0%` | **`1.32` (`78.5%` len-1)** | **`18,541`** (`20,179`) | `39,129` -> **`+20,588`** (`+27,803`) | `+15,107` | `49.2 K` -> **`+30.7 K`** | **`0.80 M` (`3.91%`)** |
| `FT-ExprCall T64` `P-Idnt` | `14.72%` | `54.1%` | `2.32` (`48.0%` len-1) | `9,700` (`10,303`) | `28,049` -> `+18,349` (`+20,260`) | `+18,107` | `34.1 K` -> **`+24.4 K`** | **`0.63 M` (`3.10%`)** |
| `FT-WithKWDecl T64` `P-Top` | `18.33%` | `24.4%` | `1.34` (`77.6%` len-1) | `21,388` | `41,397` -> `+20,009` | — | `51.3 K` -> **`+29.9 K`** | **`0.78 M` (`3.81%`)** |
| `FT-Permissive T64` `P-Top` | `19.05%` | `25.2%` | `1.36` (`76.4%` len-1) | `21,938` (`23,247`) | `43,960` -> `+22,022` (`+27,713`) | `+16,403` | `53.4 K` -> **`+31.5 K`** | **`0.82 M` (`4.01%`)** |
| **`FT-ExprCall+IF64` `P-Top`** | **`22.86%`** | `28.5%` | `1.53` (`67.3%` len-1) | `24,725` (`26,353`) | `54,261` -> `+29,536` (`+33,902`) | `+20,237` | `64.3 K` -> **`+39.6 K`** | **`1.03 M` (`5.04%`)** |
| **`#5245-P3 (4-shp)` `P-Idnt`** | **`4.46%`** | `21.0%` | `1.53` (`68.9%` len-1) | `5,636` (`6,098`) | `6,350` -> **`+714`** (`+2,363`) | `+3,354` | `10.5 K` -> **`+4.9 K`** | **`0.13 M` (`0.62%`)** |

### `raddbg_main.c` (`FUNC_BODY` = `58.09 M` cyc, `595.7 K` total misp, `65.94%` Bucket B; stock 36-site TAGE = `369,665` misp; stock 4-gram = `420,139` misses)

| Config | `%IntTok` | `Hit%` | `mean_HIT` (`H=1` share) | `Added TAGE` (`2-stage`) | `SimRem` -> `SimNet` (`sharedGHR`) | `4-gram Net` | **HW Bucket B Rem -> Net** | **HW Bucket B Cyc Saved (`% FUNC_BODY`)** |
| --- | ---: | ---: | --- | ---: | --- | ---: | --- | ---: |
| `F0-Exact(Pure)` `P-Top` | `3.06%` | `8.6%` | `1.24` (`84.7%` len-1) | `9,516` (`14,152`) | `11,221` -> `+1,705` (`+8,385`) | `+4,923` | `11.2 K` -> **`+1.7 K`** | **`0.04 M` (`0.07%`)** |
| **`FT-ExprCall T64` `P-Top`** | **`4.09%`** | `10.5%` | **`1.26` (`84.0%` len-1)** | **`11,607`** (`19,517`) | `20,060` -> **`+8,453`** (`+12,749`) | `+8,885` | `20.5 K` -> **`+8.9 K`** (`+1.0 K` 2-stage) | **`0.23 M` (`0.40%`)** |
| `FT-ExprCall T64` `P-Idnt` | `3.74%` | `34.9%` | `2.40` (`59.2%` len-1) | `7,828` (`12,096`) | `12,106` -> `+4,278` (`+8,307`) | `+10,589` | `13.0 K` -> **`+5.2 K`** | **`0.14 M` (`0.23%`)** |
| `FT-Permissive T64` `P-Top` | `4.80%` | `11.6%` | `1.27` (`82.7%` len-1) | `12,597` (`20,219`) | `21,772` -> `+9,175` (`+15,629`) | `+12,520` | `22.4 K` -> **`+9.8 K`** | **`0.25 M` (`0.44%`)** |
| `FT-ExprCall+IF64` `P-Top` | `6.03%` | `14.5%` | `1.27` (`82.3%` len-1) | `16,148` (`24,240`) | `31,791` -> `+15,643` (`+19,336`) | `+16,339` | `33.6 K` -> **`+17.4 K`** | **`0.45 M` (`0.78%`)** |
| **`#5245-P3 (4-shp)` `P-Idnt`** | **`1.86%`** | `21.2%` | `2.33` (`65.4%` len-1) | `4,964` (`6,650`) | `1,881` -> **`-3,083`** (`+2,695`) | `+3,542` | `1.0 K` -> **`-4.0 K`** | **`-0.10 M` (`-0.18%` WORSE)** |

Note the extra 2-stage penalty on `raddbg_main.c`: because `raddbg` has heavy `STRUCT_BYVAL` and `CALL_COLD` traffic inside short syntactic shapes (e.g. `ATOM ( ATOM ) ;` passes fast-type checks only `34.0%` of the time; `ATOM -> ATOM = ATOM ;` passes `68.5%`), the overall `type_ok | shape_hit` pass rate drops to **`72.9%`**, inflating 2-stage guard mispredicts from `11,607` to **`19,517`** and wiping out almost the entire `20.5 K` gross HW Bucket B saving (`+1.0 K` net).

---

## 5. Per-PC IBS/LBR Hardware Cross-Reference (`FT-ExprCall` Top-64, `P-Top`)

Cross-referencing matched statement tokens against [`top30_annotated_sqlite3.tsv`](../wavefront-5230-5250-lbr-gate-2026-12-17/partB/top30_annotated_sqlite3.tsv) and [`top30_annotated_raddbg.tsv`](../wavefront-5230-5250-lbr-gate-2026-12-17/partB/top30_annotated_raddbg.tsv) shows why peeling `<= 16`-token statements leaves the core Bucket B hot spots almost intact:

| Branch Site (`c_wavefront_lower.c`) | `sqlite3` HW Misp (`IBS%`/`LBR%`) | `sqlite3` Exec Removed | `sqlite3` HW Misp Removed | `raddbg` HW Misp (`IBS%`/`LBR%`) | `raddbg` Exec Removed | `raddbg` HW Misp Removed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `STMT_IDENT:13603` | `25.4 K` (`7.70`/`6.15`) | `21.0%` | `10.4 K` | `23.4 K` (`3.62`/`4.22`) | `10.3%` | `2.4 K` |
| `STMT_MICRO:13618` | `6.2 K` (`2.14`/`1.22`) | `100.0%` | `6.2 K` | — | — | — |
| `STMT_RBRACE:13667` | `8.4 K` (`2.38`/`2.20`) | `7.3%` | `-0.4 K` | `8.3 K` (`1.21`/`1.59`) | `2.4%` | `-0.3 K` |
| `STMT_IFWHILE:13716` | `8.9 K` (`2.54`/`2.31`) | `10.0%` | `0.1 K` | `5.9 K` (`1.21`/`0.76`) | `3.6%` | `0.1 K` |
| `STMT_RETURN:13767` | `5.0 K` (`1.35`/`1.37`) | `19.3%` | `4.0 K` | — | — | — |
| `EXPR_IDENT:7618` | `15.8 K` (`4.13`/`4.50`) | `16.3%` | **`0.6 K`** | `22.3 K` (`3.86`/`3.64`) | `3.9%` | **`0.8 K`** |
| `EXPR_LPAREN_CALL:7623` | `10.9 K` (`2.86`/`3.09`) | `22.4%` | `3.8 K` | `14.3 K` (`1.93`/`2.87`) | `7.4%` | `0.5 K` |
| `EXPR_ATOM_POST:7646` | `11.6 K` (`3.49`/`2.83`) | `18.8%` | `2.0 K` | `14.7 K` (`2.42`/`2.51`) | `8.5%` | `0.9 K` |
| `EXPR_INT:7649` | `5.5 K` (`1.75`/`1.25`) | `6.6%` | `0.2 K` | `9.7 K` (`2.17`/`1.10`) | `1.2%` | `0.6 K` |
| `EXPR_STOP:7758` | `9.3 K` (`2.70`/`2.36`) | `19.3%` | `0.3 K` | `12.2 K` (`2.42`/`1.66`) | `5.4%` | `0.2 K` |
| `EXPR_REDUCE_LP:7781` | `7.1 K` (`1.19`/`2.70`) | `16.5%` | `1.3 K` | `13.5 K` (`2.17`/`2.36`) | `6.2%` | `1.4 K` |
| `CALL_LEAF_SEP:5598` | `7.5 K` (`1.43`/`2.67`) | `36.6%` | `1.5 K` | `5.2 K` (`1.21`/`0.54`) | `6.0%` | `0.7 K` |
| **`CALL_ARG_IDENT:5602`** | **`4.5 K` (`1.03`/`1.45`)** | `46.6%` | `2.0 K` | — | — | — |
| `CALL_ARG_RPAREN:5622` | `5.2 K` (`1.27`/`1.55`) | `47.0%` | `2.8 K` | — | — | — |

The remaining `78%–94%` of `wf_eval_expr` executions — coming from `if`/`while` conditions, `> 16`-token expressions, typedef declarations, array subscripts, pointer dereferences, and struct-by-value statements — keep the exact same irreducible entropy on `EXPR_IDENT`, `EXPR_ATOM_POST`, `EXPR_STOP`, and `EXPR_REDUCE_LP`.

---

## 6. What Carries Over to `#5245`

1. **KEEP `#5245` Part 1 (branchless `cmov` `IDENT`/`INT` atom fetch in `wf_eval_expr` at `c_wavefront_lower.c:7618`):**
   - Unlike a statement synthesizer, a branchless `cmov` adds **zero** new branches and applies to **100%** of `wf_eval_expr` atoms (including `> 16`-token expressions, `if`/`while` conditions, and typedef declaration initializers).
   - Directly targets `EXPR_IDENT:7618` + `EXPR_INT:7649`: **`21.3 K` HW misp (`0.55 M` cyc)** on `sqlite3.c` and **`32.1 K` HW misp (`0.83 M` cyc)** on `raddbg_main.c`.
2. **NEW CARRY-OVER FOR `#5245` Part 1 — extend the same branchless `IDENT`/`INT` `cmov` to `wf_eval_direct_call_hot` (`c_wavefront_lower.c:5602`, `CALL_ARG_IDENT`):**
   - Our per-PC IBS/LBR cross-reference flagged `CALL_ARG_IDENT:5602` (`1.03%` IBS / `1.45%` LBR = **`~4.5 K` HW misp** on `sqlite3.c`, `20,303` dynamic execs).
   - It is the exact same `if (ak == WF_TOK_IDENT)` vs `else if (ak == WF_TOK_INT)` leaf-atom branch inside direct-call argument parsing (`c_wavefront_lower.c:5602–5615`). Converting it to branchless `cmov` adds zero new branches and negligible `.text.wf_hot_be` bytes.
3. **KEEP `#5245` Part 2 (`IMM op IMM` inline fold):** Orthogonal cold-escape elimination, unaffected by this census.
4. **DROP / DEMOTE `#5245` Part 3 (expanding `c_wavefront_lower.c:13618` into a 4-shape micro-statement synthesizer: `ATOM = ATOM;`, `ATOM OP= ATOM;`, `p->f = ATOM;`, `ATOM = p->f;`):**
   - Our `#5245-P3(4-shp) P-Idnt` census row measured only **`4.46%`** of tokens on `sqlite3.c` (`+714` 36-site TAGE net; **`+4.9 K` HW Bucket B = `0.13 M` cyc = `0.62%` of `FUNC_BODY`**), **`-3,083` TAGE net / `-4.0 K` HW net (`-0.10 M` cyc WORSE)** on `raddbg_main.c`, and **`-233` TAGE net (WORSE)** on `radbin_main.c`.
   - With `.text.wf_hot_be` already at the `32 KiB` L1I ceiling on `sqlite3.c`, adding multi-shape statement-synthesis code at line `13618` has negative expected ROI on RAD corpora and `< 0.65%` ceiling on `sqlite3.c`.

---

## 7. Files & Reproduction

- [`provenance.txt`](provenance.txt) — host, kernel, compiler, stock commit `972214c8`, binary & script SHA-256 hashes, and 7-corpus byte-identical `.o` verification.
- [`raw/analysis_full.txt`](raw/analysis_full.txt) — full per-corpus category breakdowns, 19-reason rejection tables, 11-tier Top-16/32/64/All/Univ64 coverage tables, Top-24 normalized shapes, online predictors, streak histograms, and per-PC IBS/LBR cross-references for all 7 corpora.
- [`raw/host_activity.txt`](raw/host_activity.txt) — before/after `/proc/loadavg` and `ps` snapshots for every census run on `benchpress`.
- [`scripts/c_wavefront_5318_census.h`](scripts/c_wavefront_5318_census.h) — `#ifdef BUSTER_WF_5318_CENSUS` probe header.
- [`scripts/apply_probe.py`](scripts/apply_probe.py) — deterministic injector onto a disposable copy of `buster` (`972214c8`).
- [`scripts/wf_5318_analyze.c`](scripts/wf_5318_analyze.c) — standalone C analyzer (built with `clang -O3 -march=znver5 -Wall -Wextra -Werror ... -lm`).
- [`scripts/run_one_5318.sh`](scripts/run_one_5318.sh) — per-corpus stock vs probe runner with individual `exclusive.sh` lock holds and byte-identical `.o` verifier.
- [`SHA256SUMS`](SHA256SUMS) — checksums for all files in this record.

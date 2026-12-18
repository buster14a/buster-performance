# Wavefront #5484 Census V4-B — Streaming Token-Free `LEX->PARSE`, Multi-Token SIMD Idiom Coverage, & Bucket-B Shannon-Entropy Ceiling

- **Issue:** [buster14a/buster#5484](https://github.com/buster14a/buster/issues/5484) (Part of [#4961](https://github.com/buster14a/buster/issues/4961)) — Measurement-only pre-build census **V4-B** (**ZERO** production edits to `buster14a/buster`).
- **Base commit:** `buster14a/buster` `origin/main` `7f1761797f1a376b64c110ab54564ecd5de44624` (exported cleanly via `git archive` into disposable workdir `~/buster-fast-bench/census-5484-v4b-stream-entropy/`).
- **Host & Discipline:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `cpu2` pinned, `cpu10/online=0`, `performance` governor, Clang `23.1.4`, `perf 7.2.9-1`), per-command `exclusive.sh`, `<= 4` PMCs/pass at **`100.00%` running share** across all `56/56` `perf stat -j` events, **`14/14` zero-skid IBS Op & LBR captures with `PERF_RECORD_THROTTLE == 0`**, and **`1,374/1,374` (`exact=1374, time_only=0`) bit-identical `.o` SHA-256 parity** vs stock across all 7 corpora (`sqlite3`, `shell`, `raddbg`, `radbin`, `lnk`, `Lua 33`, `musl 1,336`).

## Executive Verdict: **DECISIVE NO-GO**

**Both clauses of the V4-B GO Gate (`>= 60%` `FUNC_BODY` token coverage AND `>= 35%` Bucket-B mispredict elimination: `>= 120 K` on `sqlite3.c`, `>= 180 K` on `raddbg`) decisively FAIL across the 7 corpora**, and Part 2 + Part 3 mathematically prove why `v3.5` (`~2.6–3.4 GB/s` single-core) sits near the physical `0C` ceiling for uncached single-pass C compilation:

1. **Part 1 (Multi-Token 64-Token SIMD Idiom Coverage & IBS/LBR Weighting) — FAILS `>= 60%` and `>= 35%`:**
   - Expanding far beyond `#5318`'s tiny 4–6-token `x = y;` micro-statements into **41 parameterized multi-token SIMD statement shapes** (assignments to `local`, `p->f`, `p->a->b`, `a[i]`, `a[i].f`, `*p`, `++`/`--` with `=`, `+=`, `-=`, `|=`, `&=`, casts, 1–2 binary ops, and calls; `if` braced/return/goto/break/continue/unbraced/call-or-assign; `for` canonical/general; `while`; `return`; `switch`/`case`/`break`/`continue`/`goto`; direct calls `f(a, b, ...)`; local decl+init `T x = expr;`), **6 of 7 corpora STILL FAIL `>= 60%` token coverage even purely syntactically (ignoring C types/ABI!)**: `raddbg = 31.01%`, `lua = 33.28%`, `musl = 44.51%`, `lnk = 44.70%`, `radbin = 45.07%`, `shell = 52.99%`; only `sqlite3` barely reaches `61.07%` at `All-41` (`59.97%` at `Top-32`).
   - Under **Fast-Type eligibility** (scalar/pointer types only — rejecting float, volatile, struct-by-value like `raddbg`'s `String8`/`Temp`/`Rng2F32`, non-scalar arrays, cold calls, and `>64`-token statements), **7 of 7 corpora FAIL `>= 60%`**: `sqlite3 = 47.85%`, `shell = 39.13%`, `musl = 29.93%`, `lua = 23.90%`, `radbin = 23.34%`, `lnk = 19.95%`, **`raddbg = 13.86%`**.
   - **Root-cause audit of `5_Complex_Fallback` (`< 3%` uncategorized on `sqlite3` & `raddbg`):** On `raddbg` (`66.73%` fallback), **`30.59%` of ALL `FUNC_BODY` tokens live in statements `> 64` tokens long** (`2,017` statements, avg `219` tokens — they do not even fit inside a 64-token ZMM window!) and another **`21.41%`** contain nested calls or calls inside expressions/control headers (`f(g(x), h(y))`). On `lua` (`64.45%` fallback), `18.91%` are `> 64` tokens, `17.49%` have casts inside args/expressions, and `12.10%` have nested/expression calls.
   - **Hardware-calibrated Bucket-B mispredict ceiling (even under an impossible zero-interior-branch oracle):** Subtracting ONLY the 1-stage ITTAGE jump-table dispatch across the Top-K shapes + fallback (assuming **0** interior branches inside all 41 handlers for op kind, operand width, signedness, storage class, and ABI!), **Fast-Type All-41** nets at most **`+112.5 K (+30.9%)`** on `sqlite3` (fails both `>= 35%` and `>= 120 K`) and **`+62.8 K (+10.7%)`** on `raddbg` (fails by ~3x); **7 of 7 corpora fail `>= 35%`**! Even under the **impossible Syntactic All-41 zero-interior-branch oracle**, `raddbg` nets only **`+187.3 K (+32.0%)`** (`< 35%`) and `lua` nets `+33.8%` (`< 35%`).
2. **Part 2 (Empirical Shannon Entropy & Bucket-B Conservation Law) — Proves Bulk SIMD Cannot Annihilate Bucket-B Entropy:**
   - Raw `FUNC_BODY` token-kind entropy is `H1 = 2.49–2.86`, `H2 = 1.81–2.15`, `H4 = 1.08–1.35 bits/tok` (`sqlite3`: `2.494 / 1.858 / 1.352`; `raddbg`: `2.528 / 1.814 / 1.081`).
   - Conditioning on a branchless 64-token AVX-512 11-bit structural descriptor `D = {stmt_class, rhs_op_class, has_call, has_member, has_index, has_cast}` captures `41.5%–53.6%` of `H1` (`52.8%–64.8%` of `H2`), dropping conditional interior syntax entropy to `H1(X|D) = 1.17–1.51 bits/tok` (`9.24 bits/stmt` `sqlite3`, `19.07 bits/stmt` `raddbg`) and `H2(X|D) = 0.64–0.91 bits/tok` (`5.43 bits/stmt` `sqlite3`, `10.75 bits/stmt` `raddbg`).
   - **Shannon Conservation Law (`H(X) = H(D) + H(X|D)`):** The AVX-512 pre-classifier **does not destroy `H(D)`** — it concentrates **`H0(D) = 4.93–5.75 bits/stmt` (`H1(D) = 3.20–4.19 bits/stmt`; `sqlite3 4.10`, `raddbg 3.77`)** directly into the statement dispatch site! By **Fano's inequality**, even a 1st-order optimal predictor faces a dispatch error floor of `36.9%` (`sqlite3` on `D`, `47.2%` on 49-way shape `S`) / `33.4%` (`raddbg` on `D`, `41.0%` on `S`), and Zen-5-style ITTAGE suffers **`73.2%` (`53.9 K` misp) on `sqlite3`** and **`49.6%` (`53.8 K` misp) on `raddbg`**. Worse, **`31.5%` (`sqlite3`, `114.9 K` bmiss) to `44.2%` (`raddbg`, `258.7 K` bmiss)** of hardware `FUNC_BODY` branch misses stem from **semantic/type/ABI/register/spill entropy** completely invisible to token-kind SIMD masks.
3. **Part 3 (Zero-`WfTile` Streaming Window & `amp_mask` Pre-Scan Feasibility) — Unfeasible Without Destroying Register Locals & Zero 9700X Upside:**
   - Individual statements are short (`97.3%` `sqlite3` / `83.0%` `raddbg` compact `<= 64 B`; `90.6%` / `75.4%` raw source `<= 64 B`), and **`59.7%–85.0%` of functions have `amp_mask == 0`** (`sqlite3` `65.6%`, `raddbg` `60.0%`, `musl` `85.0%`).
   - **Three independent blockers kill a small L1 rolling-ring replacement for `WfTile`:**
     1. **`decl_to_amp` forward lookahead:** The `12.3%` (`sqlite3`) / `13.6%` (`raddbg`) of functions with a **true `&local` (scalar/pointer)** contain **`40.95%` (`sqlite3`) / `61.38%` (`raddbg`) / `52.36%` (`lnk`)** of ALL `FUNC_BODY` tokens! Their declaration-to-`&local` lookahead exceeds `256 B` on **`48.0%` (`sqlite3`) / `43.1%` (`raddbg`)** of occurrences and exceeds `1 KiB` on **`18.7%` (`max 11,541 B = 11.3 KiB`) / `19.8%` (`max 125,238 B = 122.3 KiB`)**! Determining register vs stack residency at declaration time requires the whole function body (`57.2%` `sqlite3` / `87.4%` `raddbg` of tokens live in functions `> 1 KiB`, `max 66.7 KiB / 548.9 KiB`).
     2. **`for`-step retention & `>1 KiB` statements:** `6.17%` (`sqlite3`, `max 65 KiB`) to `20.84%` (`raddbg`, `max 496 KiB`) of `for` loops span `> 1 KiB` before the deferred step expression emits; on `raddbg`, `18.38%` of `FUNC_BODY` tokens sit in single statements `> 1 KiB`.
     3. **Zero 9700X cycle upside (`#5319` confirmed):** On `7f176179`, `STRUCT` (building `WfTile` structural masks including `amp_mask`) costs only **`0.303 M` cyc (`0.70%`)** on `sqlite3` and **`1.989 M` cyc (`1.33%`)** on `raddbg`, and `FUNC_BODY` is **17.3x (`sqlite3`) / 5.6x (`raddbg`) frontend-bound (`FE_NOOP`) over backend/cache-bound (`BE_STAL`)** (`L1D_MS = 167.6 K` on `sqlite3`), confirming `#5319`'s finding that shrinking `WfTile` hurts Zen 5 Op-Cache for `< 1%` ceiling.

## 1. 9700X Stock Baselines, Verification & `1,374/1,374` Exact Parity

All measurements ran on `benchpress` (Ryzen 7 9700X, `cpu2` pinned, `cpu10/online=0`, `performance` governor) under per-command `exclusive.sh`.

### 1.1 Cold 4-PMC Stock Baseline (`100.00%` Running Share) & Exact `.o` SHA-256 Parity (`1,374/1,374`)

| Corpus | Objs | Cold Cyc (M) | Cold Ins (M) | Cold IPC | Cold Bmiss (K) | `perf` Running | Probe Parity (`exact / time_only`) | IBS & LBR `THROTTLE` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| `sqlite3` | 1 | 43.36 | 98.23 | 2.27 | 638.2 | 100.00% | `BYTE_IDENTICAL` (`1/1`, `time_only=0`) | `0 / 0` |
| `raddbg` | 1 | 157.97 | 482.65 | 3.06 | 1221.4 | 100.00% | `BYTE_IDENTICAL` (`1/1`, `time_only=0`) | `0 / 0` |
| `radbin` | 1 | 42.01 | 120.14 | 2.86 | 427.4 | 100.00% | `BYTE_IDENTICAL` (`1/1`, `time_only=0`) | `0 / 0` |
| `lnk` | 1 | 55.80 | 148.74 | 2.67 | 618.6 | 100.00% | `BYTE_IDENTICAL` (`1/1`, `time_only=0`) | `0 / 0` |
| `shell` | 1 | 15.36 | 35.59 | 2.32 | 210.2 | 100.00% | `BYTE_IDENTICAL` (`1/1`, `time_only=0`) | `0 / 0` |
| `lua` | 33 | 39.54 | 94.44 | 2.39 | 517.9 | 100.00% | `BYTE_IDENTICAL` (`33/33`, `time_only=0`) | `0 / 0` |
| `musl` | 1,336 | 112.23 | 301.32 | 2.68 | 1046.0 | 100.00% | `BYTE_IDENTICAL` (`1336/1336`, `time_only=0`) | `0 / 0` |
| **Total** | **1,374** | — | — | — | — | **56/56 @ 100.00%** | **`1,374/1,374` exact SHA-256** | **14/14 @ `THROTTLE=0`** |

### 1.2 Single-TU `--perf-stages` Hardware Breakdown (`origin/main` @ `7f176179`, 5 warm reps, `min_running=100.00%`)

| Corpus | Uninstr (ms) | Total Cyc (M) | `STRUCT` Cyc (M / %) | `FUNC_BODY` Cyc (M / %) | `FUNC_BODY` Bmiss (K / %) | `FB FE_NOOP` (M) | `FB BE_STAL` (M) | `FB L1D_MS` (K) | `FB OC_MISS` (M) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 8.113 | 43.00 | 0.303 (0.70%) | 20.50 (47.7%) | 364.18 (57.5%) | 93.24 | 5.40 | 167.6 | 3.15 |
| `raddbg` | 28.651 | 149.76 | 1.989 (1.33%) | 55.44 (37.0%) | 585.70 (46.4%) | 222.50 | 39.89 | 788.9 | 10.79 |
| `radbin` | 8.144 | 42.34 | 0.424 (1.00%) | 12.14 (28.7%) | 143.48 (31.3%) | 51.43 | 5.75 | 196.4 | 2.45 |
| `lnk` | 10.308 | 54.44 | 0.498 (0.91%) | 21.60 (39.7%) | 286.60 (44.9%) | 98.97 | 7.78 | 292.6 | 4.82 |
| `shell` | 2.818 | 14.87 | 0.087 (0.59%) | 5.96 (40.1%) | 91.34 (45.1%) | 26.34 | 2.08 | 56.9 | 1.09 |

*(Note: On `raddbg`, `wf_init_flat_struct_array_avx512` and `wf_init_flat_2d_struct_array_cold` live in `c_wavefront_lower.c` but execute inside `FILE_SCOPE` global array initializers; `v4b_synthesize_report.py` excludes them from `FUNC_BODY` IBS/LBR attribution so `FUNC_BODY` hardware weights match `--perf-stages` `FUNC_BODY` exactly.)*

## 2. Part 1 — Parameterized Multi-Token 64-Token SIMD Idiom Coverage & IBS/LBR-Weighted Ceiling

We classify every `FUNC_BODY` statement across all 7 corpora (`299,670` total statements, `3,411,862` body tokens) using 64-token branchless structural masks (`semi`, `assign`, `opeq`, `lparen`, `arrow`, `dot`, `lbrack`, `cmp`, `keyword`, `call`, `cast`, `tdef_mask64`) into **41 parameterized multi-token idiom shapes** (covering assignments to `local`/`p->f`/`p->a->b`/`a[i]`/`a[i].f`/`*p`, `++`/`--`, `= / += / -= / |= / &=`, casts, 1–2 binary ops, calls; `if` braced/ret/goto/break-continue/unbraced/call-or-assign; `for` canonical/general; `while`; `return`; `switch`/`case`/`break`/`continue`/`goto`; direct calls `f(a,b,...)`; local decls with zero/leaf/op/call init & no-init), plus `BRACES` (`{`/`}`), `VOID0_EMPTY` (`(void)0;`/`;`), and `6` `COMPLEX_*` fallback classes.

We report **two** regimes:
- **Syntactic (`Syn`):** Generous upper bound assuming a multi-token fast path could handle ALL C types/ABIs (floats, structs-by-value, arrays, cold calls, volatile).
- **Fast-Type (`FT`):** Realistic scalar/pointer fast path rejecting `FLOAT | VOLATILE | STRUCT_BYVAL | ARRAY_NONSCAL | CALL_COLD | GT64`.

### 2.1 All-7-Corpora Cumulative Top-8 / Top-16 / Top-32 / All-41 Coverage & Bucket-B Mispredict Ceiling

Every row reports **% of `FUNC_BODY` tokens**, **IBS Tag-Cycle share**, **Gross HW `FUNC_BODY` mispredicts** (calibrated to exact 9700X `--perf-stages` + zero-skid IBS/LBR), **1-stage ITTAGE jump-table dispatch mispredicts** (exact cost of dispatching Top-K + fallback on the actual statement stream), and **Net HW mispredicts eliminated after ITTAGE dispatch** (still assuming an impossible **0 interior branches** inside all K handlers!).

#### Tier: **Top-8** Parameterized Shapes (ranked by `%` tokens per corpus)

| Corpus | HW FB Bmiss | %Tok (`Syn / FT`) | %IBS Cyc (`Syn / FT`) | Gross HW Misp (`Syn / FT`) | 1-Guard Misp (`Syn / FT`) | 1-Stg ITTAGE Disp (`Syn / FT`) | **Net After ITTAGE (`Syn / FT`)** | **% FB Bmiss After ITTAGE (`Syn / FT`)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 364.2K | 42.25% / 31.93% | 42.53% / 30.82% | 145.2K / 100.3K | 31.8K / 28.2K | 36.3K / 30.6K | **+108.9K / +69.7K** | **+29.9% / +19.1%** |
| `raddbg` | 585.7K | 20.72% / 8.68% | 19.70% / 7.06% | 148.4K / 52.8K | 33.9K / 19.4K | 35.2K / 19.2K | **+113.2K / +33.6K** | **+19.3% / +5.7%** |
| `radbin` | 143.5K | 29.48% / 16.37% | 28.78% / 13.64% | 40.3K / 19.2K | 10.0K / 6.9K | 9.8K / 6.6K | **+30.4K / +12.6K** | **+21.2% / +8.8%** |
| `lnk` | 286.6K | 30.18% / 11.65% | 28.22% / 9.83% | 82.0K / 28.7K | 15.1K / 7.8K | 15.9K / 7.7K | **+66.1K / +20.9K** | **+23.1% / +7.3%** |
| `shell` | 91.3K | 36.69% / 25.00% | 33.99% / 22.19% | 35.5K / 23.1K | 6.8K / 6.0K | 7.8K / 6.5K | **+27.6K / +16.6K** | **+30.2% / +18.2%** |
| `lua` | 154.2K | 21.75% / 14.01% | 23.76% / 12.19% | 35.7K / 22.3K | 5.6K / 4.7K | 5.9K / 4.7K | **+29.9K / +17.5K** | **+19.4% / +11.4%** |
| `musl` | 389.8K | 24.37% / 16.27% | 29.17% / 18.29% | 100.1K / 64.8K | 12.2K / 9.7K | 12.9K / 9.8K | **+87.3K / +55.0K** | **+22.4% / +14.1%** |

#### Tier: **Top-16** Parameterized Shapes (ranked by `%` tokens per corpus)

| Corpus | HW FB Bmiss | %Tok (`Syn / FT`) | %IBS Cyc (`Syn / FT`) | Gross HW Misp (`Syn / FT`) | 1-Guard Misp (`Syn / FT`) | 1-Stg ITTAGE Disp (`Syn / FT`) | **Net After ITTAGE (`Syn / FT`)** | **% FB Bmiss After ITTAGE (`Syn / FT`)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 364.2K | 51.41% / 39.67% | 51.51% / 38.20% | 175.7K / 124.9K | 33.7K / 33.5K | 42.8K / 37.5K | **+132.9K / +87.5K** | **+36.5% / +24.0%** |
| `raddbg` | 585.7K | 26.59% / 11.34% | 29.10% / 9.24% | 196.9K / 70.3K | 37.0K / 24.4K | 41.5K / 23.9K | **+155.4K / +46.3K** | **+26.5% / +7.9%** |
| `radbin` | 143.5K | 39.59% / 20.17% | 40.56% / 18.27% | 55.8K / 26.6K | 10.7K / 8.1K | 11.7K / 7.9K | **+44.1K / +18.6K** | **+30.7% / +13.0%** |
| `lnk` | 286.6K | 38.46% / 16.59% | 35.17% / 13.49% | 105.7K / 40.5K | 17.8K / 12.1K | 20.3K / 12.0K | **+85.3K / +28.5K** | **+29.8% / +10.0%** |
| `shell` | 91.3K | 46.10% / 33.45% | 40.90% / 28.18% | 43.5K / 30.0K | 7.0K / 7.4K | 9.8K / 8.8K | **+33.7K / +21.2K** | **+36.9% / +23.2%** |
| `lua` | 154.2K | 29.26% / 20.27% | 35.45% / 19.76% | 52.7K / 34.9K | 6.5K / 5.9K | 8.0K / 6.6K | **+44.7K / +28.4K** | **+29.0% / +18.4%** |
| `musl` | 389.8K | 34.25% / 22.88% | 39.60% / 25.44% | 139.0K / 91.3K | 13.8K / 11.8K | 16.5K / 12.9K | **+122.6K / +78.4K** | **+31.4% / +20.1%** |

#### Tier: **Top-32** Parameterized Shapes (ranked by `%` tokens per corpus)

| Corpus | HW FB Bmiss | %Tok (`Syn / FT`) | %IBS Cyc (`Syn / FT`) | Gross HW Misp (`Syn / FT`) | 1-Guard Misp (`Syn / FT`) | 1-Stg ITTAGE Disp (`Syn / FT`) | **Net After ITTAGE (`Syn / FT`)** | **% FB Bmiss After ITTAGE (`Syn / FT`)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 364.2K | 59.97% / 46.95% | 61.97% / 46.99% | 207.2K / 152.2K | 31.4K / 34.7K | 47.3K / 42.5K | **+159.9K / +109.7K** | **+43.9% / +30.1%** |
| `raddbg` | 585.7K | 30.79% / 13.71% | 33.87% / 12.07% | 231.9K / 89.6K | 36.8K / 28.1K | 46.5K / 28.0K | **+185.4K / +61.6K** | **+31.7% / +10.5%** |
| `radbin` | 143.5K | 44.56% / 23.05% | 45.52% / 21.18% | 64.7K / 31.6K | 10.2K / 9.1K | 12.7K / 8.9K | **+51.9K / +22.7K** | **+36.2% / +15.8%** |
| `lnk` | 286.6K | 44.17% / 19.54% | 43.85% / 17.15% | 128.6K / 51.1K | 17.5K / 13.8K | 22.7K / 13.8K | **+105.9K / +37.3K** | **+37.0% / +13.0%** |
| `shell` | 91.3K | 52.21% / 38.44% | 48.16% / 34.07% | 49.9K / 35.3K | 6.2K / 7.2K | 10.4K / 9.7K | **+39.4K / +25.6K** | **+43.2% / +28.0%** |
| `lua` | 154.2K | 33.01% / 23.66% | 39.05% / 23.08% | 60.2K / 41.9K | 6.4K / 6.2K | 8.6K / 7.3K | **+51.7K / +34.6K** | **+33.5% / +22.5%** |
| `musl` | 389.8K | 43.08% / 29.01% | 50.81% / 32.35% | 177.4K / 117.6K | 12.2K / 11.9K | 18.7K / 14.9K | **+158.7K / +102.6K** | **+40.7% / +26.3%** |

#### Tier: **All-41** Parameterized Shapes (ranked by `%` tokens per corpus)

| Corpus | HW FB Bmiss | %Tok (`Syn / FT`) | %IBS Cyc (`Syn / FT`) | Gross HW Misp (`Syn / FT`) | 1-Guard Misp (`Syn / FT`) | 1-Stg ITTAGE Disp (`Syn / FT`) | **Net After ITTAGE (`Syn / FT`)** | **% FB Bmiss After ITTAGE (`Syn / FT`)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 364.2K | 61.07% / 47.85% | 63.16% / 47.92% | 211.4K / 155.6K | 30.5K / 34.4K | 47.8K / 43.2K | **+163.6K / +112.5K** | **+44.9% / +30.9%** |
| `raddbg` | 585.7K | 31.01% / 13.86% | 34.12% / 12.23% | 234.1K / 91.1K | 36.6K / 28.2K | 46.8K / 28.3K | **+187.3K / +62.8K** | **+32.0% / +10.7%** |
| `radbin` | 143.5K | 45.07% / 23.34% | 46.16% / 21.58% | 65.9K / 32.3K | 10.2K / 9.1K | 12.9K / 9.0K | **+53.0K / +23.3K** | **+36.9% / +16.2%** |
| `lnk` | 286.6K | 44.70% / 19.95% | 44.43% / 17.62% | 130.3K / 52.4K | 17.4K / 14.0K | 22.9K / 14.1K | **+107.4K / +38.3K** | **+37.5% / +13.4%** |
| `shell` | 91.3K | 52.99% / 39.13% | 48.90% / 34.66% | 50.7K / 36.0K | 5.9K / 7.2K | 10.5K / 9.7K | **+40.2K / +26.3K** | **+44.0% / +28.7%** |
| `lua` | 154.2K | 33.28% / 23.90% | 39.26% / 23.26% | 60.8K / 42.4K | 6.4K / 6.3K | 8.6K / 7.4K | **+52.2K / +35.0K** | **+33.8% / +22.7%** |
| `musl` | 389.8K | 44.51% / 29.93% | 52.11% / 33.03% | 182.5K / 120.4K | 11.7K / 11.7K | 18.8K / 15.1K | **+163.7K / +105.3K** | **+42.0% / +27.0%** |

### 2.2 Per-Family Breakdown on Primary Targets (`sqlite3.c` & `raddbg_main.c`)

Full 7-corpus family tables and per-shape IBS-weighted rankings are in [`raw/report/synthesis_full.md`](raw/report/synthesis_full.md) and [`raw/report/*_shapes_ibs_weighted.tsv`](raw/report/).

#### `sqlite3` Family Coverage (100% of `FUNC_BODY` tokens, IBS Tag-Cycles, & LBR Mispredicts)

| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 506 | 0.61% | 0.51% | 1.23% | 1.22% | 0.90% | 0.93% |
| 1_Assign_Index | 317 | 0.52% | 0.32% | 0.76% | 0.75% | 0.52% | 0.55% |
| 1_Assign_IndexMemb | 654 | 1.85% | 1.28% | 2.46% | 2.45% | 1.36% | 1.46% |
| 1_Assign_Local | 6,880 | 10.25% | 8.36% | 11.14% | 11.06% | 10.19% | 10.16% |
| 1_Assign_MembChain | 566 | 1.01% | 0.87% | 1.03% | 1.02% | 0.74% | 0.72% |
| 1_Assign_Member | 4,346 | 5.89% | 4.65% | 6.66% | 6.62% | 4.29% | 4.20% |
| 1_IncDec | 771 | 0.58% | 0.56% | 1.07% | 1.07% | 0.84% | 0.89% |
| 2_For_Simple | 779 | 2.39% | 2.29% | 1.79% | 1.81% | 1.33% | 1.33% |
| 2_If_Braced | 6,104 | 9.88% | 9.47% | 7.91% | 7.91% | 6.87% | 6.34% |
| 2_If_CallAssign | 547 | 1.33% | 0.94% | 1.25% | 1.24% | 1.54% | 1.52% |
| 2_If_Jump | 1,415 | 1.93% | 1.88% | 1.73% | 1.73% | 1.75% | 1.59% |
| 2_If_Unbraced | 705 | 0.88% | 0.84% | 0.79% | 0.79% | 0.96% | 0.87% |
| 2_Return_Simple | 3,900 | 2.69% | 2.54% | 1.31% | 1.33% | 2.51% | 2.28% |
| 2_Switch_Case_Jump | 4,157 | 2.00% | 2.00% | 1.42% | 1.61% | 1.38% | 1.67% |
| 2_While_Simple | 303 | 0.50% | 0.47% | 0.47% | 0.47% | 0.49% | 0.47% |
| 3_Direct_Call_Stmt | 5,767 | 10.63% | 6.58% | 10.55% | 10.46% | 11.49% | 11.95% |
| 3_Local_Decl_Init | 3,313 | 5.07% | 2.50% | 6.32% | 6.18% | 6.06% | 5.97% |
| 3_Local_Decl_NoInit | 4,519 | 3.07% | 1.80% | 5.28% | 5.13% | 5.34% | 5.16% |
| 4_Braces_Struct | 13,431 | 3.47% | 0.00% | 3.18% | 3.35% | 6.89% | 6.18% |
| 4_Void0_Empty | 7,930 | 9.38% | 0.00% | 0.82% | 0.90% | 3.10% | 2.60% |
| 5_Complex_Fallback | 6,669 | 26.08% | 0.00% | 29.34% | 29.16% | 26.41% | 26.97% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.49% | 3.76% | 4.70% | 5.89% |

#### `raddbg` Family Coverage (100% of `FUNC_BODY` tokens, IBS Tag-Cycles, & LBR Mispredicts)

| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 233 | 0.14% | 0.08% | 0.25% | 0.26% | 0.26% | 0.25% |
| 1_Assign_Index | 433 | 0.29% | 0.15% | 0.42% | 0.43% | 0.47% | 0.46% |
| 1_Assign_IndexMemb | 709 | 0.67% | 0.24% | 0.84% | 0.85% | 0.92% | 0.90% |
| 1_Assign_Local | 8,286 | 3.72% | 2.00% | 3.85% | 3.97% | 4.57% | 4.64% |
| 1_Assign_MembChain | 1,106 | 0.78% | 0.55% | 0.65% | 0.66% | 0.66% | 0.68% |
| 1_Assign_Member | 5,458 | 3.02% | 1.36% | 2.99% | 3.06% | 3.43% | 3.47% |
| 1_IncDec | 110 | 0.02% | 0.02% | 0.06% | 0.06% | 0.06% | 0.06% |
| 2_For_Simple | 1,850 | 2.44% | 0.68% | 0.89% | 0.95% | 1.45% | 1.58% |
| 2_If_Braced | 6,217 | 3.92% | 2.77% | 2.42% | 2.51% | 4.57% | 4.59% |
| 2_If_CallAssign | 525 | 0.49% | 0.10% | 0.39% | 0.41% | 0.69% | 0.73% |
| 2_If_Jump | 108 | 0.05% | 0.05% | 0.04% | 0.04% | 0.09% | 0.09% |
| 2_If_Unbraced | 744 | 0.34% | 0.30% | 0.38% | 0.40% | 0.35% | 0.33% |
| 2_Return_Simple | 2,403 | 0.63% | 0.38% | 0.21% | 0.23% | 0.72% | 0.77% |
| 2_Switch_Case_Jump | 13,453 | 2.50% | 2.46% | 1.23% | 1.48% | 1.01% | 1.92% |
| 2_While_Simple | 88 | 0.04% | 0.04% | 0.03% | 0.03% | 0.05% | 0.05% |
| 3_Direct_Call_Stmt | 4,752 | 3.57% | 0.60% | 3.05% | 3.17% | 4.64% | 4.79% |
| 3_Local_Decl_Init | 13,286 | 8.25% | 1.97% | 16.06% | 15.43% | 15.07% | 14.38% |
| 3_Local_Decl_NoInit | 572 | 0.14% | 0.09% | 0.36% | 0.34% | 0.34% | 0.28% |
| 4_Braces_Struct | 24,961 | 2.22% | 0.00% | 3.45% | 3.69% | 5.64% | 6.21% |
| 4_Void0_Empty | 558 | 0.04% | 0.00% | 0.01% | 0.02% | 0.04% | 0.05% |
| 5_Complex_Fallback | 22,484 | 66.73% | 0.00% | 58.94% | 59.52% | 48.18% | 47.71% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.47% | 2.51% | 6.76% | 6.06% |

### 2.3 Root-Cause Anatomy of `5_Complex_Fallback` (Why Real C Cannot Fit Fixed 64-Token SIMD Shapes)

Mutually exclusive priority classification of every `5_Complex_Fallback` statement (`%` of total `FUNC_BODY` tokens):

| Corpus | Total Fallback | `>64` Tokens | Compound Lit / `{...}` Init | Nested / Expr Call | Ternary `?` / Ctrl Comma | Cast in Expr/Arg | `>=3` Op Chain | Indirect Call | Other Complex |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | **26.08%** | 2.89% | 0.40% | 6.55% | 2.47% | 6.63% | 3.92% | 0.35% | 2.87% |
| `raddbg` | **66.73%** | 30.59% | 3.64% | 21.41% | 2.49% | 3.30% | 2.22% | 0.10% | 2.98% |
| `radbin` | **51.76%** | 10.73% | 1.60% | 24.44% | 4.61% | 5.48% | 1.96% | 0.00% | 2.94% |
| `lnk` | **52.37%** | 11.60% | 2.42% | 21.41% | 3.94% | 6.54% | 3.15% | 0.03% | 3.28% |
| `shell` | **43.93%** | 11.23% | 3.12% | 9.50% | 1.53% | 4.42% | 9.03% | 0.77% | 4.33% |
| `lua` | **64.44%** | 18.91% | 0.25% | 12.10% | 3.09% | 17.49% | 4.98% | 0.10% | 7.52% |
| `musl` | **53.40%** | 7.52% | 5.52% | 11.46% | 3.12% | 7.41% | 7.01% | 0.09% | 11.27% |

Key takeaway: `< 3%` of `sqlite3` (`2.87%`) and `raddbg` (`2.98%`) falls in `Other Complex` — our 41-shape recognizer has no hidden blind spot. On `raddbg`, **`30.59%` of all `FUNC_BODY` tokens literally exceed 64 tokens** (2,017 macro-expanded builder/UI/table statements averaging 219 tokens each) and **`21.41%` have nested calls or calls inside expressions/conditions**. On `lua`, `18.91%` exceed 64 tokens and `17.49%` embed casts inside expressions/arguments.

## 3. Part 2 — Empirical Shannon Entropy & Bucket-B Branch-Miss Reducibility Proof

### 3.1 Raw vs AVX-512 Structural-Descriptor Conditional Token Entropy (`bits/token` and `bits/statement`)

Inside each function body, we compute exact plug-in (and Miller-Madow bias-corrected) 0th-, 1st-, 2nd-, and 4th-order empirical Shannon entropy of C token-kind transitions, and then condition on the 11-bit branchless 64-token AVX-512 structural descriptor `D = {stmt_class(4b), rhs_op_class(3b), has_call(1b), has_member(1b), has_index(1b), has_cast(1b)}`:

| Corpus | Stmts | Avg Tok/Stmt | Raw `H1` (`b/tok`) | Raw `H2` (`b/tok`) | Raw `H4` (`b/tok`) | `H1(X\|D)` (`b/tok`) | `H2(X\|D)` (`b/tok`) | `H4(X\|D)` (`b/tok`) | `MI(H1)` | `MI(H2)` | `H1(X\|D)` (`b/stmt`) | `H2(X\|D)` (`b/stmt`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 73,579 | 7.38 | 2.4937 | 1.8584 | 1.3517 | 1.2530 | 0.7356 | 0.5044 | 49.8% | 60.4% | 9.24 | 5.43 |
| `raddbg` | 108,336 | 13.32 | 2.5278 | 1.8135 | 1.0810 | 1.4318 | 0.8074 | 0.3988 | 43.4% | 55.5% | 19.07 | 10.75 |
| `radbin` | 35,198 | 8.79 | 2.6267 | 1.8358 | 1.0848 | 1.3918 | 0.7166 | 0.3290 | 47.0% | 61.0% | 12.23 | 6.30 |
| `lnk` | 46,854 | 10.17 | 2.6485 | 1.9307 | 1.2597 | 1.5051 | 0.8578 | 0.4504 | 43.2% | 55.6% | 15.31 | 8.72 |
| `shell` | 16,826 | 8.87 | 2.5296 | 1.8193 | 1.1816 | 1.1734 | 0.6402 | 0.3798 | 53.6% | 64.8% | 10.41 | 5.68 |
| `lua` | 16,463 | 11.81 | 2.4889 | 1.9306 | 1.2021 | 1.4567 | 0.9113 | 0.4373 | 41.5% | 52.8% | 17.21 | 10.76 |
| `musl` | 32,390 | 9.15 | 2.8598 | 2.1493 | 1.3233 | 1.4722 | 0.8396 | 0.4313 | 48.5% | 60.9% | 13.47 | 7.68 |

### 3.2 Entropy Conservation Law, Fano Lower Bound, & Hardware Bucket-B Cross-Reference

By the **Chain Rule of Shannon Entropy** (exact identity),

$$H(X_1^N) = H(D_1^M) + H(X_1^N \mid D_1^M)$$

Extracting `D` branchlessly with AVX-512 compresses interior token entropy by `MI = 41.5%–53.6%` (1st-order) / `52.8%–64.8%` (2nd-order), **but conserves `H(D)` into the per-statement dispatch site**. By **Fano's Inequality**, any 1st-order predictor choosing among `K` classes with conditional entropy `H1` suffers misprediction probability at least $p_{\text{err}} \ge (H_1 - 1)/\log_2(K - 1)$:

| Corpus | Active `D` (`K_D`) | `H0(D)` (`b/stmt`) | `H1(D)` (`b/stmt`) | Fano LB `p_err(D)` | Empirical ITTAGE Miss (`D`) | `H1(S_49)` (`b/stmt`) | Fano LB `p_err(S_49)` | Empirical ITTAGE Miss (`S_49`) | HW `FB` Bmiss | 39-Site Syntax TAGE | **Semantic/Type/ABI Residual** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 338 | 5.15 | 4.10 | 36.9% | **73.2%** (53.9K) | 3.62 | 47.2% | **71.8%** (52.8K) | 364.2K | 249.3K (68.5%) | **114.9K (31.5%)** |
| `raddbg` | 312 | 5.22 | 3.77 | 33.4% | **49.6%** (53.8K) | 3.29 | 41.0% | **48.5%** (52.5K) | 585.7K | 327.0K (55.8%) | **258.7K (44.2%)** |
| `radbin` | 258 | 4.93 | 3.20 | 27.5% | **40.4%** (14.2K) | 2.97 | 35.3% | **39.6%** (13.9K) | 143.5K | 76.6K (53.4%) | **66.8K (46.6%)** |
| `lnk` | 285 | 5.33 | 3.79 | 34.3% | **54.9%** (25.7K) | 3.40 | 43.0% | **54.0%** (25.3K) | 286.6K | 154.9K (54.0%) | **131.7K (46.0%)** |
| `shell` | 272 | 5.38 | 3.76 | 34.1% | **67.1%** (11.3K) | 3.45 | 43.9% | **65.1%** (11.0K) | 91.3K | 51.8K (56.7%) | **39.5K (43.3%)** |
| `lua` | 259 | 5.35 | 3.76 | 34.5% | **62.8%** (10.3K) | 3.53 | 45.8% | **60.7%** (10.0K) | 154.2K | 66.5K (43.2%) | **87.7K (56.8%)** |
| `musl` | 339 | 5.75 | 4.19 | 37.9% | **63.1%** (20.4K) | 3.84 | 50.8% | **62.2%** (20.1K) | 389.8K | 120.4K (30.9%) | **269.4K (69.1%)** |

**Exact Bucket-B Upper-Bound Proof:**
1. **Syntax Dispatch Wall:** Dispatching on `D` or 49 shapes incurs **`39.6%–73.2%` ITTAGE miss rate** (`47–54 K` mispredicts on `sqlite3` and `raddbg`), bounded from below by Fano's inequality (`27.5%–50.8%` even for an optimal 1st-order predictor) because C statement sequences do not repeat monotonically (`All-41` `mean_hit` streak is `2.28–3.21` statements — `sqlite3 2.75`, `raddbg 2.51`; `32.9%–52.1%` of hit streaks have length `1`).
2. **Irreducible Interior Syntax Entropy:** Even AFTER conditioning on `D`, **`H2(X|D) = 5.43 bits/stmt` (`sqlite3`) to `10.75 bits/stmt` (`raddbg`)** remains inside statements (operator kinds, postfix chains, argument counts, nested sub-expressions).
3. **Invisible Semantic/Type/ABI Entropy:** On `sqlite3` (`364.2 K` HW `FUNC_BODY` bmiss) and `raddbg` (`585.7 K`), our 39-site control-flow TAGE trace captures `68.5%` (`249.3 K`) and `55.8%` (`327.0 K`) of HW mispredicts; the remaining **`31.5%` (`114.9 K`) on `sqlite3` and `44.2%` (`258.7 K`) on `raddbg`** arise from C type/width/signedness/storage-class/struct-ABI/register-allocation branches invisible to token-kind SIMD masks.
4. **Combined Ceiling:** Even if all 41 Fast-Type parameterized handlers ran with **zero** interior branches, net HW Bucket-B reduction is capped at **`<= 30.9%` (`112.5 K`) on `sqlite3`** and **`<= 10.7%` (`62.8 K`) on `raddbg`** — and once real per-handler semantic/op/width branches are counted, practical net reduction falls to **`~10%–18%` (`sqlite3`) / `~2%–6%` (`raddbg`)**, well below the `>= 35%` GO gate (consistent with `#5318`'s empirical refutation).

## 4. Part 3 — Zero-`WfTile` Streaming Window & `amp_mask` Pre-Scan Feasibility

### 4.1 Syntactic Lookahead CDFs (Post-PP Compact Bytes & Tokens, plus Raw C Source Bytes)

#### A. Post-PP Compact `FUNC_BODY` Statement Span (Bytes & Tokens) + `for`-Step Retention & Whole-Function Body

| Corpus | Stmt `<=64B` (cnt / tok-wt) | Stmt `<=128B` (cnt) | Stmt `<=256B` (cnt) | Stmt `<=1KiB` (cnt / tok-wt) | Stmt `>1KiB` (cnt / tok-wt) | Stmt `<=64 tok` (cnt / tok-wt) | `for`-Step `>1KiB` (`max`) | Whole-Fn `>1KiB` (fn% / tok-wt%) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 97.27% / 86.69% | 99.78% | 99.97% | 99.99% / 98.76% | 0.01% / **1.24%** | 99.88% / 97.11% | 6.17% (65 KiB) | 10.73% / **57.23%** |
| `raddbg` | 83.04% / 37.32% | 94.79% | 99.24% | 99.68% / 81.62% | 0.32% / **18.38%** | 98.14% / 69.41% | 20.84% (496 KiB) | 20.04% / **87.38%** |
| `radbin` | 88.47% / 57.56% | 96.45% | 99.86% | 99.99% / 99.83% | 0.01% / **0.17%** | 98.81% / 89.27% | 24.95% (31 KiB) | 19.18% / **86.44%** |
| `lnk` | 85.00% / 52.45% | 96.36% | 99.75% | 99.99% / 99.56% | 0.01% / **0.44%** | 98.97% / 88.39% | 18.08% (31 KiB) | 15.75% / **74.55%** |
| `shell` | 96.52% / 78.25% | 98.92% | 99.95% | 100.00% / 100.00% | 0.00% / **0.00%** | 99.25% / 88.77% | 4.28% (9 KiB) | 13.55% / **68.10%** |
| `lua` | 93.27% / 63.35% | 98.82% | 99.71% | 99.99% / 99.86% | 0.01% / **0.14%** | 97.89% / 81.09% | 1.69% (65 KiB) | 2.85% / **33.88%** |
| `musl` | 95.75% / 77.05% | 99.24% | 99.91% | 100.00% / 99.56% | 0.00% / **0.44%** | 99.30% / 92.48% | 2.02% (5 KiB) | 3.85% / **33.35%** |

#### B. `FILE_SCOPE` Disambiguation & Non-Function Full Item Lookahead (Compact Bytes)

| Corpus | `FILE_SCOPE` Disambig `<=64B` | `<=128B` | `<=256B` | `<=1KiB` | `>1KiB` (`max`) | Non-Fn Full `<=256B` | Non-Fn Full `>1KiB` (`max`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 54.87% | 96.55% | 99.90% | 99.99% | 0.01% (1,181 B) | 98.00% | 0.41% (13,870 B) |
| `raddbg` | 43.93% | 76.99% | 99.86% | 99.98% | 0.02% (8,471 B) | 96.75% | 1.23% (348,757 B) |
| `radbin` | 36.61% | 64.02% | 99.84% | 99.98% | 0.02% (1,554 B) | 97.26% | 0.58% (16,489 B) |
| `lnk` | 35.90% | 66.67% | 99.85% | 99.99% | 0.01% (1,459 B) | 97.47% | 0.45% (14,209 B) |
| `shell` | 55.75% | 91.70% | 99.83% | 99.96% | 0.04% (2,872 B) | 97.85% | 0.38% (3,835 B) |
| `lua` | 60.24% | 94.66% | 100.00% | 100.00% | 0.00% (201 B) | 98.74% | 0.03% (4,535 B) |
| `musl` | 80.83% | 99.03% | 100.00% | 100.00% | 0.00% (4,074 B) | 99.46% | 0.04% (143,149 B) |

#### C. Raw C Source Byte Lookahead (`wf_v4b_rawsrc`, Pre-PP Raw Files Including Whitespace & Comments)

| Source Tree | Kind | Items (`n`) | `<=64 B` | `<=128 B` | `<=256 B` | `<=1 KiB` | `>1 KiB` | `p50` | `p90` | `p99` | `max` (B) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | `FUNC_BODY_RAW_WITH_CMT` | 111,901 | 90.59% | 97.72% | 99.18% | 99.95% | 0.05% | 26 | 64 | 228 | 21,370 |
| `sqlite3` | `FILE_SCOPE_HDR_RAW` | 2,226 | 66.49% | 95.42% | 98.11% | 99.73% | 0.27% | 57 | 85 | 353 | 7,985 |
| `shell` | `FUNC_BODY_RAW_WITH_CMT` | 18,889 | 92.81% | 98.71% | 99.72% | 99.93% | 0.07% | 22 | 58 | 141 | 4,548 |
| `shell` | `FILE_SCOPE_HDR_RAW` | 1,097 | 62.63% | 91.25% | 96.54% | 99.45% | 0.55% | 55 | 115 | 424 | 3,592 |
| `rad_all` | `FUNC_BODY_RAW_WITH_CMT` | 233,884 | 75.42% | 91.00% | 92.83% | 99.95% | 0.05% | 31 | 114 | 815 | 14,037 |
| `rad_all` | `FILE_SCOPE_HDR_RAW` | 6,310 | 45.50% | 92.00% | 98.87% | 100.00% | 0.00% | 66 | 120 | 272 | 836 |
| `lua` | `FUNC_BODY_RAW_WITH_CMT` | 10,832 | 92.42% | 99.25% | 99.95% | 100.00% | 0.00% | 22 | 58 | 120 | 552 |
| `lua` | `FILE_SCOPE_HDR_RAW` | 1,217 | 73.95% | 96.71% | 100.00% | 100.00% | 0.00% | 52 | 78 | 137 | 254 |
| `musl` | `FUNC_BODY_RAW_WITH_CMT` | 24,340 | 94.72% | 99.00% | 99.85% | 99.96% | 0.04% | 21 | 51 | 128 | 8,964 |
| `musl` | `FILE_SCOPE_HDR_RAW` | 3,079 | 79.77% | 96.43% | 98.60% | 99.81% | 0.19% | 40 | 87 | 402 | 4,221 |

### 4.2 `amp_mask` Function Breakdown & `DECL_TO_TRUE_LOCAL_AMP` Lookahead CDF

Note: `wf_structure_tile` ALREADY strips binary bitwise `&` (preceded by `IDENT`, `INT`, `INT64`, `]`, `++`, `--`) before setting `tile->amp_mask`, so `1_bin_amp_only = 0.00%` by construction (`raw_amp - amp_mask_bits` binary `&` tokens are already eliminated branchlessly in `STRUCT`). Every function falls into its highest-severity category:

| Corpus | `amp_mask == 0` (fn% / tok%) | `#5278` Pointee-Only `&p->f`/`&p[i]` (fn% / tok%) | `&global`/`&fn` Only (fn% / tok%) | `&local_struct`/`arr` Only (fn% / tok%) | **True `&local` Scalar/Ptr** (fn% / **tok%**) | Unary `&` Occurrences (`#5278`% / `true_loc`%) | `decl->&local` `>256B` | `decl->&local` `>1KiB` (`p99` / `max`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 65.61% / 29.35% | 13.36% / 15.48% | 2.00% / 2.21% | 6.72% / 12.02% | 12.30% / **40.95%** | 47.4% / 21.2% | **48.0%** | **18.71%** (8,736B / 11,541B) |
| `raddbg` | 59.96% / 19.41% | 9.70% / 4.17% | 6.90% / 5.07% | 9.86% / 9.96% | 13.59% / **61.38%** | 70.7% / 7.2% | **43.1%** | **19.78%** (26,280B / 125,238B) |
| `radbin` | 69.34% / 24.47% | 6.07% / 2.51% | 2.13% / 5.09% | 7.21% / 5.84% | 15.25% / **62.10%** | 17.4% / 39.0% | **51.9%** | **23.32%** (31,456B / 125,120B) |
| `lnk` | 59.94% / 24.08% | 11.50% / 6.43% | 1.80% / 1.21% | 12.46% / 15.92% | 14.31% / **52.36%** | 26.8% / 22.5% | **52.2%** | **26.77%** (16,734B / 125,185B) |
| `shell` | 70.15% / 29.46% | 8.06% / 9.58% | 2.75% / 12.85% | 2.20% / 2.16% | 16.85% / **45.96%** | 23.2% / 48.4% | **58.2%** | **36.20%** (10,560B / 10,641B) |
| `lua` | 59.65% / 28.10% | 21.23% / 26.79% | 1.19% / 0.84% | 6.99% / 7.36% | 10.94% / **36.91%** | 26.4% / 12.3% | **23.9%** | **5.36%** (15,811B / 62,500B) |
| `musl` | 84.97% / 60.92% | 2.56% / 5.17% | 2.59% / 1.66% | 4.09% / 9.21% | 5.79% / **23.05%** | 21.1% / 21.3% | **42.9%** | **12.16%** (3,330B / 4,105B) |

**Why Zero-`WfTile` Streaming Cannot Replace `WfTile`:**
1. Although `60.0%–85.0%` of functions have `amp_mask == 0`, those are predominantly tiny functions (`19.4%` of `raddbg` tokens, `29.4%` of `sqlite3` tokens). Meanwhile, the `12.3%–16.9%` of functions with a **true scalar/pointer `&local`** contain **`40.95%` (`sqlite3`), `61.38%` (`raddbg`), `52.36%` (`lnk`), and `45.96%` (`shell`)** of all `FUNC_BODY` tokens!
2. In those functions, **`43.1%–48.0%` of true `&local` uses occur `> 256 B` after declaration, and `18.7%–19.8%` occur `> 1 KiB` later (`max 11.3 KiB` `sqlite3`, `122.3 KiB` `raddbg`)**. Without buffering the full function body (or pre-scanning it), a streaming compiler cannot know at `int x = 0;` whether `x` belongs in a register (`ZMM`/GPR) or on the stack!
3. Moreover, `STRUCT` (which builds `WfTile`'s AVX-512 structural masks including `amp_mask`) costs only **`0.70%` (`0.303 M` cyc) on `sqlite3`** and **`1.33%` (`1.989 M` cyc) on `raddbg`**, and `#5319` already proved that shrinking `WfTile` regresses Zen 5 Op-Cache. Keeping `WfTile` + `tile->has_amp` / `#5278` pointee filtering is already optimal.

## 5. Implications for `#5484` (v4 Architecture) & Practical `0C` Ceiling

- **V4-B (`Streaming Token-Free LEX->PARSE + Bulk Multi-Token SIMD Idiom Classification`) = NO-GO.**
- Combining `#5318` (4–6-token micro-statement synthesis), `#5319` (L1 micro-tile), and this census V4-B (41 parameterized multi-token SIMD idioms + Shannon entropy conservation proof + streaming lookahead / `amp_mask` CDFs), we have now scientifically proved across all 7 corpora (`1,374` objects) that **neither** micro-tiles **nor** bulk 64-token SIMD multi-token idiom classification can breach the Bucket-B branch-misprediction wall (`>= 35%` reduction) on real C workloads (`sqlite3`, `raddbg`, `radbin`, `lnk`, `shell`, `Lua 33`, `musl 1,336`).
- In particular, **Bucket B (`364 K` `sqlite3` / `586 K` `raddbg` `FUNC_BODY` branch misses) is protected by an information-theoretic floor**: C statement sequences carry `H1(D) = 3.20–4.19 bits/stmt` of dispatch entropy, `H2(X|D) = 5.4–10.8 bits/stmt` of irreducible interior syntax entropy, and `31.5%–44.2%` semantic/type/ABI entropy (`sqlite3` / `raddbg`) invisible to syntactic SIMD masks. Unless `V4-A` (ZMM local-slot state) or `V4-C` (direct-to-x86 LUT / Mop elimination) clears its own independent gate, **`~2.6–3.4 GB/s` (`v3.5`) is the practical `0C` single-core ceiling for uncached single-pass C compilation on Zen 5**, and further speedups must come from reducing front-end `LEX/INTERN/PP` work (`#5483`), multi-TU/cross-TU parallelism, or cached/incremental compilation.

## 6. Files in This Record

- `README.md` — This report.
- `provenance.txt` — Exact host/kernel/CPU/toolchain metadata, binary SHA-256s, `1,374/1,374` parity audit, `56/56` `100.00%` running-share audit, and `14/14` `THROTTLE=0` audit.
- `SHA256SUMS` — SHA-256 manifest of every file in this record.
- `raw/stock_ref/` — Cold 4-PMC `perf stat -j` JSONs (`100.00%`), `summary.tsv`, loadavg `.meta`, and exact `1,374`-object stock `.o` SHA-256 manifests.
- `raw/hw_stock/<corpus>/` — Warm 4-PMC `perf stat -j`, `--perf-stages` (all 5 single-TU), `throttle.tsv` (`14/14` zero), IBS Op & LBR function/PC summaries (`fb_funcs_ibs_lbr.tsv`, `fb_top60_pcs.tsv`), and `.meta` logs.
- `raw/v4b_analysis/` — Per-corpus `*_summary.txt` (Parts 1–3, `COMPLEX_CAUSE`, Shannon entropies, CDFs, `amp_mask`), `*_shapes.tsv`, `*_sites.tsv`, `*.parity`, `*.meta`, and `rawsrc_lookahead.tsv`.
- `raw/report/` — `synthesis_full.md` and per-corpus `*_shapes_ibs_weighted.tsv`.
- `scripts/` — Read-only probe header `c_wavefront_v4b_census.h`, `apply_v4b_probe.py`, C analyzers `wf_v4b_analyze.c` and `wf_v4b_rawsrc.c`, IBS parser `parse_ibs_op_v4b.py`, synthesis scripts, and `exclusive.sh` runner scripts.

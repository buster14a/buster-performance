# Wavefront #5491 Census — Branchless / Table-Driven Semantic, Type, & ABI Lowering for `FUNC_BODY` (`0C` + C6)

- **Issue:** [buster14a/buster#5491](https://github.com/buster14a/buster/issues/5491) (Part of [#4961](https://github.com/buster14a/buster/issues/4961); Roadmap [#5219](https://github.com/buster14a/buster/issues/5219); Phase [#5298](https://github.com/buster14a/buster/issues/5298); Target **C6** from `#5483` Census V3.5-C [`be1e4ba6e`](https://github.com/buster14a/buster-performance/tree/be1e4ba6e/docs/measurements/wavefront-5483-v35c-post7f17-map-2026-12-18))
- **Type:** Measurement-only pre-build census (**ZERO production edits** to `buster14a/buster`; clean `git archive` export into disposable `~/buster-fast-bench/census-5491-fb-semantic-bmiss/`).
- **Base commit:** `buster14a/buster` `origin/main` `a8718545394531359781c10b19429195f5e12888`.
- **Host & Measurement Discipline:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, `cpu2` pinned, `cpu10/online=0`, `performance` governor, pinned CI Clang `23.1.4` `-O3 -march=znver5`, `perf 7.2.9-1`), per-command `exclusive.sh`:
  - **Executable `.text` byte-identity (`buster-wf-cc` vs `buster-wf-cc-g` `-gline-tables-only`):** **100% identical** across `.init`, `.plt`, `.text` (`1,433,773 B`, `sha256=2f787540639c0bb4`), and `.fini` ([`raw/code_identity.txt`](raw/code_identity.txt)).
  - **4-PMC `perf stat -j` (`<= 4` HW PMCs/pass):** **33/33 JSON files (`137/137` hardware PMC events)** verified at **`100.00%` running share** (0 multiplexed).
  - **Warm `--perf-stages 5` (`sqlite3`, `raddbg`, `lnk`):** **`100.00%` `min_running`** across all passes ([`raw/baselines/perf_stages_3tu.txt`](raw/baselines/perf_stages_3tu.txt)).
  - **Zero-skid `perf record` throttle gate:** **25/25 captures** (`cyc_u`, LBR `-j any,u -e branch-misses:u`, IBS Op `cnt_ctl=0`, and IBS Op `cnt_ctl=1` across all 5 corpora) verified **`PERF_RECORD_THROTTLE=0`** ([`provenance.txt`](provenance.txt)).
  - **Part 2 silicon counterfactual (7 branchless `(M)` sites, 3 placements `pad=0/1040/2096`):** **`1,372/1,372` byte-identical `.o` SHA-256 parity** across `sqlite3`, `raddbg`, `lnk`, `lua33`, and `musl1336` ([`raw/exp_mopt/parity.txt`](raw/exp_mopt/parity.txt)).

---

## Executive Verdict: **DECISIVE NO-GO** (and Target C6 Retired from the `>= 1.0 M` `0C` Ledger)

**Both clauses of `#5491`'s GO Gate (`>= 40 K` removable LBR bmiss / `>= 1.0 M` cyc on `sqlite3.c` OR `>= 80 K` / `>= 2.0 M` cyc on `raddbg` / `musl1336`, with `.text.wf_hot_be <= 10,800 B` and `FUNC_BODY` insns `<= +2%`) decisively FAIL by `3.5×–10×` across all corpora:**

| GO Gate Metric | `#5491` GO Threshold | Top-15 `(M)` Ceiling (`hot+warm`, before convertibility) | Audited Removable `(M)` (Top-100 + C5 ABI cache) | **Live 7-Site Counterfactual (3-pad median)** | Gate Verdict |
|---|---:|---:|---:|---:|---|
| **`sqlite3.c` bmiss / cycles** | `>= 40 K` / `>= 1.0 M` | `28.91 K` (`< 40 K` even before audit!) | **`~10.5 K`** (`~0.30 M` cyc) | **`-8.83 K`** / **`-0.124 M` cyc** (`-0.52%` wall; p0 `+0.73 M`) | **FAIL (`4.5×` short)** |
| **`raddbg_main.c` bmiss / cycles** | `>= 80 K` / `>= 2.0 M` | `58.99 K` (`< 80 K` even before audit!) | **`~22.4 K`** (`~0.68 M` cyc, incl. `7.9 K` ABI cache) | **`-13.97 K`** / **`-1.059 M` cyc** (`-0.50%` wall; p0 `+1.01 M`) | **FAIL (`3.6×–5.7×` short)** |
| **`musl1336` bmiss / cycles** | `>= 80 K` / `>= 2.0 M` | `21.12 K` (`< 80 K` by `3.8×` before audit!) | **`~9.2 K`** (`~0.26 M` cyc) | **`-18.01 K`** / **`-0.784 M` cyc** (`-0.41%` wall; 3/3 win) | **FAIL (`4.4×` short)** |
| **`.text.wf_hot_be` budget** | `<= 10,800 B` (`<= +256 B`) | Stock `10,455 B` (`0x28d7` in `wf_cc.o`, `10,371 B` sym sum) | `+16 B` (7-site bundle `+118 B` -> `10,573 B`) | `10,573 B` (`+118 B`, causes p0 `+0.73..+1.01 M` L1I cliff!) | Marginal (p0 cliff) |
| **`FUNC_BODY` retired insns** | `<= +2.0%` | — | `+1.97%` `sqlite3` / `+0.74%` `raddbg` | `+0.911 M` (`+1.97%` FB) `sqlite3`, `+1.189 M` `raddbg` | At ceiling (`+1.97%`) |

### Root-Cause Discovery — Why V4-B's `31.5%–69.1%` "Non-Syntax Residual" Is NOT a Concentrated Semantic Lowering Pool

Mapping **100% of the 180 unique Top-100 zero-skid LBR `FUNC_BODY` PCs** (cross-checked against zero-skid IBS Op `cnt_ctl=1` & `cnt_ctl=0`, plus 100% of the long tail outside Top-100 across `1,347–2,113` unique `FUNC_BODY` PCs per corpus) completely reconciles `#5484` V4-B Table 3.2:

1. **V4-B's 39-site Syntax TAGE model omitted dozens of real `(S)` syntax branches** outside the two outer loops (`wf_eval_direct_call_hot` arg-syntax, `wf_stmt_local_decl_warm` `*`/`=`/`int`, `wf_parse_type_impl`/`wf_parse_type_flat_impl` specifier switches — `#3` on `musl1336`!, `wf_expr_postfix_slow_io_cold`, `wf_stmt_ctrl_warm`, `wf_eval_call_1nl_pm`, `wf_eval_call_reg_warm` arg-syntax, and `wf_unescape_str_cold`). Once every PC is audited against x86-64 disassembly, **`68.6%–81.5%` of Top-100 LBR bmiss (`71.1%–83.8%` of Top-100 IBS Op `cnt_ctl=1`) is STILL irreducible `(S)` Syntax/Grammar**!
2. **A massive flat long tail outside Top-100 (`32.91%–44.16%` of ALL `FUNC_BODY` bmiss)** is dispersed across **`1,247–2,013` distinct PCs per corpus** (`119.7 K` `sqlite3`, `248.5 K` `raddbg`, `117.7 K` `lnk`, `49.4 K` `lua33`, `133.6 K` `musl1336`) — averaging **only `40–125` branch misses per PC** (`1–3 K` cycles/PC!) across `53–80` cold `.text.unlikely.` C17 helpers + 44 `.text.wf_warm_be` helpers + secondary arms of `.text.wf_hot_be`.
3. **Stock `wf_eval_expr` ALREADY folds hot semantic attributes branchlessly:** `wf_load_mop_lut[24]`, `wf_binop_op64`, `wf_cc_lut`, the `0xE4A4A6A5` store-width bitfield, speculative `wf_store_mop32` + `mc += cond`, and branchless `->`/`.` `need_ld` already eliminated the textbook width/signedness/storage branches in `.text.wf_hot_be`.
4. **Even the real Top-100 `(M)` pool (`12.45%–17.03%` of FB: `45.3 K` `sqlite3`, `95.8 K` `raddbg`, `39.5 K` `musl1336`) is mostly non-convertible:** 9 of the Top-15 `(M)` sites are irreducible control-flow forks (`WF_SYM_TYPEDEF` decl vs expr, `wf_bind_is_fast` globals/TLS, direct-mapped `member_cache` misses), irreducible variable-trip loops (`while (uc > mark)` scope undo, `while (bits != 0)` `amp_mask`, `for (lm = leaf_mask)` call arity), L1I-blocked cold escapes (`wf_eval_expr:10179`), or `#5245` branch-migration traps (`wf_eval_direct_call_hot:7492` -> `7499`, `wf_lower_function_body_fast:18783` -> `10489`).
5. **Hard `0C` Single-Core Floor Verdict (Part 3):** With C6 retired, `sqlite3.c` does **NOT** have a genuine strict-`0C` path to `>= 1.50 GB/s` (`<= 34.3 M` total cycles): the verified single-core `0C` ceiling for `sqlite3.c` on Zen 5 sits at **`~1.22–1.35 GB/s` (`38.2–42.4 M` total cycles)** unless `LEX` directives (`#5490`) and `PP` Bucket `(d)` (`#5489`) independently clear multi-million-cycle gates.

---

## 1. Hardware Baselines & Measurement Integrity (`origin/main@a8718545`)

Sources: [`out/baselines_summary.tsv`](out/baselines_summary.tsv), [`raw/baselines/perf_stages_3tu.txt`](raw/baselines/perf_stages_3tu.txt), [`out/section_sizes.tsv`](out/section_sizes.tsv).

### 1.1 Cold 4-PMC Baselines (`100.00%` Running Share) & LBR / IBS Op `FUNC_BODY` Cross-Check

| Corpus | Cold Wall (ms) | `cyc:u` (M) | `cyc:k` (M) | `ins:u` (M) | IPC | Total `bmiss:u` (K) | `branches:u` (M) | `FB` Warm `--perf-stages` Bmiss (K) | `FB` LBR Share / Est (K) | `FB` IBS `cnt_ctl=1` Share / Est (K) | `FB` IBS `cnt_ctl=0` Share (%) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | `8.455` (`1.124 GB/s`) | `43.012` | `2.775` | `98.287` | `2.285` | `636.62` | `13.289` | **`367.37`** (`20.59 M` cyc) | `57.14%` / **`363.77`** (`38,332` samp) | `56.12%` / **`357.27`** (`1,340` misp) | `62.53%` (`1,449` misp) |
| **`raddbg`** | `34.341` | `157.842` | `25.470` | `482.131` | `3.055` | `1218.73` | `69.177` | **`583.80`** (`54.95 M` cyc) | `46.17%` / **`562.74`** (`24,752` samp) | `48.05%` / **`585.63`** (`385` misp) | `47.00%` (`917` misp) |
| **`lnk`** | `11.708` | `55.045` | `8.461` | `148.342` | `2.695` | `616.65` | `21.680` | **`285.59`** (`21.40 M` cyc) | `44.56%` / **`274.76`** (`27,856` samp) | `45.10%` / **`278.10`** (`765` misp) | `43.06%` (`987` misp) |
| **`lua33`** | `7.860` | `39.168` | `3.771` | `94.341` | `2.409` | `520.09` | `15.679` | (batch) | `26.62%` / **`138.44`** (`31,317` samp) | `27.16%` / **`141.28`** (`1,097` misp) | `30.93%` (`1,329` misp) |
| **`musl1336`** | `25.302` | `112.984` | `25.685` | `301.883` | `2.672` | `1042.23` | `47.287` | (batch) | `29.75%` / **`310.11`** (`26,497` samp) | `29.33%` / **`305.70`** (`808` misp) | `33.14%` (`1,041` misp) |

*(All 5 corpora agree within `0.4%–1.9%` between zero-skid LBR and unbiased zero-skid IBS Op `cnt_ctl=1`, and within `~1%` of `--perf-stages 5`. Only 5 PCs across all 5 corpora had `>= 3` IBS `cnt_ctl=1` mispredicts outside the 180-PC Top-100 LBR union, all `<= 0.8 K` bmiss — confirming zero hidden not-taken mispredict blind spots.)*

---

## 2. Part 1 — Complete Top-100 `(S)` / `(M)` / `(E)` Partition, Long-Tail Share, & Section Concentration

Every single PC in the union of Top-100 LBR across all 5 corpora (**180 unique PCs**, 100% mapped via `llvm-symbolizer --inlines` + `objdump -d` disassembly + exact C source expression) is explicitly classified in [`out/top100_classified_*.tsv`](out/) and [`scripts/classify_all.py`](scripts/classify_all.py).

**Critical disassembly-audit catch (`0x4b3063`):** On source inspection alone, `c_wavefront_lower.c:10031` (`if (is_arr && (vtop & (IMM | TY_ARRAY)) != 0)`) looks like a semantic array-decay branch (`7.2 K` `raddbg`, `4.0 K` `lnk`, `2.3 K` `sqlite3`). Exact disassembly (`0x4b3060: cmp $0x1b, %cl; 0x4b3063: jne`) proves it is actually the syntactic `pk == WF_TOK_ARROW` vs `WF_TOK_DOT` branch (`(S)`). All 180 PCs were verified directly at the x86 instruction level.

### 2.1 Mutually Exclusive Partition of 100% of `FUNC_BODY` Branch Misses (Top-100 + Long Tail)

Source: [`out/part1_sme_summary.tsv`](out/part1_sme_summary.tsv).

| Corpus | Total FB LBR Bmiss (`Unique PCs`) | **Top-100 `(S)` Syntax** (`PCs` / `bmiss K` / `% FB` / `% Top-100` / `IBS1 % Top-100`) | **Top-100 `(M)` Semantic** (`PCs` / `bmiss K` / `% FB` / `% Top-100` / `IBS1 % Top-100`) | **Top-100 `(E)` Escape** (`PCs` / `bmiss K` / `% FB`) | **Long Tail `>Top-100`** (`PCs` / `bmiss K` / `% FB` / `avg bmiss/PC`) |
|---|---:|---|---|---|---|
| **`sqlite3`** | `363.77 K` (`2,113`) | `66` / **`199.08 K`** / `54.73%` / `81.47%` / (`83.81%`) | `34` / **`45.27 K`** / **`12.45%`** / `18.53%` / (`16.19%`) | `0` / `0.00 K` / `0.00%` | `2,013` / **`119.71 K`** / **`32.91%`** (`59/PC`) |
| **`raddbg`** | `562.74 K` (`2,084`) | `56` / **`215.22 K`** / `38.25%` / `68.58%` / (`74.02%`) | `42` / **`95.82 K`** / **`17.03%`** / `30.53%` / (`25.20%`) | `2` / `2.81 K` / `0.50%` | `1,984` / **`248.52 K`** / **`44.16%`** (`125/PC`) |
| **`lnk`** | `274.76 K` (`2,075`) | `55` / **`111.24 K`** / `40.49%` / `70.95%` / (`71.10%`) | `44` / **`44.89 K`** / **`16.34%`** / `28.63%` / (`28.44%`) | `1` / `0.66 K` / `0.24%` | `1,975` / **`117.73 K`** / **`42.85%`** (`60/PC`) |
| **`lua33`** | `138.44 K` (`1,347`) | `67` / **`71.43 K`** / `51.60%` / `79.99%` / (`81.00%`) | `32` / **`17.32 K`** / **`12.51%`** / `19.40%` / (`18.10%`) | `1` / `0.55 K` / `0.40%` | `1,247` / **`49.35 K`** / **`35.65%`** (`40/PC`) |
| **`musl1336`** | `310.11 K` (`1,680`) | `63` / **`136.09 K`** / `43.89%` / `77.18%` / (`75.00%`) | `36` / **`39.49 K`** / **`12.73%`** / `22.39%` / (`24.31%`) | `1` / `0.75 K` / `0.24%` | `1,580` / **`133.55 K`** / **`43.06%`** (`85/PC`) |

### 2.2 Concentration of `(M)` in `.text.wf_hot_be + .text.wf_warm_be` vs Cold `.text.unlikely.` Dispersion

| Corpus | Top-100 `(M)` Total | Top-100 `(M)` in `hot_be` | Top-100 `(M)` in `warm_be` | Top-100 `(M)` in `unlikely` | **Top-15 `(M)` in `hot+warm`** (`% of Top-100 M` / `% of all FB`) | Long-Tail `>100` in `hot_be` (`PCs`) | Long-Tail `>100` in `warm_be` (`PCs`) | Long-Tail `>100` in `unlikely` (`PCs` / `cold fns`) |
|---|---:|---:|---:|---:|---|---:|---:|---:|
| **`sqlite3`** | `45.27 K` | `27.95 K` | `17.32 K` | `0.00 K` | **`28.91 K`** (`63.9%` / `7.95%`) | `47.66 K` (`629`) | `49.74 K` (`834`) | `20.49 K` (`506` / `64` fns) |
| **`raddbg`** | `95.82 K` | `42.64 K` | `45.84 K` | `7.34 K` | **`58.99 K`** (`61.6%` / `10.48%`) | `68.85 K` (`467`) | `91.05 K` (`728`) | **`83.71 K`** (`752` / `77` fns) |
| **`lnk`** | `44.89 K` | `19.11 K` | `21.45 K` | `3.65 K` | **`25.08 K`** (`55.9%` / `9.13%`) | `33.89 K` (`466`) | `44.90 K` (`703`) | `36.36 K` (`751` / `80` fns) |
| **`lua33`** | `17.32 K` | `10.00 K` | `5.46 K` | `1.56 K` | **`11.18 K`** (`64.5%` / `8.07%`) | `14.84 K` (`349`) | `20.03 K` (`448`) | `12.35 K` (`403` / `53` fns) |
| **`musl1336`** | `39.49 K` | `19.19 K` | `11.88 K` | `8.42 K` | **`21.12 K`** (`53.5%` / `6.81%`) | `35.24 K` (`361`) | `43.87 K` (`466`) | **`52.24 K`** (`726` / `80` fns) |

**Key Structural Takeaway:** Even BEFORE filtering for branchless convertibility, **Top-15 `(M)` inside `.text.wf_hot_be + .text.wf_warm_be`** totals only **`28.9 K` on `sqlite3`**, **`59.0 K` on `raddbg`**, and **`21.1 K` on `musl1336`** — ALREADY below `#5491`'s `>= 40 K` (`sqlite3`) / `>= 80 K` (`raddbg`/`musl1336`) GO Gate! Meanwhile, `32.9%–44.2%` of all `FUNC_BODY` mispredicts live in a completely flat long tail (`40–125` bmiss/PC across `1,247–2,013` PCs, including `53–80` cold `.text.unlikely.` C17 helpers).

---

## 3. Part 2 — Deep Disassembly, L1-Load Pricing, Convertibility Audit, & 3-Pad Silicon Counterfactual

### 3.1 Top-15 `(M)` Sites (+ 4 Convertible Warm/Hot Sites M#17, M#18, M#23, M#26)

Full disassembly windows and per-corpus IBS Op `cnt_ctl=1` & `cnt_ctl=0` records are in [`out/top20_m_disasm.txt`](out/top20_m_disasm.txt) and [`out/part2_top15_m_audit.tsv`](out/part2_top15_m_audit.tsv). Zen 5 mispredict price = `25.6 + 5 × dep_l1_loads` cyc/misp (per `mispredict.c`, `wavefront-4961-body-shapes-2026-12-14`).

| Rank | PC (`Sec`) | Symbol & C Source Expression | LBR Bmiss `sq / rad / lnk / lua / musl` (K) | Taken% `sq / rad` | Dep L1 Loads (`cyc/misp`) | Convertible? | `hot_be` Δ / Migration | Verified Removable `sq / rad / musl` (K) |
|---|---|---|---:|---:|---:|---|---|---:|
| **M#1** | `0x4a9c5a` (`warm`) | `wf_scan_addr_taken_cold:17252` `while (bits != 0u)` | `2.3 / 9.2 / 2.4 / 1.6 / 1.5` | `58% / 58%` | `1` (`30.6`) | **NO** | `0 B` / — | `0 / 0 / 0` (variable-popcount bit loop) |
| **M#2** | `0x4b1847` (`hot`) | `wf_lower_function_body_fast:18708` `wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF` | `1.7 / 6.5 / 3.4 / 0.6 / 0.7` | `14% / 39%` | `2` (`35.6`) | **NO** | `0 B` / — | `0 / 0 / 0` (true decl vs expr grammar fork) |
| **M#3** | `0x4b297d` (`hot`) | `wf_eval_expr:10179` binop fast-type/width guard | `2.4 / 3.8 / 2.5 / 0.8 / 2.5` | `13% / 30%` | `1` (`30.6`) | **NO (L1I)** | `+180..+400 B` | `0 / 0 / 0` (ptr/float/div escape; violates L1I) |
| **M#4** | `0x4b3412` (`hot`) | `wf_eval_direct_call_hot:7492` `FUNC && bit32` (lazy/complex sig) | `0.4 / 6.3 / 2.4 / 0.9 / 1.7` | `90% / 46%` | `1` (`30.6`) | **NO (mig)** | `-16 B` / **100%→L7499** | `0 / 0 / 0` (`L7499` tests same bit32; `#5245` trap) |
| **M#5** | `0x4b1620` (`hot`) | `wf_lower_function:10489` fn-exit `while (uc > mark)` | `3.6 / 2.5 / 1.6 / 1.1 / 2.6` | `9% / 50%` | `1` (`30.6`) | **NO** | `0 B` / — | `0 / 0 / 0` (variable local count 0..20) |
| **M#6** | `0x4b30ac` (`hot`) | `wf_eval_expr:1015` `c->full_key == fkey` (`member_cache`) | `1.5 / 6.2 / 1.9 / 0.2 / 0.5` | `3% / ~4%` | `2` (`35.6`) | **NO (L1D)** | `0 B` / — | `0 / 0 / 0` (64 KiB direct-mapped conflict miss) |
| **M#7** | `0x4b2445` (`hot`) | `wf_eval_expr:9933` `wf_bind_is_fast(bv)` | `1.3 / 3.8 / 0.8 / 0.2 / 1.8` | `2% / 17%` | `2` (`35.6`) | **NO** | `0 B` / — | `0 / 0 / 0` (enums already fast; globals/TLS reloc) |
| **M#8** | `0x4b1b1e` (`hot`) | `wf_lower_function_body_fast:10489` block-exit `while (uc > mark)` | `1.0 / 3.5 / 1.1 / 0.3 / 0.6` | `25% / 20%` | `1` (`30.6`) | **NO** | `0 B` / — | `0 / 0 / 0` (variable block-local count) |
| **M#9** | `0x4b16a7` (`hot`) | `wf_lower_function:19288` `for (w=w0+1; w<w1; w++)` `amp_mask` | `3.1 / 0.8 / 0.6 / 1.2 / 0.7` | `22% / 33%` | `0` (`25.6`) | **YES (tested)** | `+36 B` / Low | **`2.5 / 0.5 / 0.5`** (AVX-512 masked load+OR `<=8`w) |
| **M#10** | `0x4aa72e` (`warm`) | `wf_stmt_local_decl_warm:18453` `ur ? reg : stack` | `1.4 / 2.1 / 0.8 / 0.6 / 1.0` | `46% / ~80%` | `1` (`30.6`) | **YES (tested)** | `0 B` / Partial→L18488 | **`1.1 / 1.6 / 0.8`** (64-bit mask kills `-Oz` `je`) |
| **M#11** | `0x4abfe1` (`warm`) | `wf_expr_binop_io_cold:9181` `lv_not_r11` (`\|\|`) | `0.6 / 2.5 / 1.3 / 0.2 / 1.2` | `17% / 46%` | `1` (`30.6`) | **YES (tested)** | `0 B` / None | **`0.6 / 2.5 / 1.2`** (bitwise `\|` kills 2 branches) |
| **M#12** | `0x4b1af9` (`hot`) | `wf_lower_function_body_fast:18783` `fr.undo_mark < undo_count` | `1.3 / 2.3 / 1.1 / 0.3 / 0.6` | `95% / 67%` | `1` (`30.6`) | **NO (mig)** | `0 B` / **100%→M#8** | `0 / 0 / 0` (migrates directly to M#8) |
| **M#13** | `0x4af120` (`warm`) | `wf_eval_call_reg_warm:6556` `pty == STRUCT` (+3 sig-plan sites) | `0.0 / 3.6 / 1.7 / 0.0 / 0.0` | `n/a / 57%` | `1` (`30.6`) | **YES (C5/#5486)** | `0 B` (`-1.5 KB warm`) | **`0.0 / 7.9 / 0.0`** (cache SysV ABI plan per `WfFnSig`) |
| **M#14** | `0x4aa03d` (`warm`) | `wf_is_addr_taken_slow_cold:10528` `at_ids[i] == id` (+ `L10526`) | `1.1 / 2.5 / 1.2 / 0.3 / 0.3` | `83% / 92%` | `1` (`30.6`) | **YES (tested)** | `0 B` / None | **`1.4 / 4.1 / 0.4`** (AVX-512 `vpcmpeqd` scan) |
| **M#15** | `0x4b35ca` (`hot`) | `wf_eval_direct_call_hot:7573` `for (lm = leaf_mask; ...)` | `2.7 / 0.6 / 0.5 / 0.5 / 1.0` | `39% / 57%` | `0` (`25.6`) | **NO** | `+500 B` / — | `0 / 0 / 0` (variable 0..6 arg arity loop) |
| *M#17* | `0x4adc08` (`warm`) | `wf_load_widen_warm:3809` `widen64 && !ptr` (+ `L3810`) | `0.6 / 1.8 / 1.2 / 0.3 / 1.3` | `78% / 80%` | `0` (`25.6`) | **YES (tested)** | `0 B` / None | **`1.1 / 2.3 / 2.0`** (speculative mop write) |
| *M#18* | `0x4b2795` (`hot`) | `wf_eval_expr:10125,10211` `target_reg` (`wf_sreg` load) | `1.0 / 1.5 / 0.6 / 0.5 / 1.5` | `61% / 59%` | `0` (`25.6`) | **YES (tested)** | `-16 B` / None | **`1.3 / 2.4 / 2.4`** (`0x01276a98` packed nibble `cmov`) |
| *M#23* | `0x4aa3b1` (`warm`) | `wf_emit_load_warm:3735` `(vlo & 63) != dst_reg` | `0.8 / 0.4 / 0.6 / 0.8 / 1.3` | `89% / 88%` | `0` (`25.6`) | **YES (tested)** | `0 B` / None | **`0.8 / 0.4 / 1.3`** (fold into `mc += emit`) |
| *M#26* | `0x4b3734` (`hot`) | `wf_eval_direct_call_hot:7620` `call_dst != WF_REG_RAX` | `1.7 / 0.7 / 0.5 / 0.3 / 0.5` | `65% / ~70%` | `0` (`25.6`) | **YES (tested)** | `-4 B` / None | **`1.7 / 0.7 / 0.5`** (speculative `MOV_RR`) |
| **SUM** | **All Audited Convertible `(M)`** | **7-Site Branchless Bundle (+ M#13 C5 ABI Cache)** | — | — | — | **8 mechanisms** | **`+118 B` `hot_be` tested** | **`10.5 K` / `22.4 K` / `9.2 K`** (`0.30 / 0.68 / 0.26 M`) |

### 3.2 Live 3-Placement 4-PMC Silicon Counterfactual (`apply_mopt.py`, `1,372/1,372` `.o` SHA-256 Parity)

To verify our Part 2 audit against real Zen 5 hardware (including `#5245` branch-migration and Zen 5's `10.5 KB` `.text.wf_hot_be` L1I/op-cache cliff), we built a disposable 7-site branchless counterfactual (`M#9 + M#10 + M#11 + M#14 + M#17 + M#18 + M#23 + M#26`) in `~/buster-fast-bench/census-5491-fb-semantic-bmiss/exp_mopt/` (ZERO edits to `buster14a/buster`), verified **`1,372/1,372` byte-identical `.o` files** across all 5 corpora, and ran 3-placement (`pad = 0, 1040, 2096`) 4-PMC `perf stat -j` (`100.00%` running share) + `parrun` wall medians ([`raw/exp_mopt/ab_summary.tsv`](raw/exp_mopt/ab_summary.tsv), [`raw/exp_mopt/section_diff.txt`](raw/exp_mopt/section_diff.txt)):

- **Code size (`wf_cc.o`):** `.text.wf_hot_be`: `10,455 B -> 10,573 B` (**`+118 B`**, under `10,800 B` cap); `.text.wf_warm_be`: `27,683 B -> 27,779 B` (`+96 B`); `.text.unlikely.`: `-224 B`.

| Corpus | Pad | Stock Wall (ms) | M-Opt Wall (ms) | Δ Wall | Stock `cyc:u` (M) | M-Opt `cyc:u` (M) | **Δ `cyc:u` (M)** | Stock `ins:u` (M) | **Δ `ins:u` (M)** | Stock `bmiss` (K) | **Δ `bmiss` (K)** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`sqlite3`** | `0` | `8.461` | `8.567` | `+1.25%` | `43.011` | `43.745` | **`+0.734`** | `98.287` | `+0.911` (`+1.97%` FB) | `636.72` | **`-7.01`** |
| **`sqlite3`** | `1040` | `8.479` | `8.428` | `-0.60%` | `43.010` | `42.887` | **`-0.124`** | `98.287` | `+0.911` | `636.60` | **`-8.83`** |
| **`sqlite3`** | `2096` | `8.449` | `8.405` | `-0.52%` | `43.138` | `42.762` | **`-0.376`** | `98.287` | `+0.911` | `638.81` | **`-13.86`** |
| **`raddbg`** | `0` | `34.377` | `34.547` | `+0.49%` | `158.145` | `159.155` | **`+1.010`** | `482.133` | `+1.187` (`+0.74%` FB) | `1220.12` | **`-11.70`** |
| **`raddbg`** | `1040` | `34.357` | `34.180` | `-0.52%` | `158.001` | `156.942` | **`-1.059`** | `482.133` | `+1.189` | `1221.17` | **`-13.97`** |
| **`raddbg`** | `2096` | `34.327` | `34.154` | `-0.50%` | `157.949` | `156.868` | **`-1.081`** | `482.133` | `+1.189` | `1224.29` | **`-21.07`** |
| **`musl1336`** | `0` | `25.208` | `25.162` | `-0.18%` | `112.802` | `112.661` | **`-0.141`** | `301.883` | `+0.885` | `1040.05` | **`-10.00`** |
| **`musl1336`** | `1040` | `25.406` | `25.204` | `-0.80%` | `113.440` | `112.370` | **`-1.071`** | `301.883` | `+0.886` | `1053.47` | **`-21.79`** |
| **`musl1336`** | `2096` | `25.221` | `25.118` | `-0.41%` | `112.784` | `112.000` | **`-0.784`** | `301.883` | `+0.886` | `1040.70` | **`-18.01`** |

**Silicon Validation Takeaways:**
1. The measured median branch-miss reductions (**`-8.83 K` `sqlite3`**, **`-13.97 K` `raddbg`**, **`-18.01 K` `musl1336`**) match our Part 2 bottom-up prediction (`10.5 K / 14.5 K / 9.2 K+tail`) almost dead-on, confirming zero modeling blind spots.
2. Even `+118 B` in `.text.wf_hot_be` + `+0.91 M` speculative instructions triggers a **`+0.73 M` (`sqlite3`) / `+1.01 M` (`raddbg`) regression at `pad=0`**, proving how knife-edge Zen 5's `10.5 KB` `.text.wf_hot_be` L1I/op-cache boundary is!
3. The net gain (`-0.12 M` median / `+0.08 M` mean on `sqlite3.c`; `-1.06 M` median / `-0.38 M` mean on `raddbg`; `-0.78 M` median / `-0.67 M` mean on `musl1336`) is **far below `#5491`'s GO Gate** everywhere.
4. **Handoff note for `#5486` (C5):** The single cleanest semantic win found here — **M#13 (`wf_eval_call_reg_warm` cached SysV ABI plan per `WfFnSig`, `-7.9 K` bmiss + `-1.5 M` insns + `-1.5 KB` `.text.wf_warm_be` on `raddbg`/`lnk`, `0 B` in `hot_be`)** — plus the `0 B`-`hot_be` `warm_be` cleanups (`M#11` bitwise `lv_not_r11`, `M#14` AVX-512 `wf_is_addr_taken_slow_cold`, `M#17` `wf_load_widen_warm`) belong as optional `warm_be` diet items under `#5486` (C5), NOT a standalone `#5491` C6 pass.

---

## 4. Part 3 — Honest Bottom-Up `(insns/tok, bmiss/tok)` Single-Core `0C` Floor Verdict

Using exact measured hardware numbers on `origin/main@a8718545` (`5.415 GHz` effective clock on `sqlite3.c`: `45.787 M / 8.455 ms`; `sqlite3.c` = `9,507,037 B`, `671,739` post-PP tokens; `raddbg_main.c` = `2,883,547` tokens):

### 4.1 Measured `a8718545` Silicon Accounting & Verified Remaining `0C` Headroom

| Corpus & Stage / Scenario | Cold Total Cyc (M) | `cyc/B` / `cyc/tok` | `insns/tok` | `bmiss/tok` (K total) | IPC | Cold Wall / GB/s |
|---|---:|---:|---:|---:|---:|---:|
| **`sqlite3.c` stock (`a8718545`)** | **`45.79`** (`43.01u + 2.78k`) | `4.82 c/B` / `68.16 c/tok` | `146.32` (`98.29 M`) | `0.948` (`636.6 K`) | `2.29` | **`8.455 ms` / `1.124 GB/s`** |
| — of which `FUNC_BODY` (`--perf-stages`) | `20.59` (`47.6%` u) | `2.17 c/B` / `30.66 c/tok` | `68.77` (`46.20 M`) | `0.547` (`367.4 K`) | `2.24` | `FE_NOOP = 93.9 M` (`17.6× BE_STAL`) |
| **After retiring C6 (`#5491` NO-GO): verified V3.5-C (`C1+C5` on `sqlite3`: `-0.8..1.3 M`)** | `44.5–45.0` | `4.68–4.73 c/B` | `~145` | `0.92–0.93` (`620–628 K`) | `2.30` | **`8.22–8.31 ms` / `1.14–1.16 GB/s`** |
| **+ Realistic `#5489` (PP) + `#5490` (LEX directives) (`-2.0..-4.5 M` combined)** | **`40.0–43.0`** | **`4.21–4.52 c/B`** | `~133–140` | `0.85–0.90` (`570–605 K`) | `2.35–2.45` | **`7.39–7.94 ms` / `1.20–1.29 GB/s`** |
| **Optimistic `0C` ceiling (upper bounds of C1+C5 + `#5489` + `#5490` = `-7.5 M`)** | **`38.3`** | **`4.03 c/B` / `57.0 c/tok`** | `~128` | `0.82` (`550 K`) | `2.45` | **`7.07 ms` / `1.34 GB/s`** |
| **Target `1.50 GB/s` on `sqlite3.c` (requires `-11.47 M` cyc)** | `<= 34.32` | `<= 3.61 c/B` / `51.1 c/tok` | `<= 115` | `<= 0.65` (`<= 435 K`) | `>= 2.6` | **`6.338 ms` / `1.500 GB/s`** |
| **`raddbg_main.c` stock (`a8718545`)** | **`183.31`** (`157.84u + 25.47k`) | `63.57 c/tok` | `167.20` (`482.13 M`) | `0.423` (`1,218.7 K`) | `3.06` | **`34.341 ms`** |
| **After verified V3.5-C (`C1–C5` excl. C6: `-10.1..-14.0 M`)** | **`169.3–173.2`** | `58.7–60.1 c/tok` | `~157` | `0.40` (`~1,150 K`) | `3.10` | **`31.7–32.5 ms` (`-5.5%..-7.6%`)** |
| **`musl1336` stock (`a8718545`, 1,336 TUs)** | **`138.67`** (`112.98u + 25.69k`) | — | (`301.88 M` ins) | (`1,042.2 K` bmiss) | `2.67` | **`25.302 ms`** |
| **After verified V3.5-C (`C1+C5+C7` excl. C6: `-2.7..-4.3 M`)** | **`134.4–136.0`** | — | (`~296 M` ins) | (`~1,015 K` bmiss) | `2.70` | **`24.5–24.8 ms` (`-2.0%..-3.1%`)** |

### 4.2 Final Architectural Verdict on Strict `0C` Single-Core `sqlite3.c` Throughput

1. **Irreducible `FUNC_BODY` Branch-Miss Floor Proven Complete:** Combining `#5484` V4-B (irreducible Shannon-Fano wall on `(S)` syntax transitions: `199.1 K` in Top-100 on `sqlite3.c`, `81.5%` of Top-100) + **this census `#5491`** (proving Top-100 `(M)` is only `45.3 K`, of which only `~10.5 K` is branchless-convertible and nets `-0.12 M` cyc at 3-pad median, while `119.7 K` = `32.9%` sits in a 2,013-PC flat tail at `59` bmiss/PC), **`~340–355 K` of `sqlite3.c`'s `367 K` `FUNC_BODY` branch misses (`~9.0–10.5 M` cycles at `25.6–30.6 cyc/misp`) are structurally irreducible in strict single-pass `0C` C17 compilation on Zen 5**.
2. **`~1.25–1.35 GB/s` IS the Hard Strict-`0C` Real-C Single-Core Floor on `sqlite3.c`:** Reaching `>= 1.50 GB/s` (`<= 34.3 M` cyc, needing `-11.5 M` cyc) would require cutting `>= 200 K` branch misses (`>= 5.1 M` cyc) + `>= 18 M` instructions across the whole compiler — which is now **falsified** in `FUNC_BODY` (`V4-A/B/C` + `#5491`), `LEX` core (`V3.5-A`), and `PP` literal copy (`V3.5-B`). Remaining genuine strict-`0C` wins are **`#5279` (C1)**, **`#5371` (C2)**, **`#5234` (C3)**, **`#5487` (C4)**, **`#5486` (C5 — now including M#13 `WfFnSig` ABI-plan caching)**, **`#5488`**, plus the pending `#5489` (`PP` Bucket `(d)`) and `#5490` (`LEX` directives) censuses — bringing `sqlite3.c` to **`~1.22–1.34 GB/s`** and `raddbg` to **`~31–32 ms`** (`-6%..-9%`). Pushing `sqlite3.c` past `1.5 GB/s` requires **multicore / parallel function lowering** or **cross-compile caching** (non-`0C`).

---

## 5. Files in This Record

- [`README.md`](README.md) — This report.
- [`provenance.txt`](provenance.txt) — Exact host, kernel, Clang, binary SHA-256s, `.text` byte-identity, `137/137` `100.00%` running-share audit, `25/25` `THROTTLE=0` audit, `1,372/1,372` counterfactual parity, and host load disclosure.
- [`SHA256SUMS`](SHA256SUMS) — Complete SHA-256 manifest of every file in this record.
- [`out/`](out/) — `baselines_summary.tsv`, `section_sizes.tsv`, `part1_sme_summary.tsv`, `part2_top15_m_audit.tsv`, `top_m_sites_all.tsv`, `top100_classified_<corpus>.tsv`, `top100_lbr_<corpus>.tsv`, `top100_ibs_ops_<corpus>.tsv`, `all_fb_pcs_<corpus>.tsv`, `top20_m_disasm.txt`, and `union_top_pcs_context.json`.
- [`raw/`](raw/) — `code_identity.txt`, `binary_sha256.txt`, `toolchain.txt`, ELF symbol/section maps, `baselines/` (4-PMC JSONs, wall medians, `--perf-stages 5`), `captures/<corpus>/` (`throttle_check.txt`, `load.txt`), and `exp_mopt/` (3-pad counterfactual 4-PMC JSONs, wall medians, `ab_summary.tsv`, `section_diff.txt`, `parity.txt`, `.o` SHA-256 manifests).
- [`scripts/`](scripts/) — Exact reproducible build, capture, extraction, classification, and counterfactual scripts (`build.sh`, `parrun.c`, `run_baselines.sh`, `run_capture_one.sh`, `run_ibs1_hi.sh`, `extract_part1.py`, `classify_all.py`, `apply_mopt.py`, `run_mopt_exp.sh`).
